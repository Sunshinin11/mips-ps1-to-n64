"""laco: traduz um laco de desenho do jogo (codigo MIPS do PS1) para microcodigo do RSP.

O RSP executa as mesmas contas de inteiros do R3000A, com os mesmos registradores, mas so enxerga 4 KB. Entao cada endereco do laco e classificado:
  - ponteiro que anda um passo fixo por volta: janela que desliza (com escrita de volta, se o laco grava nela);
  - ponteiro fixo somado a um indice de um byte: tabela, trazida inteira no comeco (indice ate 127; acima disso o RSP desiste e a CPU faz o laco);
  - pilha: fica no RSP;
  - o encaixe na lista de desenho (le o endereco, grava o pacote nele, guarda o lido no pacote): vira uma anotacao, e a CPU encaixa depois.
O que nao cabe nisso levanta NaoDa, com o motivo, e o laco continua na CPU."""
import os, re, sys

class NaoDa(Exception): pass
TMP = (22, 23, 26, 27, 30)                                                   # livres para o tradutor: o laco nao pode usar
UNS, SGN = (7, 16, 17, 18, 19), (1, 3, 5, 8, 9, 10, 11)
MAXI = 128
se = lambda v: ((v & 0xFFFF) ^ 0x8000) - 0x8000

class Laco:
    def __init__(s, a, f, z, n):
        s.a, s.f, s.z, s.n = a, f, z, n; s.acha(); s.analisa(); s.classifica(); s.gera()
    # ---- o laco dentro da funcao
    def acha(s):
        a = s.a; v = {}
        for x in range(s.f, s.f + s.z, 4):
            if x not in a.code or not a.is_branch(a.w(x)): continue
            i = a.w(x); op = i >> 26
            if op == 3 or (op == 0 and i & 63 == 9) or (op == 1 and i >> 20 & 1): raise NaoDa('chama outra funcao em %08x' % x)
            if op in (1, 4, 5, 6, 7) and s.f <= a.target(x, i) <= x: v.setdefault(a.target(x, i), []).append(x)
        if len(v) != 1: raise NaoDa('%d lacos na funcao' % len(v))
        (s.h, t), = v.items()
        if len(t) != 1: raise NaoDa('mais de uma volta para o comeco')
        s.t = t[0]; s.fim = s.t + 8; s.corpo = list(range(s.h, s.fim, 4)); s.slot = {x + 4 for x in s.corpo if a.is_branch(a.w(x))}
        for x in s.corpo:
            i = a.w(x)
            if a.is_branch(i) and x != s.t and not x < a.target(x, i) < s.fim: raise NaoDa('sai do laco no meio, em %08x' % x)
        s.saltos = {a.target(x, a.w(x)) for x in s.corpo if a.is_branch(a.w(x))} - {s.h}
        if s.h - 4 in a.code and a.is_branch(a.w(s.h - 8)): raise NaoDa('entrada por salto')
        # constantes montadas antes do laco
        s.cte = {}
        for x in range(s.f, s.h, 4):
            i = a.w(x); e = a.rw(i)
            for r in (e[1] if e else ()): s.cte.pop(r, None)
            if i >> 26 in (9, 13) and i >> 21 & 31 == 0: s.cte[i >> 16 & 31] = se(i) & 0xFFFFFFFF if i >> 26 == 9 else i & 0xFFFF
            if i >> 26 == 15: s.cte[i >> 16 & 31] = (i & 0xFFFF) << 16
    # ---- valores: ('u',r) o que veio de fora; ('p',r,var,lo,hi) endereco a partir de r; ('b',k,origens) byte << k; ('c',v); ('m',) so os bits 16 a 23; ('n',); ('L',) lido da lista de desenho; ('x',) endereco num caminho e numero em outro
    @staticmethod
    def pt(v): return ('p', v[1], None, 0, 0) if v[0] == 'u' else v
    def junta(s, p, q):
        if p == q: return p
        if p is None or q is None: return ('n',)
        if ('L',) in (p, q): return ('L',)
        a, b = s.pt(p), s.pt(q)
        if a[0] == b[0] == 'p' and a[1] == b[1]: return ('p', a[1], a[2] if a[2] == b[2] else 'n', min(a[3], b[3]), max(a[4], b[4]))
        if p[0] == q[0] == 'b' and p[1] == q[1]: return ('b', p[1], p[2] | q[2])
        return ('x',) if 'p' in (p[0], q[0]) or ('x',) in (p, q) else ('n',)
    def soma(s, p, q):
        if p == ('c', 0): return q
        if q == ('c', 0): return p
        if ('x',) in (p, q): raise NaoDa('conta com registrador que ora e endereco, ora numero')
        if ('L',) in (p, q): raise NaoDa('conta com o valor lido da lista')
        if p[0] == 'c' and q[0] == 'c': return ('c', p[1] + q[1] & 0xFFFFFFFF)
        if q[0] in 'up' and p[0] in 'bnc': p, q = q, p
        if p[0] in 'up':
            p = s.pt(p)
            if q[0] == 'c': d = se(q[1]) if q[1] < 0x8000 or q[1] >= 0xFFFF8000 else None; return ('p', p[1], p[2], p[3] + d, p[4] + d) if d is not None else ('n',)
            if q[0] in 'up': return ('n',)
            return ('p', p[1], q if q[0] == 'b' and p[2] is None else 'n', p[3], p[4])
        return ('n',)
    def passo(s, x, st, anota):
        a = s.a; i = a.w(x); op, rs, rt, rd, sa, fn = i >> 26, i >> 21 & 31, i >> 16 & 31, i >> 11 & 31, i >> 6 & 31, i & 63; g = lambda r: ('c', 0) if r == 0 else st.get(r, ('n',))
        def poe(r, v):
            if r: st[r] = v
        def limpo(*r):
            for q in r:
                if g(q) == ('x',): raise NaoDa('$%d e endereco ou numero, conforme o caminho, em %08x' % (q, x))
                if g(q) == ('L',): raise NaoDa('uso do valor lido da lista em %08x' % x)
        if i == 0: return
        if op == 0:
            if fn == 0:
                limpo(rt); v = g(rt); poe(rd, ('b', v[1] + sa, v[2]) if v[0] == 'b' else ('b', sa, frozenset(['h%d' % v[1]])) if v[0] == 'u' else ('c', v[1] << sa & 0xFFFFFFFF) if v[0] == 'c' else ('n',))
            elif fn in (2, 3): limpo(rt); poe(rd, ('b', 0, frozenset([x])) if sa == 24 or (sa == 16 and g(rt) == ('m',)) else ('n',))
            elif fn in (0x20, 0x21): poe(rd, s.soma(g(rs), g(rt)))
            elif fn == 0x25:
                p, q = g(rs), g(rt); poe(rd, q if p == ('c', 0) else p if q == ('c', 0) else ('L',) if ('L',) in (p, q) and ('c' in (p[0], q[0])) else ('n',))
                if g(rd) == ('n',): limpo(rs, rt)
            elif fn == 0x24:
                limpo(rs, rt); p, q = g(rs), g(rt); poe(rd, ('b', 0, frozenset([x])) if ('c', 0xFF) in (p, q) else ('m',) if ('c', 0xFF0000) in (p, q) else ('n',))
            elif fn in (4, 6, 7, 0x22, 0x23, 0x26, 0x27, 0x2A, 0x2B): limpo(rs, rt); poe(rd, ('n',))
            else: raise NaoDa('instrucao %08x em %08x' % (i, x))
        elif op in (1, 4, 5, 6, 7): limpo(rs, *([rt] if op in (4, 5) else []))
        elif op in (8, 9): poe(rt, s.soma(g(rs), ('c', se(i) & 0xFFFFFFFF)))
        elif op == 12: limpo(rs); poe(rt, ('b', 0, frozenset([x])) if i & 0xFFFF <= 0xFF else ('n',))
        elif op == 13: v = g(rs); poe(rt, ('c', v[1] | i & 0xFFFF) if v[0] == 'c' else v if v == ('L',) else ('n',))
        elif op == 15: poe(rt, ('c', (i & 0xFFFF) << 16))
        elif op in (10, 11, 14): limpo(rs); poe(rt, ('n',))
        elif op == 0x12:
            if rs & 16:
                k = i & 63
                if k not in (6, 0x2D, 0x2E) and not (k in (0x1B, 0x3F) and i >> 19 & 1 and i >> 10 & 1): raise NaoDa('conta do GTE %02x em %08x' % (k, x))
                s.ops.add(k)
            elif rs == 4:
                limpo(rt)
                if rd in (15, 28, 30): raise NaoDa('campo %d do GTE' % rd)
            elif rs in (0, 2):
                if rs == 0 and rd in (15, 28, 29): raise NaoDa('campo %d do GTE' % rd)
                poe(rt, ('n',))
            else: raise NaoDa('troca a matriz no laco')
        elif op in (0x20, 0x21, 0x23, 0x24, 0x25, 0x28, 0x29, 0x2B, 0x32, 0x3A):
            b = g(rs); o = se(i); grava = op in (0x28, 0x29, 0x2B, 0x3A); tam = {0: 1, 4: 1, 1: 2, 5: 2}.get(op & 7, 4)
            if b[0] not in 'up': raise NaoDa('endereco desconhecido em %08x' % x)
            b = s.pt(b); v = g(rt) if op < 0x30 else ('n',)
            if op in (0x32, 0x3A) and rt in (15, 28, 29, 30, 31): raise NaoDa('campo %d do GTE' % rt)
            if b[1] == 29:
                if b[2] is not None or b[3] != b[4]: raise NaoDa('pilha com indice em %08x' % x)
                k = ('s', b[3] + o)
                if grava: st[k] = v
                else:
                    if k not in st: raise NaoDa('le a pilha de fora do laco em %08x' % x)
                    if op == 0x23: poe(rt, st[k])
                    elif op != 0x32: limpo_ = st[k]; poe(rt, ('n',))
            elif b[2] == 'n':
                if op == 0x23: poe(rt, ('L',))
                elif op != 0x2B: raise NaoDa('acesso solto em %08x' % x)
                elif v == ('L',): raise NaoDa('lista gravada na lista')
            else:
                if grava and v == ('L',) and op != 0x2B: raise NaoDa('uso do valor lido da lista em %08x' % x)
                if not grava and op < 0x30: poe(rt, ('b', 0, frozenset([x])) if op in (0x20, 0x24) else ('n',))
            if anota is not None: anota.append((x, op, b[1], b[2], b[3] + o, b[4] + o + tam, grava, v))
        else: raise NaoDa('instrucao %08x em %08x' % (i, x))
    def analisa(s):
        a = s.a; viv = a.live[s.h]; s.ops = set(); s.escritos = set()
        for x in s.corpo:
            e = a.rw(a.w(x)); s.escritos |= set(e[1] if e else ())
        ini = {r: ('c', s.cte[r]) if r in s.cte else ('u', r) for r in range(1, 32)}
        for _ in range(8):
            s.antes = {}; s.acessos = []; pend = {}; st = dict(ini)
            for x in s.corpo:
                if x in s.slot: continue
                if x in pend:
                    q = pend.pop(x); st = {k: s.junta(st.get(k), q.get(k)) for k in set(st) | set(q)} if st is not None else q
                i = a.w(x); s.antes[x] = dict(st)
                if a.is_branch(i):
                    s.passo(x, st, None); s.antes[x + 4] = dict(st); s.passo(x + 4, st, s.acessos); t = a.target(x, i)
                    if x != s.t: pend[t] = {k: s.junta(st.get(k), pend[t].get(k)) for k in st} if t in pend else dict(st)
                    if i >> 26 == 4 and i >> 16 & 0x3FF == 0 and x != s.t: st = None
                else: s.passo(x, st, s.acessos)
            novo = {}; s.anda = {}
            for r in range(1, 32):
                e, b = ini[r], st.get(r, ('n',))
                if not viv >> r & 1: novo[r] = ('n',) if r in s.escritos else e; continue
                if r not in s.escritos or b == e: novo[r] = e
                elif e[0] == 'c': novo[r] = ('u', r)
                elif b == ('x',): novo[r] = b
                elif b == ('L',): raise NaoDa('valor da lista atravessa a volta')
                elif s.pt(b)[0] == 'p' and s.pt(b)[1] == r and s.pt(b)[2] is None: novo[r] = ('u', r); s.anda[r] = (b[3], b[4])
                elif b[0] == 'b' and b[1] == 0: novo[r] = ('b', 0, frozenset(['h%d' % r]))
                else: novo[r] = ('n',)
            if novo == ini: s.no_fim = st; return
            ini = novo
        raise NaoDa('nao consegui acompanhar os enderecos')
    def classifica(s):
        a = s.a; R = {}
        for q in s.acessos: R.setdefault(q[2], []).append(q)
        s.tab, s.jan, s.confere = {}, {}, set(); s.liga = None; solto = []
        for r, L in R.items():
            vs = [q[3] for q in L]
            if r == 29: s.pilha = (min(q[4] for q in L), max(q[5] for q in L)); continue
            if 'n' in vs:
                if any(v != 'n' for v in vs): raise NaoDa('ponteiro $%d usado de dois jeitos' % r)
                solto += L; continue
            if any(v is None for v in vs) and any(v is not None for v in vs): raise NaoDa('ponteiro $%d usado de dois jeitos' % r)
            lo, hi = min(q[4] for q in L), max(q[5] for q in L); rw = any(q[6] for q in L)
            if vs[0] is None: s.jan[r] = (lo, hi, rw)
            else:
                if rw or lo < 0 or r in s.anda: raise NaoDa('tabela $%d fora do padrao' % r)
                k = max(v[1] for v in vs); s.tab[r] = ((MAXI - 1) * (1 << k) + hi + 7 + 7) & ~7
                for v in vs: s.confere |= v[2]
        if solto:
            c = [q for q in solto if not q[6]]; g = [q for q in solto if q[6]]; m = [q for q in s.acessos if q[6] and q[7] == ('L',) and q[2] != 29]
            if len(c) != 1 or len(g) != 1 or len(m) != 1 or m[0][2] not in s.jan or not c[0][0] < g[0][0] < m[0][0]: raise NaoDa('encaixe na lista fora do padrao')
            b = a.w(c[0][0]) >> 21 & 31; q = range(c[0][0], m[0][0], 4)
            if a.w(g[0][0]) >> 21 & 31 != b or a.w(c[0][0]) & 0xFFFF != a.w(g[0][0]) & 0xFFFF: raise NaoDa('encaixe na lista fora do padrao')
            if any(x in s.saltos or a.is_branch(a.w(x)) or (x < g[0][0] and b in (a.rw(a.w(x)) or ((), ()))[1]) for x in q): raise NaoDa('encaixe na lista fora do padrao')
            s.liga = (c[0][0], g[0][0], m[0][0])
        if not hasattr(s, 'pilha'): s.pilha = (0, 0)
        # contador: quantas voltas (para a CPU saber quanto da memoria o laco toca)
        i = a.w(s.t); r = i >> 21 & 31
        if i >> 26 != 5 or i >> 16 & 31 or s.anda.get(r) != (-1, -1): raise NaoDa('fim do laco sem contador')
        s.cont = r
        s.dm = set(s.tab) | set(s.jan) | {29}
        us = set()
        for x in s.corpo:
            e = a.rw(a.w(x)); us |= set(e[0]) | set(e[1])
        if us & {1, 28, 31, *TMP}: raise NaoDa('registradores demais')
        viv = a.live[s.h]; sai = a.live[s.fim]
        s.entra = sorted(r for r in us if r and viv >> r & 1 and r != 29); s.sai = sorted(r for r in s.escritos if sai >> r & 1)
        # so voltam os que alguem ainda le: fora v0 e v1, os de rascunho morrem no fim da funcao. O valor lido da lista e os enderecos daqui nao podem voltar
        for r in list(s.sai):
            lido = r in (2, 3) or 16 <= r < 24
            for x in range(s.fim, s.f + s.z, 4):
                e = a.rw(a.w(x)) or ((r,), ())
                if r in e[0]: lido = True; break
                if r in e[1]: lido = False; break
            if not lido: s.sai.remove(r)
            elif s.no_fim.get(r) in (('L',), ('x',)): raise NaoDa('$%d e usado depois do laco e so o RSP sabe dele' % r)
        for x in range(s.fim, s.f + s.z, 4):
            i = a.w(x)
            if i >> 21 in (0x23 << 5 | 29,) and s.pilha[0] <= se(i) < s.pilha[1]: raise NaoDa('a pilha do laco e lida depois dele')
    # ---- microcodigo
    def raiz(s, v):
        v = s.pt(v) if v else ('n',); return v[1] if v[0] == 'p' and v[1] in s.dm else None
    def gera(s):
        a = s.a; n = s.n; o = s.o = []; at = 0; s.lugar = {}
        for r, z in s.tab.items(): s.lugar[r] = (at, z); at += z
        for r, (lo, hi, rw) in s.jan.items():
            passo = max(abs(v) for v in s.anda.get(r, (0, 0))); z = max(hi - lo + 7, 0)
            z = z + 7 & ~7 if not passo else (z + passo * (3 if passo < 64 else 2) + 7) & ~7; s.lugar[r] = (at, z); at += z
        s.lugar[29] = (at, s.pilha[1] - s.pilha[0] + 7 & ~7); at += s.lugar[29][1]; s.mem = at
        s.D = {r: 4 * k for k, r in enumerate(r for r in s.lugar if r != 29)}
        P = o.append; M = lambda r, d=0: '%%lo(LC_MEM)+%d' % (s.lugar[r][0] + d); REG = lambda r: '%%lo(LC_REG)+%d($0)' % (4 * r); DD = lambda r: '%%lo(LC_D)+%d($0)' % s.D[r]
        P('    .func Laco_%d' % n); P('Laco_%d:' % n)
        for q in ('jal LC_Entra', 'nop'): P(q)
        if s.ops & {0x1B, 0x3F}: P('jal LC_Luz'); P('nop')
        for r in s.entra: P('lw $%d,%s' % (r, REG(r)))
        F = lambda r: 'li $26,%%lo(LCF%d_%d)' % (n, r); s.fichas = []
        for r in s.lugar:                                                    # ficha da janela ou tabela: onde fica, bytes - 1, folga antes do ponteiro, onde esta a diferenca de endereco
            if r == 29: continue
            s.fichas += ['LCF%d_%d: .word LC_MEM + %d, LC_D + %d\n    .half %d, %d' % (n, r, s.lugar[r][0], s.D[r], s.lugar[r][1] - 1, s.jan[r][0] if r in s.jan else 0)]
            for q in (F(r), 'jal LC_Abre', 'move $27,$%d' % r, 'move $%d,$27' % r): P(q)
        P('li $29,%s' % M(29, -s.pilha[0]))
        for x in s.corpo:
            if x in s.slot: continue
            if x == s.h:
                P('LCC%d:' % n)
                for r, (lo, hi, rw) in s.jan.items():
                    if r in s.anda:
                        for q in ('li $23,' + M(r, s.lugar[r][1] - hi), 'slt $22,$23,$%d' % r, 'bnez $22,LCD%d_%d' % (n, r), F(r), 'LCW%d_%d:' % (n, r)): P(q)
                h = sorted(int(q[1:]) for q in s.confere if isinstance(q, str))      # indices que vem da volta anterior: conferidos aqui, porque a ultima volta le um que ninguem usa
                if h:
                    r = h[0]
                    for q in h[1:]: P('or $22,$%d,$%d' % (r, q)); r = 22
                    s.testa(r)
            elif x in s.saltos: P('LCL%d_%08X:' % (n, x))
            i = a.w(x)
            if a.is_branch(i): s.salto(x, i)
            else: s.uma(x, i)
        # saida
        for r, (lo, hi, rw) in s.jan.items():
            if rw:
                P('jal LC_Fecha'); P(F(r))
        for r in s.sai:
            v = ('u', r) if r in s.anda else None
            if s.raiz(v) is not None: P('lw $22,' + DD(r)); P('addu $%d,$%d,$22' % (r, r))
            P('sw $%d,%s' % (r, REG(r)))
        P('j LC_Sai'); P('li $22,1')
        for r, (lo, hi, rw) in s.jan.items():                                # o ponteiro chegou ao fim da janela: ela anda (e antes guarda o que mudou, se o laco grava nela)
            if r in s.anda:
                for q in ('LCD%d_%d:' % (n, r), 'jal ' + ('LC_Desliza' if rw else 'LC_Abre'), 'move $27,$%d' % r, 'j LCW%d_%d' % (n, r), 'move $%d,$27' % r): P(q)
        P('    .endfunc')
        if s.mem > 2400: raise NaoDa('%d bytes de janelas e tabelas: nao cabe no RSP' % s.mem)
    def testa(s, r):
        for q in ('sltiu $22,$%d,%d' % (r, MAXI), 'beqz $22,LC_Desiste', 'nop'): s.o.append(q)
    def real(s, x, r, tmp):
        """registrador com o valor que o jogo espera: os enderecos do laco sao da memoria do RSP"""
        q = s.raiz(s.antes[x].get(r)) if r else None
        if q is None: return r
        if q == 29: raise NaoDa('endereco da pilha usado como valor em %08x' % x)
        s.o += ['lw $%d,%%lo(LC_D)+%d($0)' % (tmp, s.D[q]), 'addu $%d,$%d,$%d' % (tmp, tmp, r)]; return tmp
    def salto(s, x, i):
        a = s.a; op, rs, rt = i >> 26, i >> 21 & 31, i >> 16 & 31; d = a.w(x + 4); P = s.o.append
        rs = s.real(x, rs, 26); usa = [rs] + ([rt] if op in (4, 5) else [])
        if op in (4, 5) and s.raiz(s.antes[x].get(rt)) is not None: raise NaoDa('compara enderecos em %08x' % x)
        if d:
            w = set((a.rw(d) or ((), ()))[1])
            if rs in w: P('move $26,$%d' % rs); rs = 26
            if op in (4, 5) and rt in w: P('move $27,$%d' % rt); rt = 27
            s.uma(x + 4, d)
        t = 'LCC%d' % s.n if x == s.t else 'LCL%d_%08X' % (s.n, a.target(x, i))
        P({1: ('bgez' if rt & 1 else 'bltz') + ' $%d,%s' % (rs, t), 4: 'beq $%d,$%d,%s' % (rs, rt, t), 5: 'bne $%d,$%d,%s' % (rs, rt, t), 6: 'blez $%d,%s' % (rs, t), 7: 'bgtz $%d,%s' % (rs, t)}[op]); P('nop')
    def uma(s, x, i):
        a = s.a; op, rs, rt, rd, fn = i >> 26, i >> 21 & 31, i >> 16 & 31, i >> 11 & 31, i & 63; P = s.o.append; st = s.antes[x]; G = lambda r, h=0: '%%lo(LC_GTE)+%d($0)' % (r * 4 + h)
        if i == 0: return
        if op == 0x12:
            if rs & 16: P('jal LC_G%02X' % (i & 63)); P('nop')
            elif rs == 4:
                if rd in (29, 31): return
                r = s.real(x, rt, 22); P('sh $%d,%s' % (r, G(rd, 2)) if rd in UNS else 'sw $%d,%s' % (r, G(rd)))
            elif rt: P(('lh $%d,%s' % (rt, G(rd, 2)) if rd in SGN else 'lw $%d,%s' % (rt, G(rd))) if rs == 0 else 'lw $%d,%s' % (rt, G(rd + 32)))
            if rs in (0, 2) and s.confere & {x}: s.testa(rt)
            return
        if op >= 0x20:
            off = se(i); nm = {0x20: 'lb', 0x21: 'lh', 0x23: 'lw', 0x24: 'lbu', 0x25: 'lhu', 0x28: 'sb', 0x29: 'sh', 0x2B: 'sw'}.get(op); fl = {'lb': 3, 'lbu': 3, 'sb': 3, 'lh': 2, 'lhu': 2, 'sh': 2}.get(nm, 0)
            if s.liga and x == s.liga[0]: P('move $%d,$0' % rt); return
            if s.liga and x == s.liga[1]:
                r = s.real(x, rt, 23); P('lw $22,%lo(LC_LP)($0)')
                if off: P('addiu $26,$%d,%d' % (rs, off)); rs = 26
                P('sw $%d,0($22)' % rs); P('sw $%d,4($22)' % r); return
            if op == 0x32: P('lw $22,%d($%d)' % (off, rs)); P('sw $22,' + G(rt)); (P('sh $0,' + G(rt)) if rt in UNS else None); return
            if op == 0x3A: P('lw $22,' + G(rt)); P('sw $22,%d($%d)' % (off, rs)); return
            if op >= 0x28: rt = s.real(x, rt, 23)
            b = '%d($%d)' % (off, rs)
            if fl:
                m = 0 if rs == 29 else a.mod4(x, rs)
                if m is not None: e = m + off & 3; b = '%d($%d)' % (off + ((e ^ fl) - e), rs)
                else:
                    (P('addiu $22,$%d,%d' % (rs, off)) if off else None); P('xori $22,$%d,%d' % (22 if off else rs, fl)); b = '0($22)'
            P('%s $%d,%s' % (nm, rt, b))
            if s.liga and x == s.liga[2]:
                for q in ('lw $22,%lo(LC_LP)($0)', 'lw $23,%%lo(LC_D)+%d($0)' % s.D[s.raiz(st[rs])], 'addu $23,$23,$%d' % rs, 'addiu $23,$23,%d' % off, 'sw $23,8($22)', 'jal LC_Anota', 'addiu $22,$22,12'): P(q)
        elif op == 0 and fn in (0x20, 0x21) or op in (8, 9) or (op == 0 and fn == 0x25 and 0 in (rs, rt)):
            P('.word 0x%08x' % i)                                             # soma de endereco: vale igual na memoria do RSP
        else:
            r1 = s.real(x, rs, 22) if not (op == 0 and fn < 4) and op != 15 else rs; r2 = s.real(x, rt, 23) if op == 0 else rt
            P('.word 0x%08x' % (i & ~(0x3FF << 16) | r1 << 21 | r2 << 16))
        w = (a.rw(i) or ((), ()))[1]
        if x in s.confere: s.testa(w[0])
    # ---- entrada e saida no codigo da CPU
    def entrada(s):
        V = lambda r: '%%lo(laco64_r)+%d($1)' % (4 * r); viv = lambda x: {r for r in (*range(2, 16), 24, 25) if s.a.live[x] >> r & 1}; guarda = sorted(set(s.entra) | viv(s.h)); volta = sorted(set(s.sai) | viv(s.fim))
        o = ['lui $1,%hi(laco64_r)'] + ['sw $%d,%s' % (r, V(r)) for r in guarda]
        o += ['or $1,$31,$0', 'jal gte64_p_laco%d' % s.n, 'nop', 'lui $1,%hi(laco64_r)', 'beq $2,$0,L_%08X_cpu' % s.h, 'nop'] + ['lw $%d,%s' % (r, V(r)) for r in volta] + ['j L_%08X' % s.fim, 'nop', 'L_%08X_cpu:' % s.h] + ['lw $%d,%s' % (r, V(r)) for r in guarda]
        return o
    def saida(s):
        V = lambda r: '%%lo(laco64_c)+%d($1)' % (4 * r); L = sorted(set(s.sai) | {r for r in range(2, 26) if s.a.live[s.fim] >> r & 1})
        return ['lui $1,%hi(laco64_c)'] + ['sw $%d,%s' % (r, V(r)) for r in L] + ['or $1,$31,$0', 'jal gte64_p_lacoc', 'nop', 'lui $1,%hi(laco64_c)'] + ['lw $%d,%s' % (r, V(r)) for r in L]
    def ficha(s):
        T = ''.join('{ %d, 0, %d, 0, 0 }, ' % (r, z) for r, z in s.tab.items()); J = ''.join('{ %d, %d, %d, %d, %d }, ' % (r, lo, hi + s.lugar[r][1], max(abs(v) for v in s.anda.get(r, (0, 0))), rw) for r, (lo, hi, rw) in s.jan.items())
        return '{ %d, %d, %d, 0x%08X, %d, { %s%s{ 0 } } }' % (*s.onde, s.cont, sum(1 << r for r in s.sai), bool(s.ops & {0x1B, 0x3F}), T, J)

def monta(m, L):
    """um microcodigo com estes lacos: so entram as contas do GTE que eles usam"""
    ops = {'%02X' % k for q in L for k in q.ops}; t = re.sub(r'@SE ([0-9A-F ]+)@\n(.*?)@FIM@\n', lambda x: x[2] if ops & set(x[1].split()) else '', m, flags=re.S)
    return t.replace('@COMANDOS@', '\n'.join('        RSPQ_DefineCommand Laco_%d, 16' % q.n for q in L)).replace('@MEM@', str(max(q.mem for q in L))).replace('@FICHAS@', '\n'.join(f for q in L for f in q.fichas)).replace('@LACOS@', '\n'.join('\n'.join(q.o) for q in L))
def conta(t):
    """instrucoes de um texto de microcodigo (o que vem depois de .text)"""
    n = 0; mac = {}; dentro = None
    for l in t[t.index('.text\n'):].split('\n'):
        l = re.sub(r'^\w+:', '', l.split('#')[0].strip()).strip()
        if l.startswith('.macro'): dentro = l.split()[1]; mac[dentro] = 0
        elif l.startswith('.endm'): dentro = None
        elif l and (l[0] != '.' or l.startswith('.word')):
            if dentro: mac[dentro] += 1
            else: n += mac.get(l.split()[0], 1)
    return n
CABE = 860                                                                    # instrucoes que sobram ao lado da fila de comandos da libdragon

def arquivos(L):
    """({nome: fonte} dos microcodigos, tabela em C, entradas em assembly). Lacos vizinhos na lista ficam juntos enquanto couberem"""
    m = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'rsp_laco64.inc')).read(); G = []
    for q in L:
        if G and conta(monta(m, G[-1] + [q])) <= CABE: G[-1].append(q)
        elif conta(monta(m, [q])) > CABE: sys.exit('rsp: o laco de %08x nao cabe na memoria de codigo do RSP: tire-o da lista' % q.f)
        else: G.append([q])
    for i, g in enumerate(G):
        for k, q in enumerate(g): q.onde = (i, k)
    u = {'rsp_laco%d' % i: monta(m, g) for i, g in enumerate(G)}
    c = '/* gerado por laco.py */\n#include <libdragon.h>\n#include "laco64.h"\n' + ''.join('DEFINE_RSP_UCODE(%s);\n' % n for n in u)
    c += 'rsp_ucode_t *const laco64_u[] = { %s };\n' % (', '.join('&' + n for n in u) or '0')
    c += 'const Laco64 laco64_t[] = {\n%s};\n' % (''.join('    %s,\n' % q.ficha() for q in L) or '    { 0 }\n')
    c += ''.join('int gte64_f_laco%d(void) { return laco64(%d); }\n' % (q.n, q.n) for q in L) + 'void gte64_f_lacoc(void) { laco64_confere(); }\n'
    return u, c, ''.join('PONTE laco%d\n' % q.n for q in L) + 'PONTE lacoc\n'
