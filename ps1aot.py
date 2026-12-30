#!/usr/bin/env python3
"""ps1aot: traduz codigo MIPS do PS1 (R3000A) para assembly do VR4300 (Nintendo 64), instrucao por instrucao.

O VR4300 executa as mesmas instrucoes do R3000A, com os mesmos registradores. A RAM do jogo fica no endereco original
(0x80000000), entao lw/sw e as contas passam sem mudanca. So muda o que precisa mudar:
  - lb/lbu/lh/lhu/sb/sh: a RAM guarda palavras em big-endian, entao o endereco de bytes e meias-palavras e trocado (^3, ^2).
    Quando o alinhamento da base e conhecido (pilha, constantes, ponteiros que tambem fazem lw/sw), a troca e feita aqui,
    no deslocamento, sem custo; senao sao 1 ou 2 instrucoes a mais.
  - $gp do jogo e constante por imagem: vira endereco absoluto (a libdragon usa o $gp de verdade nas interrupcoes).
  - chamadas para outra imagem ou por ponteiro: a primeira palavra de cada funcao, na RAM do jogo, passa a guardar o
    endereco do codigo nativo (tabela no fim do .S, gravada quando a imagem e ativada).

GTE (COP2), quando ligado (gte=True): mover valores vira load/store na area gte64 (gte/gte64.h) e cada operacao vira uma chamada
a uma funcao com aquela conta ja resolvida. Nada e decodificado em execucao.

Nao traduz COP0 nem syscall: funcoes que usam isso ficam em C e sao chamadas pela tabela.
"""
import re, struct, sys, collections

class Aot:
    """Uma imagem (executavel ou modulo) a traduzir.
    setsp: endereco do SetSp da PsyQ, se houver; resident: tudo abaixo dele pertence a imagem sempre presente (chamadas para la
    saem pela tabela, nunca sao erro); rt: prefixo das rotinas de apoio em assembly."""
    def __init__(s, name, data, base, gp=None, setsp=None, resident=0, rt='ps1aot', gte=False, gte_flag=False):
        s.n, s.d, s.b, s.gp, s.setsp, s.resident, s.rt = name, data, base, gp, setsp, resident, rt
        s.lidas = {}; s.copia = None; s.out = []; s.stubs = []; s.badjr = []; s.need = set(); s.stat = collections.Counter()
        s.gte, s.gte_flag, s.gteops = gte, gte_flag, set()
        if gte: s.rw = s.rw_gte
    troca = None         # (a, b): codigo de partida que da lugar aos modulos. Quem chama de fora dali olha na memoria o que esta la agora
    outras = ()          # imagens sempre presentes [(base, bytes)]: um modulo pode ter a tabela de saltos dele guardada la
    table_prefix = 'ps1aot'; pede_lacos = None; lacos = {}; usa_zero = False; modulos = False
    light = staticmethod(lambda sym: True)       # True: a funcao C so precisa de a0-a3, pilha e v0/v1
    def w(s, a):
        if len(s.d) != s.nd: s.nd = len(s.d); s.W = struct.unpack('<%dI' % (s.nd // 4), s.d[:s.nd & ~3])
        return s.W[a - s.b >> 2] if not a & 3 else struct.unpack_from('<I', s.d, a - s.b)[0]
    nd = -1
    def instrucao(s, i):
        """a palavra i se le como instrucao do PS1? A resposta fica guardada: os dados repetem muito"""
        r = s.lidas.get(i)
        if r is None: r = s.lidas[i] = not (s.rw(i) is None or (i >> 26 == 0 and i & 63 in (1, 5, 10, 11, 14, 15) + tuple(range(20, 24)) + tuple(range(28, 32)) + tuple(range(44, 64))))
        return r
    def inimg(s, a): return s.b <= a <= s.b + len(s.d) - 4
    def dado(s, a):
        """a palavra em a, desta imagem ou de uma sempre presente; None se nao e de nenhuma"""
        if a & 3: return None
        if s.inimg(a): return s.w(a)
        for b, d in s.outras:
            if b <= a <= b + len(d) - 4: return struct.unpack_from('<I', d, a - b)[0]
        return None
    def e_volta(s, x):
        """jr rX em x, com rX sempre uma copia do $ra (funcao em assembly que guarda a volta num registrador)? Olha a funcao inteira, de um fim ao outro"""
        r = s.w(x) >> 21 & 31; copia = False; i = x
        for passo in (-4, 4):
            y = x + (passo if passo < 0 else 8)
            while s.inimg(y) and abs(y - x) < 512:
                i = s.w(y); e = s.rw(i)
                if e is None or i == 0x03E00008 and passo < 0: break
                if r in e[1]:
                    if i >> 26 == 0 and i & 63 in (0x21, 0x25) and {i >> 21 & 31, i >> 16 & 31} == {0, 31}: copia = True
                    elif not (i >> 26 == 0 and i & 63 == 8): return False if passo < 0 and not copia else copia
                    if passo < 0: break
                if passo > 0: break
                y += passo
        return copia

    # efeito de uma instrucao: (le, escreve)
    nomes = ()
    def abre_pilha(s, t):
        """em t comeca uma funcao que abre pilha? O compilador as vezes poe instrucoes antes: vale, se nenhum desvio vem no meio"""
        for x in range(t, t + 32, 4):
            if not s.inimg(x) or s.w(x) == 0 or s.rw(s.w(x)) is None or s.is_branch(s.w(x)): return False
            if s.w(x) >> 16 == 0x27BD and s.w(x) & 0x8000: return True
        return False
    def citadas(s, cover):
        """enderecos desta imagem que o codigo monta com lui + addiu"""
        r = set()
        for x in cover:
            i = s.w(x)
            if i >> 26 != 15: continue
            for y in range(x + 4, x + 44, 4):
                if y not in cover: break
                j = s.w(y)
                if j >> 26 == 9 and j >> 21 & 31 == i >> 16 & 31:
                    t = ((i & 0xFFFF) << 16) + ((j & 0xFFFF ^ 0x8000) - 0x8000) & 0xFFFFFFFF
                    if t & 3 == 0 and s.inimg(t): r.add(t)
                    break
        return r
    def comeca(s, t):
        """uma funcao pode comecar em t? Antes dela o codigo acaba (jr $ra, ou um salto sem volta: funcao que nunca retorna), ou ela abre pilha, ou alguem deu nome a ela"""
        if t & 3: return False
        if t in s.nomes or s.w(t) >> 16 == 0x27BD and s.w(t) & 0x8000: return True
        if s.abre_pilha(t): return True
        for k in range(5):                                      # pode haver nops de alinhamento
            if not s.inimg(t - 8 - k * 4): return t <= s.b + 4      # a primeira do modulo, ou logo depois de uma palavra de cabecalho
            i = s.w(t - 8 - k * 4)
            if i == 0x03E00008 or i >> 26 == 2 or i >> 16 == 0x1000: return True
            if s.w(t - 4 - k * 4): return False
        return False
    @staticmethod
    def rw(i):
        op, rs, rt, rd, fn = i >> 26, i >> 21 & 31, i >> 16 & 31, i >> 11 & 31, i & 63
        if i == 0: return (), ()
        if op == 0:
            if fn in (0, 2, 3): return (rt,), (rd,)
            if fn == 8: return (rs,), ()
            if fn == 9: return (rs,), (rd,)
            if fn in (12, 13): return (), ()
            if fn in (16, 18): return (), (rd,)
            if fn in (17, 19): return (rs,), ()
            if fn in (24, 25, 26, 27): return (rs, rt), ()
            return (rs, rt), (rd,)
        if op == 1: return (rs,), ((31,) if rt & 16 else ())
        if op == 2: return (), ()
        if op == 3: return (), (31,)
        if op in (4, 5): return (rs, rt), ()
        if op in (6, 7): return (rs,), ()
        if op == 15: return (), (rt,)
        if 8 <= op < 15: return (rs,), (rt,)
        if op in (0x22, 0x26): return (rs, rt), (rt,)          # lwl e lwr juntam com o que ja havia no registrador
        if 0x20 <= op < 0x28: return (rs,), (rt,)
        if 0x28 <= op < 0x30: return (rs, rt), ()
        return None
    # ---------------------------------------------- GTE
    GTE_FN = {1, 6, 0xC, 0x10, 0x11, 0x12, 0x13, 0x14, 0x16, 0x1B, 0x1C, 0x1E, 0x20, 0x28, 0x29, 0x2A, 0x2D, 0x2E, 0x30, 0x3D, 0x3E, 0x3F}
    @staticmethod
    def rw_gte(i):
        op, rs, rt = i >> 26, i >> 21 & 31, i >> 16 & 31
        if op == 0x12:
            if rs & 16: return ((), ()) if i & 63 in Aot.GTE_FN else None
            if i & 0x7FF: return None
            return {0: ((), (rt,)), 2: ((), (rt,)), 4: ((rt,), ()), 6: ((rt,), ())}.get(rs)
        if op in (0x32, 0x3A): return (rs,), ()
        return Aot.rw(i)
    @staticmethod
    def gte_op(i):
        """a instrucao sem os bits que nao mudam a conta"""
        fn = i & 63
        return i & (63 if fn in (6, 0x2D, 0x2E) else 0xFE43F if fn == 0x12 else 0x8043F) | (1 << 19 if fn in (6, 0x2D, 0x2E) else 0)
    def ahead(s, x, hit, stop):
        """seguindo o codigo a partir de x: acha uma instrucao em hit antes de uma em stop? None se a funcao acaba ou chama outra antes disso"""
        seen = set(); todo = [x]; end = False
        while todo:
            x = todo.pop()
            if x in seen: continue
            seen.add(x)
            if x not in s.code: end = True; continue
            i = s.w(x)
            if hit(i): return True
            if stop(i): continue
            if s.is_branch(i) and x not in s.isslot:
                d = s.w(x + 4) if x + 4 in s.code else 0
                if hit(d): return True
                if stop(d): continue
                sc = s.succ(x)
                if isinstance(sc, list): todo += sc
                else: end = True
            else: todo.append(x + 4)
        return None if end else False
    @staticmethod
    def f_(r, half=0): return '%%gp_rel(gte64+%d)($28)' % (r * 4 + half)
    def gteseq(s, x, i, live):
        op, rs, rt, rd = i >> 26, i >> 21 & 31, i >> 16 & 31, i >> 11 & 31; f = s.f_
        def call(name):
            if live >> 1 & 1: raise SystemExit('%s: $at em uso no GTE em %08x' % (s.n, x))
            v = [r for r in (*range(2, 16), 24, 25) if live >> r & 1]             # a conta usa os registradores de rascunho: guarda so os que o jogo ainda vai ler
            g = [(r, '%%gp_rel(gte64_salva+%d)($28)' % (32 + k * 4)) for k, r in enumerate(v)]
            return ['sw $%d,%s' % x for x in g] + ['or $1,$31,$0', 'jal gte64_p_%s' % name, 'nop'] + ['lw $%d,%s' % x for x in g]
        FIFO = ['lwc1 $f0,' + f(13), 'swc1 $f0,' + f(12), 'lwc1 $f0,' + f(14), 'swc1 $f0,' + f(13)]; SGN, UNS = (1, 3, 5, 8, 9, 10, 11), (7, 16, 17, 18, 19)
        if op == 0x12 and rs & 16:
            o = s.gte_op(i); y = x + 4
            if x in s.isslot and x - 4 in s.code:                                 # no espaco de um salto: o que vale e o destino dele
                sc = s.succ(x - 4); y = sc if isinstance(sc, list) else None
            def look(hit, stop):
                r = [s.ahead(q, hit, stop) for q in (y if isinstance(y, list) else [y])] if y is not None else [None]
                return True if True in r else None if None in r else False
            fl = look(lambda k: k >> 21 == 0x242 and k >> 11 & 31 == 31, lambda k: k >> 25 == 0x25)
            fl = s.gte_flag or fl is True or (fl is None and s.flagout); s.gteops.add((o, fl)); s.stat['gte'] += 1; s.stat['gte com aviso'] += fl
            c = call('%05x%s' % (o, 'f' if fl else ''))
            if look(lambda k: k >> 26 == 0 and k & 63 in (16, 18), lambda k: k >> 26 == 0 and 24 <= k & 63 < 28):
                h = '%%gp_rel(gte64_salva+%d)($28)'
                c = ['mflo $1', 'sw $1,' + h % 16, 'mfhi $1', 'sw $1,' + h % 20] + c + ['lw $1,' + h % 16, 'mtlo $1', 'lw $1,' + h % 20, 'mthi $1']
            return c
        if op == 0x12:
            c = rs in (2, 6)
            if rs == 4 or rs == 6:
                if c: return ['sw $%d,%s' % (rt, f(rd + 32))] + (call('ctc31') if rd == 31 else [])
                if rd in (29, 31): return []
                if rd in UNS: return ['sh $%d,%s' % (rt, f(rd, 2))]
                if rd == 15: return FIFO + ['sw $%d,%s' % (rt, f(14))]
                return ['sw $%d,%s' % (rt, f(rd))] + (call('mtc%d' % rd) if rd in (28, 30) else [])
            if rt == 0: return []
            if c: return ['lh $%d,%s' % (rt, f(rd + 32, 2)) if rd in (4, 12, 20, 26, 27, 29, 30) else 'lw $%d,%s' % (rt, f(rd + 32))]
            if rd in (28, 29): return call('mfc28') + ['lw $%d,%s' % (rt, f(28))]
            return ['lh $%d,%s' % (rt, f(rd, 2)) if rd in SGN else 'lw $%d,%s' % (rt, f(14 if rd == 15 else rd))]
        off = ((i & 0xFFFF) ^ 0x8000) - 0x8000; pre = []; adr = '%d($%d)' % (off, rs)
        if rs == 28:
            if s.gp is None: raise SystemExit('%s: uso de $gp em %08x' % (s.n, x))
            hi, lo = s.hilo(s.gp + off & 0xFFFFFFFF); pre = ['lui $1,0x%x' % hi]; adr = '%d($1)' % lo
        if op == 0x32:
            if rt in (29, 31): return []
            r = FIFO if rt == 15 else []
            r = r + pre + ['lwc1 $f0,' + adr, 'swc1 $f0,' + f(14 if rt == 15 else rt)]
            return r + (['sh $0,' + f(rt)] if rt in UNS else call('mtc%d' % rt) if rt in (28, 30) else [])
        r = call('mfc28') if rt in (28, 29) else []
        if rt in SGN: r += ['lh $1,' + f(rt, 2), 'mtc1 $1,$f0']
        else: r += ['lwc1 $f0,' + f({15: 14, 29: 28}.get(rt, rt))]
        return r + pre + ['swc1 $f0,' + adr]

    @staticmethod
    def is_branch(i):
        op = i >> 26
        return op in (1, 2, 3, 4, 5, 6, 7) or (op == 0 and i & 63 in (8, 9))
    def target(s, x, i):
        op = i >> 26
        if op in (2, 3): return (x + 4 & 0xF0000000) | (i & 0x3FFFFFF) << 2
        return x + 4 + (((i & 0xFFFF) ^ 0x8000) - 0x8000) * 4

    def jump_table(s, x):
        return s.jump_table_perto(x) or s.jump_table_longe(x)
    def jump_table_longe(s, x):
        """a base da tabela ficou guardada num registrador bem antes (lacos): addu rX,idx,rB / lw rX,lo(rX) / jr rX, com rB montado por lui+addiu. O limite
        vem do sltiu do indice, e todo destino tem de ser codigo da imagem"""
        r = s.w(x) >> 21 & 31; lw = add = None
        for y in range(x - 4, x - 40, -4):
            if not s.inimg(y): break
            i = s.w(y)
            if lw is None and i >> 26 == 0x23 and i >> 16 & 31 == r: lw = i; br = i >> 21 & 31; continue
            if lw is not None and i >> 26 == 0 and i & 63 == 0x21 and i >> 11 & 31 == br: add = i; break
        if add is None: return []
        n = None
        for z in range(y, y - 48, -4):
            if s.inimg(z) and s.w(z) >> 26 == 11: n = s.w(z) & 0xFFFF; break
        if not n or n > 512: return []
        lo = ((lw & 0xFFFF) ^ 0x8000) - 0x8000; g = lambda v: ((v & 0xFFFF) ^ 0x8000) - 0x8000
        for rb in (add >> 16 & 31, add >> 21 & 31):
            for z in range(y - 4, max(s.b, y - 4096) - 4, -4):
                i = s.w(z)
                if i == 0x03E00008: break                             # outra funcao
                if i >> 26 == 9 and i >> 16 & 31 == rb and i >> 21 & 31 not in (0, 29):
                    for q in range(z - 4, max(s.b, z - 64) - 4, -4):
                        k = s.w(q)
                        if k >> 26 == 15 and k >> 16 & 31 == i >> 21 & 31:
                            t = ((k & 0xFFFF) << 16) + g(i) + lo & 0xFFFFFFFF
                            o = [s.dado(t + 4 * c) for c in range(n)]
                            if None not in o:
                                if all(v & 3 == 0 and s.inimg(v) and abs(v - x) < 0x8000 for v in o): return o
                            break
                    break
        return []
    def jump_table_perto(s, x):
        """jr rX com rX lido de uma tabela constante: lui r,hi / (addiu r,r,lo) / addu r,r,idx / lw rX,lo(r)"""
        rx = s.w(x) >> 21 & 31; se = lambda v: ((v & 0xFFFF) ^ 0x8000) - 0x8000
        for y in range(x - 4, x - 64, -4):
            if not s.inimg(y): break
            j = s.w(y)
            if j >> 26 == 0x23 and (j >> 16 & 31) == rx:
                regs = {j >> 21 & 31}; lo = {r: se(j) for r in regs}
                for z in range(y - 4, y - 512, -4):
                    if not s.inimg(z): break
                    k = s.w(z); a, b, d = k >> 21 & 31, k >> 16 & 31, k >> 11 & 31
                    if k >> 26 == 0 and k & 63 == 33 and d in regs:
                        v = lo.pop(d); regs.discard(d)
                        for r in (a, b): regs.add(r); lo[r] = v
                    elif k >> 26 == 9 and b in regs and a == b: lo[b] += se(k)
                    elif k >> 26 == 15 and b in regs:
                        t = ((k & 0xFFFF) << 16) + lo[b] & 0xFFFFFFFF; o = []
                        while (v := s.dado(t)) is not None and s.inimg(v) and v & 3 == 0: o.append(v); t += 4
                        for q in range(y - 4, y - 64, -4):          # quantas entradas: o sltiu do indice, com o desvio dele logo depois. Sem isso a leitura entra na tabela ou nos dados seguintes
                            if s.inimg(q) and s.w(q) >> 26 == 11 and any(s.w(q + 4 * e) >> 26 in (4, 5) and s.w(q + 4 * e) >> 21 & 31 == s.w(q) >> 16 & 31 for e in (1, 2)):
                                if 0 < s.w(q) & 0xFFFF < len(o): o = o[:s.w(q) & 0xFFFF]
                                break
                        if o: return o
                        regs.discard(b)
                    elif b in regs and k >> 26 == 0x23: regs.discard(b)
                    if not regs: break
                return []
            if rx in (s.rw(j) or ((), ()))[1]: return []
        return []
    def translate(s, funcs, keep, entries_c):
        """funcs: {addr: size}; keep: enderecos que ficam em C; entries_c: {addr: simbolo C} (funcoes C desta imagem)"""
        code = set()
        for a, z in funcs.items():
            if a not in keep:
                code.update(x for x in range(a, a + z, 4) if s.inimg(x))
        for a in keep:
            code.difference_update(range(a, a + funcs.get(a, 0), 4))
        s.code = code; L = sorted(code); s.starts = set(funcs)
        labels = {a for a in funcs if a in code}; s.entries = set(labels)
        slots = set(); s.jt = set(); s.volta = set()
        for x in L:
            i = s.w(x)
            if s.is_branch(i):
                slots.add(x + 4)
                op = i >> 26
                if op == 0:
                    if i & 63 == 8 and (i >> 21 & 31) != 31:
                        jt = [t for t in s.jump_table(x) if t in code]
                        if not jt and s.e_volta(x): s.volta.add(x); continue
                        if not jt: s.stat['jr sem tabela'] += 1; s.badjr.append(x); print(s.n, 'jr sem tabela em %08x' % x, file=sys.stderr)
                        s.jt.update(jt)
                else:
                    t = s.target(x, i)
                    if t in code: labels.add(t)
        labels |= s.jt; labels |= {x + 4 for x in slots & labels if x - 4 in code and x + 4 in code}; s.labels = labels
        s.liveness(L); s.align(L)
        if s.pede_lacos: s.pede_lacos(s)                      # laco/laco.py: escolhe os lacos que vao para o RSP e poe os rotulos deles
        # alguma funcao le o aviso do GTE que outra deixou?
        s.flagout = s.gte and any(s.ahead(a, lambda k: k >> 21 == 0x242 and k >> 11 & 31 == 31, lambda k: k >> 25 == 0x25) for a in funcs if a in code)
        # emissao
        slot_label = []; prev = None; o = s.out; hz = -9
        for n, x in enumerate(L):
            i = s.w(x)
            if prev is not None and x != prev + 4 or prev is None:
                if prev is not None and not s.ended(prev): s.jump_out(prev + 4)
            if x in s.starts and (prev is None or x != prev + 4 or s.ended(prev)): o.append('#F %08X' % x)
            prev = x
            if x in slots and x - 4 in code:
                if x in labels: slot_label.append(x)
                continue
            if x in s.lacos: o += s.lacos[x]
            if x in labels: o.append('L_%08X:' % x)
            if s.is_branch(i): s.branch(x, i)
            else:
                if i == 0:
                    p = [s.w(y) for y in (x - 4, x - 8) if y in code]
                    if any(q >> 26 == 0 and q & 63 in (16, 18) for q in p): o.append('nop')
                    else: s.stat['nop fora'] += 1
                    continue
                s.plain(x, i, o)
        if prev is not None and not s.ended(prev): s.jump_out(prev + 4)
        for x in slot_label:                       # rotulo no meio de um delay slot: copia separada
            o.append('#F %08Xs' % x); o.append('L_%08X:' % x)
            i = s.w(x)
            s.copia = x                            # aqui valem os registradores de quem salta para ca, nao os do salto anterior
            if i: s.plain(x, i, o)
            s.copia = None; s.jump_out(x + 4)
        # funcoes em C desta imagem, chamaveis do assembly
        ctable = []
        for a, sym in sorted(entries_c.items()):
            light = s.light(sym)
            o.append('#F %08Xt' % a); o.append('T_%08X:' % a)
            if sym.startswith('ps1aot_a_'): o.append('j %s; nop' % sym); ctable.append(a); continue
            o.append('lui $1,%%hi(%s); j %s; addiu $1,$1,%%lo(%s)' % (sym, s.rt + ('_thunk_native' if light else '_thunk_c'), sym))
            ctable.append(a)
        s.table = [(a, 'L_%08X' % a) for a in sorted(s.entries | s.jt)] + [(a, 'T_%08X' % a) for a in ctable]

    def ended(s, x):
        """x e o delay slot de um salto sem volta?"""
        y = x - 4
        if y not in s.code: return False
        i = s.w(y); op = i >> 26
        return op == 2 or (op == 0 and i & 63 == 8) or (op == 4 and (i >> 16 & 0x3FF) == 0)
    def jump_out(s, t):
        if t in s.code: s.out.append('b L_%08X; nop' % t); s.labels_check(t)
        elif s.inimg(t) or t < s.resident: s.out.append('lui $1,0x%x; lw $1,%d($1); jr $1; nop' % s.hilo(t)); s.need.add(t)
    def labels_check(s, t):
        if t not in s.labels: raise SystemExit('%s: rotulo ausente %08x' % (s.n, t))
    @staticmethod
    def hilo(a): return (a + 0x8000 >> 16) & 0xFFFF, ((a & 0xFFFF) ^ 0x8000) - 0x8000

    # ---------------------------------------------- analises
    def succ(s, x):
        """sucessores de x (x fora de delay slot); saltos ja incluem o slot"""
        i = s.w(x)
        if not s.is_branch(i): return [x + 4] if x + 4 in s.code else None
        op = i >> 26
        if op == 0: return None if i & 63 == 8 else 'call'
        if op == 3 or (op == 1 and (i >> 16 & 16)): return 'call'
        t = s.target(x, i)
        if t not in s.code: return None
        if op == 2 or (op == 4 and (i >> 16 & 0x3FF) == 0): return [t]
        return [t, x + 8] if x + 8 in s.code else None
    ALLREGS = 0xFFFFFFFE & ~(1 << 1)              # tudo vivo, menos $at
    def liveness(s, L):
        live = {}; pend = list(reversed(L)); inq = set(pend); preds = collections.defaultdict(list)
        slot = {x + 4 for x in L if s.is_branch(s.w(x))}
        s.isslot = slot
        for x in L:
            sc = s.succ(x)
            for t in (sc if isinstance(sc, list) else [x + 8] if sc == 'call' else []): preds[t].append(x)
        def step(i, v):
            e = s.rw(i)
            if e is None: return 0xFFFFFFFF
            for r in e[1]: v &= ~(1 << r)
            for r in e[0]: v |= 1 << r
            return v
        while pend:
            x = pend.pop(); inq.discard(x)
            i = s.w(x); sc = s.succ(x)
            if sc is None or sc == 'call': v = s.ALLREGS
            else:
                v = 0
                for t in sc: v |= live.get(t, 0)
            if s.is_branch(i) and x + 4 in s.code: 
                v2 = step(s.w(x + 4), v); v = v2
            v = step(i, v)
            if live.get(x) != v:
                live[x] = v
                for p in preds[x]:
                    if p not in inq: inq.add(p); pend.append(p)
        s.live = live
    def live_after(s, x):
        i = s.w(x)
        if x in s.isslot: return s.ALLREGS      # tratado a parte
        sc = s.succ(x)
        if isinstance(sc, list):
            v = 0
            for t in sc: v |= s.live.get(t, 0xFFFFFFFF)
            return v
        return s.ALLREGS

    def align(s, L):
        """valor modulo 4 de cada registrador antes de cada instrucao (None = desconhecido), para frente e para tras"""
        def se(v): return ((v & 0xFFFF) ^ 0x8000) - 0x8000
        def step(i, st):
            op, rs, rt, rd, fn = i >> 26, i >> 21 & 31, i >> 16 & 31, i >> 11 & 31, i & 63
            st = dict(st)
            if op in (0x23, 0x2B, 0x32, 0x3A): st[rs] = -se(i) & 3
            e = s.rw(i)
            if e is None: return {29: 0, 0: 0}
            v = None; d = e[1][0] if e[1] else None
            g = st.get
            if op == 15: v = 0
            elif op in (8, 9): v = None if g(rs) is None else (g(rs) + se(i)) & 3
            elif op == 13: v = (g(rs) | i & 3) if g(rs) is not None else None
            elif op == 12: v = 0 if i & 3 == 0 else (g(rs) & i & 3 if g(rs) is not None else None)
            elif op == 0:
                sa = i >> 6 & 31
                if fn == 0: v = 0 if sa >= 2 else (None if g(rt) is None else g(rt) << sa & 3)
                elif fn in (32, 33): v = None if g(rs) is None or g(rt) is None else (g(rs) + g(rt)) & 3
                elif fn in (34, 35): v = None if g(rs) is None or g(rt) is None else (g(rs) - g(rt)) & 3
                elif fn == 37: v = None if g(rs) is None or g(rt) is None else g(rs) | g(rt)
            if d is not None:
                if v is None: st.pop(d, None)
                else: st[d] = v
            st[0] = 0; st[29] = 0
            return st
        s.astep = step
        IN = {}; base = {0: 0, 29: 0}
        starts = [x for x in L if x in s.entries or x in s.jt or (x - 4 not in s.code and x not in s.isslot)]
        for x in starts: IN[x] = dict(base)
        work = list(starts)
        KEEPS = [16, 17, 18, 19, 20, 21, 22, 23, 29, 30, 0]
        while work:
            x = work.pop(); st = IN[x]; i = s.w(x)
            o = step(i, st)
            if s.is_branch(i) and x + 4 in s.code: o = step(s.w(x + 4), o)
            sc = s.succ(x)
            if sc == 'call':
                o = {r: o[r] for r in KEEPS if r in o}; sc = [x + 8] if x + 8 in s.code else []
            for t in sc or []:
                if t in s.entries: continue        # pode entrar por fora: fica o minimo
                if t not in IN: IN[t] = dict(o); work.append(t)
                else:
                    m = {r: v for r, v in IN[t].items() if o.get(r, None) == v}
                    if m != IN[t]: IN[t] = m; work.append(t)
        s.IN = IN
        # para tras: em todos os caminhos adiante o registrador e base de lw/sw antes de mudar
        TOP = 'T'; ANT = {}
        preds = collections.defaultdict(list)
        for x in L:
            if x in s.isslot: continue
            sc = s.succ(x)
            for t in (sc if isinstance(sc, list) else [x + 8] if sc == 'call' else []): preds[t].append(x)
        def bstep(i, a):
            a = dict(a); e = s.rw(i)
            if e is None: return {}
            for r in e[1]: a.pop(r, None)
            op, rs = i >> 26, i >> 21 & 31
            if op in (0x23, 0x2B, 0x32, 0x3A): a[rs] = -se(i) & 3
            return a
        s.bstep = bstep
        nodes = [x for x in L if x not in s.isslot]; work = nodes[:]; inq = set(work)
        while work:
            x = work.pop(); inq.discard(x); i = s.w(x); sc = s.succ(x)
            if sc is None: a = {}
            elif sc == 'call':
                a = ANT.get(x + 8, TOP)
                a = TOP if a is TOP else {r: v for r, v in a.items() if r in KEEPS}
            else:
                a = TOP
                for t in sc:
                    b = ANT.get(t, TOP)
                    if b is TOP: continue
                    a = dict(b) if a is TOP else {r: v for r, v in a.items() if b.get(r) == v}
            if a is TOP: a = {}
            if s.is_branch(i) and x + 4 in s.code: a = bstep(s.w(x + 4), a)
            a = bstep(i, a)
            if ANT.get(x) != a:
                old = ANT.get(x)
                if old is not None and not set(a.items()) <= set(old.items()): 
                    a = {r: v for r, v in a.items() if old.get(r) == v}
                    if a == old: continue
                ANT[x] = a
                for p in preds[x]:
                    if p not in inq: inq.add(p); work.append(p)
        s.ANT = ANT
    def mod4(s, x, r):
        if r in (0, 29): return 0
        if x in s.isslot and x - 4 in s.code and s.copia != x:
            st = s.IN.get(x - 4)
            if st is None: return None
            return s.astep(s.w(x - 4), st).get(r)
        st = s.IN.get(x, {}); v = st.get(r)
        if v is None: v = s.ANT.get(x, {}).get(r)
        return v

    # ---------------------------------------------- emissao
    NAME = {0x20: 'lb', 0x21: 'lh', 0x23: 'lw', 0x24: 'lbu', 0x25: 'lhu', 0x28: 'sb', 0x29: 'sh', 0x2B: 'sw', 0x22: 'lwl', 0x26: 'lwr', 0x2A: 'swl', 0x2E: 'swr'}
    FLIP = {'lb': 3, 'lbu': 3, 'sb': 3, 'lh': 2, 'lhu': 2, 'sh': 2, 'lw': 0, 'sw': 0, 'lwl': 3, 'lwr': 3, 'swl': 3, 'swr': 3}       # palavra desalinhada: o pedaco certo e o do byte trocado
    def fix(s, i):
        """instrucao unica equivalente no VR4300 (sem excecao de estouro)"""
        op, fn = i >> 26, i & 63
        if op == 8: return i ^ (8 ^ 9) << 26
        if op == 0 and fn in (32, 34): return i | 1
        return i
    def memseq(s, x, i, scratch):
        """(prefixo, instrucao final) de um acesso a memoria; None se for uma instrucao so igual"""
        op, rs, rt = i >> 26, i >> 21 & 31, i >> 16 & 31
        off = ((i & 0xFFFF) ^ 0x8000) - 0x8000; nm = s.NAME[op]; flip = s.FLIP[nm]
        tmp = rt if op < 0x28 and rt and op not in (0x22, 0x26) else scratch
        if rs == 28:
            if s.gp is None: raise SystemExit('%s: uso de $gp em %08x' % (s.n, x))
            a = s.gp + off & 0xFFFFFFFF; a ^= flip; hi, lo = s.hilo(a)
            if tmp is None: return False
            return ['lui $%d,0x%x' % (tmp, hi)], '%s $%d,%d($%d)' % (nm, rt, lo, tmp)
        if not flip: return [], '%s $%d,%d($%d)' % (nm, rt, off, rs)
        m = s.mod4(x, rs)
        if m is not None:
            e = m + off & 3; no = off + ((e ^ flip) - e)
            if -32768 <= no <= 32767: s.stat['alinhado'] += 1; return [], '%s $%d,%d($%d)' % (nm, rt, no, rs)
        s.stat['trocado'] += 1
        if tmp is None: return False
        if off & 3 == 0: return ['xori $%d,$%d,%d' % (tmp, rs, flip)], '%s $%d,%d($%d)' % (nm, rt, off, tmp)
        return ['addiu $%d,$%d,%d' % (tmp, rs, off), 'xori $%d,$%d,%d' % (tmp, tmp, flip)], '%s $%d,0($%d)' % (nm, rt, tmp)
    def dead(s, live, *avoid):
        for r in (1, 25, 24, 15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2):
            if not live >> r & 1 and r not in avoid: return r
        return None
    def seq(s, x, i, live):
        """lista de instrucoes de uma instrucao que nao e salto"""
        op = i >> 26
        if op in s.NAME:
            rs, rt = i >> 21 & 31, i >> 16 & 31
            if rt == 28 and op == 0x23: return []  # ReloadGP: aqui o $gp do jogo e constante, e o do N64 nao pode mudar
            if rt == 28 and op == 0x2B:            # SaveGP: guarda o do jogo, nao o do N64
                if s.gp is None: raise SystemExit('%s: uso de $gp em %08x' % (s.n, x))
                q = s.dead(live, rs); p = q or next(q for q in range(2, 16) if q != rs); hi, lo = s.hilo(s.gp)
                r = ['lui $%d,0x%x' % (p, hi), 'addiu $%d,$%d,%d' % (p, p, lo)] + s.seq(x, i & ~(31 << 16) | p << 16, live | 1 << p)
                return r if q else ['mtc1 $%d,$f2' % p] + r + ['mfc1 $%d,$f2' % p]
            r = s.memseq(x, i, s.dead(live, rt))
            if r is False:                         # o jogo usa todos: um deles espera num registrador de ponto flutuante, que o jogo nao tem
                q = next(q for q in range(2, 16) if q not in (rs, rt)); s.stat['emprestado'] += 1
                r = s.memseq(x, i, q); return ['mtc1 $%d,$f1' % q] + r[0] + [r[1], 'mfc1 $%d,$f1' % q]
            return r[0] + [r[1]]
        if s.gte and op in (0x12, 0x32, 0x3A): return s.gteseq(x, i, live)
        if op == 15 and i & 0xFFFF in (0xBF80, 0x9F80): return ['lui $%d,0x1F80' % (i >> 16 & 31)]      # espelhos dos registradores e do scratchpad: no N64 so o endereco baixo existe
        rs = i >> 21 & 31
        if op in (8, 9) and i >> 16 & 31 == 28: return []      # partida do jogo montando o $gp dele: o do N64 nao pode mudar
        if rs == 28 and op in (8, 9):              # endereco relativo ao $gp
            if s.gp is None: raise SystemExit('%s: uso de $gp em %08x' % (s.n, x))
            a = s.gp + (((i & 0xFFFF) ^ 0x8000) - 0x8000) & 0xFFFFFFFF; rt = i >> 16 & 31
            hi, lo = s.hilo(a); return ['lui $%d,0x%x' % (rt, hi), 'addiu $%d,$%d,%d' % (rt, rt, lo)]
        e = s.rw(i)
        if e is None: raise SystemExit('%s: instrucao sem traducao %08x em %08x' % (s.n, i, x))
        if op == 0 and i & 63 == 0x25 and i >> 11 & 31 == 29 and not {rs, i >> 16 & 31} & {0, 28, 29} and not live >> 1 & 1:
            # partida montando a pilha com o tamanho da RAM (or $sp,topo,0x80000000). O jogo pode ter sido ligado para os 8 MB do kit de desenvolvimento: no PS1 a RAM se repete a cada 2 MB
            return ['or $1,$%d,$%d' % (rs, i >> 16 & 31), 'addiu $1,$1,-1', 'sll $1,$1,11', 'srl $1,$1,11', 'addiu $1,$1,1', 'lui $29,0x8000', 'addu $29,$29,$1']      # -1 e +1: a pilha pode comecar bem no fim dos 2 MB
        if op == 0 and i & 63 in (0x20, 0x21, 0x25) and {rs, i >> 16 & 31} == {0, 28} and s.gp is not None:      # move rX,$gp
            rd = i >> 11 & 31; hi, lo = s.hilo(s.gp); return ['lui $%d,0x%x' % (rd, hi), 'addiu $%d,$%d,%d' % (rd, rd, lo)] if rd not in (0, 28) else []
        if 28 in e[0]: raise SystemExit('%s: uso de $gp em %08x' % (s.n, x))
        if 28 in e[1]: return []                   # o $gp do jogo e constante
        return ['.word 0x%08x' % s.fix(i)]
    def plain(s, x, i, o):
        o.extend(s.seq(x, i, s.live_after(x) if x not in s.isslot else s.ALLREGS))
    def branch(s, x, i):
        o = s.out; op, rs, rt, fn = i >> 26, i >> 21 & 31, i >> 16 & 31, i & 63
        ds = s.w(x + 4) if x + 4 in s.code else 0
        rd_, wr_ = s.rw(i)
        call = op == 3 or (op == 0 and fn == 9) or (op == 1 and rt & 16)
        t = None if op == 0 else s.target(x, i)
        muda = s.troca and t is not None and s.troca[0] <= t < s.troca[1] and not s.troca[0] <= x < s.troca[1]
        far = t is not None and (t not in s.code or muda)
        # registradores vivos depois do slot
        sc = s.succ(x)
        la = s.ALLREGS
        if isinstance(sc, list):
            la = 0
            for q in sc: la |= s.live.get(q, 0xFFFFFFFF)
        dseq = [] if ds == 0 else s.seq(x + 4, ds, la | sum(1 << r for r in rd_))
        drd, dwr = s.rw(ds) if ds else ((), ())
        slot = 'nop'
        volta = op == 0 and fn == 8 and (rs == 31 or x in s.volta); needat = far or (op == 0 and not volta)
        pre_ok = not (set(dwr) & set(rd_)) and not (call and (31 in drd or 31 in dwr))
        latch = None
        if dseq:
            if len(dseq) == 1 and not (needat and (1 in drd or 1 in dwr or '$1,' in dseq[0] or '($1)' in dseq[0])): slot = dseq[0]
            elif pre_ok: o.extend(dseq)
            elif len(dseq) > 1 and not needat:
                o.extend(dseq[:-1]) if not (set(dwr) & set(rd_)) else None
                if set(dwr) & set(rd_):            # carga em registrador que o proprio salto testa
                    r = s.memseq(x + 4, ds, None if 1 in rd_ else 1); tmp = 1
                    if 1 in rd_ or la >> 1 & 1: raise SystemExit('%s: slot sem saida em %08x' % (s.n, x))
                    fin = dseq; reg = dwr[0]
                    fin = [re.sub(r'\$%d\b' % reg, '$1', q) for q in dseq[:-1]]
                    # a base original pode ser o proprio registrador: so troca o destino/temporario
                    fin = s.memseq_tmp(x + 4, ds, 1)
                    o.extend(fin[0]); slot = fin[1]
                else: slot = dseq[-1]
            elif op == 0 and not call and set(dwr) & set(rd_):    # jr rX com slot que muda rX
                o.append('move $1,$%d' % rs); o.append('lw $1,0($1)'); o.extend(dseq[:-1]); 
                o.append('jr $1'); o.append(dseq[-1]); return
            else: raise SystemExit('%s: slot complicado em %08x: %s' % (s.n, x, dseq))
        s.stat['saltos'] += 1
        if op == 0:
            if volta: o += ['jr $%d' % rs, slot]; return
            o += s.ligado(['lw $1,0($%d)' % rs]) + ['jalr $31,$1' if fn == 9 else 'jr $1', slot]
            if fn == 9 and (i >> 11 & 31) != 31: raise SystemExit('jalr sem $ra em %08x' % x)
            return
        if op == 3 or op == 2:
            if s.setsp is not None and t == s.setsp and op == 3: o += ['jal %s_setsp' % s.rt, slot]; return
            if not far:
                if op == 2 and s.espera(x, t): o += ['b G_%08X' % x, slot]; s.gira(x, t); return
                if op == 3: o += ['bal L_%08X' % t if abs(t - x) < 70000 else 'jal L_%08X' % t, slot]
                else: o += ['b L_%08X' % t if abs(t - x) < 70000 else 'j L_%08X' % t, slot]
                return
            if s.b <= t < s.b + len(s.d) and not muda:          # mesma imagem, funcao em C
                s.need.add(t); o += ['%s T_%08X' % ('jal' if op == 3 else 'j', t), slot]; return
            o += s.ligado(['lui $1,0x%x' % s.hilo(t)[0], 'lw $1,%d($1)' % s.hilo(t)[1]]) + ['jalr $31,$1' if op == 3 else 'jr $1', slot]
            return
        nm = {4: 'beq $%d,$%d' % (rs, rt), 5: 'bne $%d,$%d' % (rs, rt), 6: 'blez $%d' % rs, 7: 'bgtz $%d' % rs}.get(op)
        if op == 1: nm = {0: 'bltz', 1: 'bgez', 16: 'bltzal', 17: 'bgezal'}[rt] + ' $%d' % rs
        if far:
            s.need.add(t); lab = 'X_%08X' % x
            o += ['%s,%s' % (nm, lab), slot]
            s.stubs += ['%s: lui $1,0x%x; lw $1,%d($1); jr $1; nop' % ((lab,) + s.hilo(t))]
        elif op != 1 and s.espera(x, t) or op == 1 and not rt & 16 and s.espera(x, t) or op in (4, 5) and s.espera_ocupada(x, t):
            o += ['%s,G_%08X' % (nm, x), slot]; s.gira(x, t)
        else: o += ['%s,L_%08X' % (nm, t), slot]
    def ligado(s, le):
        """le: instrucoes que poem em $1 a palavra guardada no comeco da funcao. Com o modulo ligado ela e o endereco do codigo do N64 (0x80200000 a 0x807FFFFF). O jogo pode
        ter acabado de abrir o modulo na memoria: se a palavra ainda e a do PS1, o acesso a 1F801FF0 cai em ps1aot_aparelho, que liga na hora, e a leitura se repete"""
        if not s.modulos: return le
        return le + ['srl $1,$1,23', 'xori $1,$1,0x100', 'beq $1,$0,.+12', 'lui $1,0x1f80', 'sw $0,0x1ff0($1)'] + le
    def espera(s, x, t):
        """o salto para tras em x fecha um laco que so le memoria, sempre nos mesmos enderecos? Entao o jogo espera um aviso mudar o valor (no PS1, uma interrupcao)"""
        if not s.giro or not x - 64 <= t <= x: return False
        muda = set(); I = [(y, s.w(y)) for y in range(t, x + 8, 4)]
        for y, i in I:
            if y == x and i >> 26 == 2: continue
            if y not in s.code or i >> 26 in (2, 3, 0x28, 0x29, 0x2A, 0x2B, 0x2E, 0x3A) or i >> 26 == 0 and i & 63 in (8, 9, 12) or i >> 26 == 1 and i >> 20 & 1 or i >> 26 in (0x10, 0x12): return False
            muda.update((s.rw(i) or ((), ()))[1])
        fixo = set(range(32)) - muda; leu = False
        for y, i in I:
            le, esc = s.rw(i) or ((), ()); op = i >> 26; ok = all(r in fixo for r in le)
            if 0x20 <= op <= 0x26:
                if not ok and i >> 21 & 31 not in fixo: return False
                leu = True
            for r in esc: fixo.add(r) if ok or op == 15 else fixo.discard(r)
        return leu or not muda                                 # sem ler nada e sem mudar nada: laco parado de vez
    def espera_ocupada(s, x, t):
        """laco curto que sai quando uma palavra da memoria muda, mas que ninguem dentro dele escreve: so um aviso pode muda-la. O que o jogo faz enquanto espera (contar,
        sortear numeros numa funcao pequena) nao muda isso"""
        i = s.w(x); r = i >> 21 & 31 or i >> 16 & 31
        if not s.giro or not x - 128 <= t < x or i >> 21 & 31 and i >> 16 & 31: return False
        I = [(y, s.w(y)) for y in range(t, x + 8, 4)]; V = {}; mexe = set(); E = None; K = []
        def anda(y, i):                                            # valores que se sabem sem rodar: lui, addiu, ori, move
            op, rs, rt = i >> 26, i >> 21 & 31, i >> 16 & 31; im = ((i & 0xFFFF) ^ 0x8000) - 0x8000
            v = (i & 0xFFFF) << 16 if op == 15 else V[rs] + im & 0xFFFFFFFF if op == 9 and rs in V else V[rs] | i & 0xFFFF if op == 13 and rs in V else V[rs | rt] if op == 0 and i & 63 in (0x21, 0x25) and not (rs and rt) and rs | rt in V else None
            if op == 3: [V.pop(q, None) for q in (*range(1, 16), 24, 25, 31)]
            for q in (s.rw(i) or ((), ()))[1]: V.pop(q, None) if v is None else V.__setitem__(q, v)
        for y in range(max(s.b, t - 96), t, 4): anda(y, s.w(y))
        for y, i in I: mexe.update((s.rw(i) or ((), ()))[1])
        if any(i >> 26 == 3 for y, i in I): mexe |= {*range(1, 16), 24, 25}
        for q in list(V): V.pop(q) if q in mexe else None
        for y, i in I:
            op, rs = i >> 26, i >> 21 & 31; e = V[rs] + ((i & 0xFFFF ^ 0x8000) - 0x8000) & 0xFFFFFFFF if rs in V else None
            if y != x and op in (1, 2, 4, 5, 6, 7) or y not in s.code or op == 0 and i & 63 in (8, 9, 12) or op in (0x10, 0x12, 0x32, 0x3A): return False
            if y < x and r in (s.rw(i) or ((), ()))[1]:
                if not 0x20 <= op <= 0x25 or e is None: return False
                E = e
            if 0x28 <= op <= 0x2E: K.append(e)
            if op == 3:
                f = s.target(y, i)
                for z in range(f, f + 160, 4):                     # so funcao pequena que nao chama ninguem
                    if not s.inimg(z) or z not in s.code: return False
                    j = s.w(z); o, b = j >> 26, j >> 21 & 31
                    if j == 0x03E00008: break
                else: return False
                g = {}
                for z in range(f, z + 8, 4):
                    j = s.w(z); o, b, d = j >> 26, j >> 21 & 31, j >> 16 & 31
                    if j == 0x03E00008: continue
                    if o in (1, 2, 3, 4, 5, 6, 7, 0x10, 0x12, 0x32, 0x3A) or o == 0 and j & 63 in (8, 9, 12): return False
                    if 0x28 <= o <= 0x2E: K.append(g[b] + ((j & 0xFFFF ^ 0x8000) - 0x8000) & 0xFFFFFFFF if b in g else None)
                    for q in (s.rw(j) or ((), ()))[1]:
                        if 16 <= q <= 23 or q >= 28: return False
                        g.pop(q, None)
                    if o == 15: g[d] = (j & 0xFFFF) << 16
            anda(y, i)
        return E is not None and None not in K and all(k & ~3 != E & ~3 for k in K)
    giro = True
    def gira(s, x, t):
        g = 'G_%08X' % x; s.stat['esperas'] += 1
        # funcao que e so "j para si mesma": parada de proposito. Dentro de um aviso nada mais a tiraria dali; a ponte avisa e ela volta a quem chamou (ps1aot_solta)
        if x == t and x in s.entries and s.w(x) >> 26 == 2:
            s.stubs += ['%s: lui $1,%%hi(ps1aot_giro_ra); sw $31,%%lo(ps1aot_giro_ra)($1); jal ps1aot_giro; nop; lui $1,%%hi(ps1aot_solta); lw $31,%%lo(ps1aot_solta)($1); beq $31,$0,.+24; sw $0,%%lo(ps1aot_solta)($1); lui $31,%%hi(ps1aot_giro_ra); lw $31,%%lo(ps1aot_giro_ra)($31); jr $31; nop; lui $31,%%hi(ps1aot_giro_ra); lw $31,%%lo(ps1aot_giro_ra)($31); j L_%08X; nop' % (g, t)]
            return
        s.stubs += ['%s: lui $1,%%hi(ps1aot_giro_ra); sw $31,%%lo(ps1aot_giro_ra)($1); jal ps1aot_giro; nop; lui $31,%%hi(ps1aot_giro_ra); lw $31,%%lo(ps1aot_giro_ra)($31); j L_%08X; nop' % (g, t)]
    def memseq_tmp(s, x, i, tmp):
        op, rs, rt = i >> 26, i >> 21 & 31, i >> 16 & 31
        off = ((i & 0xFFFF) ^ 0x8000) - 0x8000; nm = s.NAME[op]; flip = s.FLIP[nm]
        if rs == 28:
            hi, lo = s.hilo((s.gp + off & 0xFFFFFFFF) ^ flip); return ['lui $%d,0x%x' % (tmp, hi)], '%s $%d,%d($%d)' % (nm, rt, lo, tmp)
        if off & 3 == 0: return ['xori $%d,$%d,%d' % (tmp, rs, flip)], '%s $%d,%d($%d)' % (nm, rt, off, tmp)
        return ['addiu $%d,$%d,%d' % (tmp, rs, off), 'xori $%d,$%d,%d' % (tmp, tmp, flip)], '%s $%d,0($%d)' % (nm, rt, tmp)

def sections(lines, stubs, prefix):
    """Uma secao por funcao, para a ordem do codigo na ROM poder seguir o cache de instrucoes . Desvios
    condicionais nao saem da secao: funcoes ligadas por eles ficam juntas. Entre secoes, b/bal viram j/jal."""
    chunks = []; names = []
    for l in lines:
        if l.startswith('#F '): chunks.append([]); names.append(l[3:]); continue
        chunks[-1].append(l)
    owner = {}
    LAB = re.compile(r'^([LTXG]_[0-9A-F]+):'); REF = re.compile(r'^(b\w*)\b[^;]*?\b([LTXG]_[0-9A-F]+)\b')
    for k, c in enumerate(chunks):
        for l in c:
            m = LAB.match(l)
            if m: owner[m.group(1)] = k
    stub = {LAB.match(l).group(1): l for l in stubs}
    up = list(range(len(chunks)))
    def root(k):
        while up[k] != k: up[k] = up[up[k]]; k = up[k]
        return k
    for k, c in enumerate(chunks):
        add = []
        for l in c:
            m = REF.match(l)
            if not m: continue
            if m.group(2) in stub: add.append(stub[m.group(2)]); owner[m.group(2)] = k
            elif m.group(1) not in ('b', 'bal') and owner[m.group(2)] != k:
                a, b = sorted((root(k), root(owner[m.group(2)]))); up[b] = a
        c += add
    groups = collections.defaultdict(list)
    for k in range(len(chunks)): groups[root(k)].append(k)
    out = []
    for r in sorted(groups):
        out += ['.section .text.%s.f_%s,"ax",@progbits' % (prefix, names[r]), '.align 2']
        for k in groups[r]:
            for l in chunks[k]:
                m = REF.match(l)
                if m and m.group(1) in ('b', 'bal') and root(owner[m.group(2)]) != r:
                    l = l.replace(m.group(1) + ' ', {'b': 'j ', 'bal': 'jal '}[m.group(1)], 1)
                out.append(l)
    return out

def discover(a, funcs, cover, native, seeds, sure=(), varre=True, novo=None):
    """Acha funcoes a partir de enderecos conhecidos (entrada, chamadas de outras imagens) e dos jal e ponteiros lui+addiu do
    codigo ja coberto. So aceita o que se le inteiro como codigo; sure: enderecos que com certeza sao funcoes,
    aceitos mesmo pequenos ou espalhados. Preenche funcs e cover; devolve as novas."""
    novo = cover if novo is None else novo       # onde anotar o que for achado: experimentar um candidato nao copia tudo o que ja se conhece
    seeds = set(seeds); found_all = []; sure = set(sure)      # alvo de jal em codigo ja aceito e funcao com certeza, por menor que seja
    for x in sorted(cover) if varre else ():        # ponteiros montados com lui + addiu
        i = a.w(x)
        if i >> 26 == 3: seeds.add(0x80000000 | (i & 0x3FFFFFF) << 2); sure.add(0x80000000 | (i & 0x3FFFFFF) << 2)
        if i >> 26 != 15: continue
        for y in range(x + 4, x + 44, 4):
            if y not in cover: break
            j = a.w(y)
            if j >> 26 == 9 and j >> 21 & 31 == i >> 16 & 31:
                t = ((i & 0xFFFF) << 16) + ((j & 0xFFFF ^ 0x8000) - 0x8000) & 0xFFFFFFFF
                if a.inimg(t) and a.comeca(t): seeds.add(t)
                break
    seeds = {t for t in seeds if a.inimg(t) and t & 3 == 0}
    while seeds:
        t = seeds.pop()
        if t in cover or t in novo or t in native: continue
        seen = set(); todo = [t]; good = True; found = set()
        while todo and good:
            x = todo.pop()
            while x not in seen and x not in cover and x not in novo:
                if not a.inimg(x) or (a.w(x) >> 26 >= 0x20 and a.w(x) >> 21 & 31 == 0 and t not in sure and not a.usa_zero) or not a.instrucao(a.w(x)): good = False; break
                seen.add(x); i = a.w(x)
                if a.is_branch(i):
                    if not a.inimg(x + 4): good = False; break      # desvio na ultima palavra da imagem: e dado
                    seen.add(x + 4); op = i >> 26
                    if op == 0 and i & 63 == 8:
                        if i >> 21 & 31 != 31: todo += a.jump_table(x)
                        break
                    if op == 3: found.add(a.target(x, i))
                    elif op != 0: todo.append(a.target(x, i))
                    if op == 2 or (op == 4 and i >> 16 & 0x3FF == 0): break
                    x += 4
                x += 4
        if not good or not seen or (t not in sure and len(seen) < 4 and not any(a.w(x) == 0x03E00008 for x in seen) and max(seen) + 4 not in cover and max(seen) + 4 not in novo): continue
        lo = min(seen); hi = lo
        while hi in seen: hi += 4                    # daqui em diante pode ser codigo ja conhecido
        if max(seen) >= hi and any(y not in cover and y not in novo for y in range(hi, max(seen))): hi = max(seen) + 4
        if lo != t or (t not in sure and len(seen) * 8 < (hi - lo)): continue
        if varre and t in sure and not a.usa_zero and any(a.w(y) >> 26 >= 0x20 and a.w(y) >> 21 & 31 == 0 for y in seen): a.usa_zero = True      # o jogo guarda coisas no comeco da memoria: deixa de ser sinal de dado
        funcs[t] = hi - t; found_all.append(t); novo.update(range(t, hi, 4)); n_ = {f for f in found if a.inimg(f)}; seeds |= n_; sure |= n_
    return found_all

def lidos(a, cover):
    """enderecos que o codigo le ou grava com lui + deslocamento, com ou sem um indice somado no meio: ali ha dados"""
    r = set()
    for x in cover:
        i = a.w(x)
        if i >> 26 != 15: continue
        q = i >> 16 & 31
        for y in range(x + 4, x + 32, 4):
            if y not in cover: break
            j = a.w(y); op = j >> 26
            if op >= 0x20 and j >> 21 & 31 == q: r.add((i << 16) + ((j & 0xFFFF ^ 0x8000) - 0x8000) & 0xFFFFFFFF); break
            e = (a.rw(j) or ((), ()))[1]
            if q in e and not (op == 0 and j & 63 == 0x21 and (j >> 21 & 31 == q or j >> 16 & 31 == q)): break
            if a.is_branch(j): break
    return r

def parece_dado(a, t, fim):
    """numeros que por acaso se leem como instrucoes: desvio condicional para longe, desvio logo depois de desvio, registradores do sistema ($k0, $k1)"""
    antes = False
    for x in range(t, fim, 4):
        i = a.w(x); op = i >> 26; d = a.is_branch(i); le, esc = a.rw(i) or ((), ())
        if d and antes or 26 in le or 27 in le or 26 in esc or 27 in esc: return True
        if d and op in (1, 4, 5, 6, 7) and not t - 4096 <= a.target(x, i) < fim + 4096: return True
        antes = d
    return False

def vaos(a, funcs, cover, native):
    """O que ninguem cita: funcao sem uso, ou chamada por um endereco calculado. No meio do codigo, o que vem logo depois de uma funcao e outra funcao;
    fora dele, so vale o que abre pilha ou vem depois de um fim de funcao. Tem de se ler inteiro como codigo e terminar. Devolve as novas."""
    todas = []; dado = lidos(a, cover)
    while True:
        cob = sorted(cover); novo = []
        if not cob: return todas
        fins = [x + 4 for x, y in zip(cob, cob[1:]) if y != x + 4]; colado = set(); ult = cob[-1]
        for t in fins:
            while a.inimg(t) and t not in cover and a.w(t) == 0: t += 4
            if a.inimg(t) and t not in cover and t < ult: colado.add(t)
        solto = set()
        for x in range(a.b, a.b + len(a.d) - 7, 4):
            if x not in cover and x not in colado and a.w(x) >> 16 == 0x27BD and a.w(x) & 0x8000 and a.w(x) & 7 == 0: solto.add(x)
        for S in (colado, solto):
            for t in sorted(S):
                if t in cover: continue
                f2, c2 = {}, set(); n = discover(a, f2, cover, native, {t}, {t}, False, c2)
                if t not in f2: continue
                fim = t + f2[t]; W = [a.w(x) for x in range(t, fim, 4)]
                if fim not in cover and not any(w == 0x03E00008 or w >> 16 == 0x1000 or w >> 26 == 2 for w in W) or sum(w == 0 for w in W) * 2 > len(W) or t in dado or parece_dado(a, t, fim): continue
                funcs.update(f2); cover.update(c2); novo += n
        if not novo: return todas
        todas += novo

def calls(data):
    """alvos de jal numa imagem"""
    return {0x80000000 | (i & 0x3FFFFFF) << 2 for i in struct.unpack('<%dI' % (len(data) // 4), data[:len(data) & ~3]) if i >> 26 == 3}

def gte_files(ops):
    """textos de gte_ops.c e gte_ops.S: as contas usadas, uma funcao cada, e a entrada em assembly de cada uma. O codigo do jogo conta que uma operacao do
    GTE usa os registradores de rascunho: em volta de cada conta so sao guardados os que o jogo ainda vai ler."""
    C = ['/* gerado por ps1aot */', '#include "gte64_aot.h"']; S = ['/* gerado por ps1aot */', '#include "gte64_aot.inc"']
    for o, fl in sorted(ops):
        n = '%05x%s' % (o, 'f' if fl else ''); C.append('GTE64_FUNCAO(gte64_f_%s, 0x%05X, %d)' % (n, o, fl)); S.append('PONTE %s' % n)
    return '\n'.join(C) + '\n', '\n'.join(S) + '\n'

def emit(a, prefix, export=(), header=''):
    """texto do .S: uma secao por funcao e, no fim, a tabela (endereco original, codigo). export: enderecos com simbolo global."""
    S = ['/* %s */' % (header or 'gerado por ps1aot; contem codigo do jogo: nao publicar'), '.set noreorder', '.set noat', '.set nomacro']
    img = prefix[4:] if prefix.startswith('aot_') else prefix; al = set(export); pula = set(getattr(a, 'pula', ()))
    for l in sections(a.out, a.stubs, prefix):
        m = re.match(r'^L_([0-9A-F]{8}):(.*)$', l)
        if m and int(m[1], 16) in pula:                            # "desenho" no JSON: com o jogo atrasado a funcao volta sem fazer nada (ponte64.c, ritmo)
            t = int(m[1], 16); pula.discard(t); S += [l[:11], 'lui $1,%hi(ponte_pula)', 'lw $1,%lo(ponte_pula)($1)', 'lui $25,%hi(ponte_pulou)', 'andi $24,$1,1', 'beq $24,$0,L_%08X_vai' % t, 'sw $1,%lo(ponte_pulou)($25)', 'jr $31', 'nop', 'L_%08X_vai:' % t]
            if m[2].strip(): S.append(m[2].strip())
            continue
        if l.startswith('L_') and int(l[2:10], 16) in al: S.append('.globl A_%s_%s' % (img, l[2:10])); S.append('A_%s_%s:' % (img, l[2:10]))
        S.append(l)
    S += ['.section .rodata.%s,"a",@progbits' % prefix, '.align 2', '.globl %s_%s' % (a.table_prefix, img), '%s_%s:' % (a.table_prefix, img)]
    S += ['.word 0x%08x,%s' % (x, l) for x, l in a.table] + ['.word 0,0', '']
    return '\n'.join(S)
