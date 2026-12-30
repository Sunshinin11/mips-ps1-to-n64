#!/usr/bin/env python3
"""Traduz as imagens descritas num JSON: python3 translate.py jogo.json SAIDA/ [--check]

Cada imagem vira SAIDA/NOME.S (uma secao por funcao + tabela ps1aot_NOME). O formato do JSON esta no README."""
import contextlib, io, json, re, struct, sys
from pathlib import Path
from ps1aot import Aot, calls, discover, vaos, emit, gte_files
sys.path.insert(0, str(Path(__file__).resolve().parent / 'ponte')); import ponte, marcas
sys.path.insert(0, str(Path(__file__).resolve().parent / 'laco')); import laco
LIBS = 'LIBSPU LIBSND LIBCD LIBDS LIBGPU LIBGTE LIBGS LIBAPI LIBETC LIBPAD LIBCARD LIBMCRD LIBPRESS'.split()

num = lambda v: int(v, 0) if isinstance(v, str) else v

def load(cfg, img):
    d = (cfg.parent / img['file']).read_bytes(); base, gp, entry = num(img.get('base')), num(img.get('gp')), [num(e) for e in img.get('entry', [])]
    if d[:8] == b'PS-X EXE':
        pc, hgp, addr, size = struct.unpack_from('<4I', d, 16)
        return d[2048:2048 + size], addr, gp or hgp or None, entry + [pc]
    if base is None: sys.exit('%s: falta "base" (o arquivo nao e PS-X EXE)' % img['name'])
    return d, base, gp, entry

def why(a, t):
    """por que a funcao em t nao pode ser traduzida"""
    for x in range(t, t + 4096, 4):
        if not a.inimg(x): return 'sai da imagem'
        i = a.w(x); op = i >> 26
        if op in (0x10, 0x11, 0x13): return 'COP%d em %08x' % (op & 3, x)
        if (op == 0x12 or op in (0x32, 0x3A)) and a.rw(i) is None: return 'GTE em %08x%s' % (x, '' if a.gte else ' (ligue "gte" no JSON)')
        if op == 0 and i & 63 == 12: return 'syscall em %08x' % x
        if i == 0x03E00008: break
        if op == 0 and i & 63 == 8: return 'salto por registrador em %08x (chamada da BIOS?)' % x
    return 'padrao que a ferramenta nao reconhece'

def find_gp(a, cover):
    """valor do $gp montado pelo codigo de partida (lui + addiu)"""
    for x in sorted(cover):
        i = a.w(x)
        if i >> 16 == 0x3C1C:                                      # lui $gp
            for y in range(x + 4, x + 64, 4):
                j = a.w(y) if a.inimg(y) else 0
                if j >> 16 == 0x279C: return ((i & 0xFFFF) << 16) + ((j & 0xFFFF ^ 0x8000) - 0x8000) & 0xFFFFFFFF
    return None

def base_errada(d, b):
    """endereco de carga que combina com o codigo, se o do JSON nao combina; None se esta certo. Quase todo alvo de jal e o comeco de uma funcao: abre pilha ou vem
    logo depois de um jr $ra. Com a base errada os alvos caem no meio das funcoes, e uma outra distancia acerta quase todos"""
    W = struct.unpack('<%dI' % (len(d) // 4), d[:len(d) & ~3]); n = len(W)
    A = {t for t in (0x80000000 | (w & 0x3FFFFFF) << 2 for w in W if w >> 26 == 3) if b <= t < b + len(d)}
    if len(A) < 30: return None
    ini = {k for k in range(2, n) if W[k] and (W[k] >> 16 == 0x27BD and W[k] & 0x8000 or W[k - 2] == 0x03E00008)}
    conta = lambda x: sum((t - x >> 2) in ini for t in A); agora = conta(b)
    if agora * 2 > len(A): return None
    v, x = max((conta(b + k), b + k) for k in range(-4096, 4097, 4)); return x if v * 10 > len(A) * 7 else None

def tira_dados(a, funcs, cover, keep, fora, aponta):
    """tabelas e mapas que por acaso se leem como codigo. Codigo de verdade fica junto, e no meio dele sempre ha prova: uma funcao que abre pilha, que chama outra conhecida
    ou que alguem de fora do pedaco chama. Pedaco isolado sem prova nenhuma, antes da primeira ou depois da ultima, e dado. Devolve o que saiu"""
    L = sorted(funcs); fim = lambda f: f + funcs[f]; I = []
    for f in L:
        if I and (f - I[-1][1] < 64 and all(a.w(x) == 0 for x in range(I[-1][1], f, 4)) or f < I[-1][1]): I[-1][2].append(f); I[-1][1] = max(I[-1][1], fim(f))
        else: I.append([f, fim(f), [f]])
    J = {f: {a.target(x, a.w(x)) for x in range(f, fim(f), 4) if a.inimg(x) and a.w(x) >> 26 == 3} for f in L if f not in keep}; quem = {}
    for f, s in J.items():
        for t in s: quem.setdefault(t, set()).add(f)
    def prova(f): return f in keep or f in fora or a.abre_pilha(f) or any(t in funcs and t != f for t in J[f]) or any(g != f for g in quem.get(f, ()))
    P = [f for f in L if prova(f)]
    if not P: return set()
    sai = []
    for p, q, fs in I:
        if q <= P[0] or p > P[-1]: sai += [f for f in fs]
        elif p < P[0]:                                             # colado no comeco do codigo: fica o que uma tabela aponta
            for f in fs:
                if f in aponta or f >= P[0]: break
                sai.append(f)
    for f in sai: del funcs[f]
    fica = {x for f in funcs for x in range(f, fim(f), 4)}
    if sai: print('%s: %d pedacos de dados que pareciam codigo ficaram de fora' % (a.n, len(sai)))
    return cover - fica

def main():
    if len(sys.argv) < 3: sys.exit(__doc__)
    extra = {}
    while True:                                                    # com "ponte", o que nao se traduz e tem modulo no kit vai para o modulo, e a conta recomeca
        saida = io.StringIO(); novas = {}
        with contextlib.redirect_stdout(saida): r = passada(extra, novas)
        if not novas: print(saida.getvalue(), end=''); return r
        extra.update(novas)

def mexe_no_aparelho(a, funcs, keep, raizes):
    """funcoes alcancaveis que falam direto com o aparelho do PS1 (0x1F801000 em diante) em vez de pedir a biblioteca"""
    ini = sorted(f for f in funcs if f not in keep); R = {}; vai = set(raizes); foi = set()
    while vai:
        f = vai.pop()
        if f in foi or f not in funcs or f in keep: continue
        foi.add(f); alto = {}
        for x in range(f, f + funcs[f], 4):
            if not a.inimg(x): break
            i = a.w(x); op, rs, rt, im = i >> 26, i >> 21 & 31, i >> 16 & 31, ((i & 0xFFFF) ^ 0x8000) - 0x8000
            if op in (2, 3): vai.add(a.target(x, i))
            if op == 15: alto[rt] = (i & 0xFFFF) << 16
            elif op == 0x23 and rs in alto:                         # o endereco do aparelho pode estar guardado numa variavel
                p = a.dado(alto[rs] + im & 0xFFFFFFFC)
                if p is not None and 0x1F801000 <= p < 0x1F803000: R.setdefault(f, p)
                if rt == rs: alto.pop(rt)
            elif rs in alto and op in (9, 13):
                t = alto[rs] + im & 0xFFFFFFFF; vai.add(t)
                if 0x1F801000 <= t < 0x1F803000: R.setdefault(f, t)
            elif rs in alto and op >= 0x20 and 0x1F801000 <= (alto[rs] + im & 0xFFFFFFFF) < 0x1F803000: R.setdefault(f, alto[rs] + im)
    return R

def pede_lacos(a, pedido, simb, funcs, keep, n, feitos):
    """"rsp" no JSON: funcoes cujo laco vai para o RSP (laco/laco.py). O que nao serve fica na CPU, com o motivo"""
    for q in pedido.get('lacos', []):
        f = num(q) if str(q)[:2] == '0x' or not isinstance(q, str) else simb.get(q)
        if f is None: print('rsp: nao sei o endereco de %s: escreva 0x... ou de os simbolos em "ponte"' % q)
        if f not in funcs or f in keep: continue
        try: l = laco.Laco(a, f, funcs[f], n + len(feitos))
        except laco.NaoDa as e: print('rsp: %s fica na CPU: %s' % (q, e)); continue
        feitos.append(l); a.labels |= {l.h, l.fim}; a.lacos[l.h] = l.entrada() + a.lacos.get(l.h, [])
        if pedido.get('confere'): a.lacos[l.fim] = a.lacos.get(l.fim, []) + ['L_%08X_lc:' % l.fim] + l.saida()
        print('rsp: laco %d = %s, %d instrucoes, %d bytes de janelas e tabelas' % (l.n, q, len(l.corpo), l.mem))

def passada(extra, novas):
    cfg = Path(sys.argv[1]); out = Path(sys.argv[2]); out.mkdir(parents=True, exist_ok=True)
    j = json.loads(cfg.read_text()); native = {num(k): v for k, v in j.get('native', {}).items()}; full = set(j.get('full_state', []))
    imgs = {i['name']: (i,) + load(cfg, i) for i in j['images']}
    for n, (i, d, b, g, e) in imgs.items():                       # o arquivo e arredondado para setores: a sobra de zeros no fim pode cair em cima do lugar de outro modulo
        for o, x, c, *_ in imgs.values():
            if o is not i and b < c < b + len(d) and b + len(d) - c < 2048 and not any(d[c - b:]) and 'limit' not in i: i['limit'] = c
    # dados do executavel (sons, por exemplo) guardados no lugar onde os modulos entram depois: o que o jogo chama ali e dos modulos, nao dele
    for n, (i, d, b, *_) in imgs.items():
        c = min((c for o, x, c, *_ in imgs.values() if not o.get('resident') and b < c < b + len(d)), default=None)
        if not i.get('resident') or c is None or 'limit' in i: continue
        J = [b + k for k in range(c - b & ~3, len(d) - 3, 4) if d[k:k + 4] == b'\x08\0\xe0\x03']; f = c
        while J and J[0] - f < 4096: f = J.pop(0) + 8              # codigo de partida: roda uma vez e da lugar aos modulos
        if len(J) < 4: i['limit'] = f; i['troca'] = (c, f); print('%s: de %08x em diante so ha dados, no lugar dos modulos' % (n, f))
    for n, (i, d, b, *_) in imgs.items():
        x = base_errada(d, b)
        if x is not None: sys.exit('%s: o endereco de carga 0x%08x nao combina com o codigo; com 0x%08x as chamadas batem. Corrija "base"%s' % (n, b, x, ', ou comece o "corte" %d bytes depois (palavras a mais antes do modulo)' % (b - x) if 0 < b - x < 4096 else ''))
    pt = j.get('ponte'); usadas = set(); fichas = []; F = {}; so_dela = {n: {} for n in imgs}; nomes = {n: {} for n in imgs}
    if pt is not None:
        pt = pt if isinstance(pt, dict) else {}; F, _ = ponte.tabela(); S = {}
        for p in [pt['simbolos']] if isinstance(pt.get('simbolos'), str) else pt.get('simbolos', []): S.update(ponte.simbolos(cfg.parent / p))
        S.update({n: num(v) for n, v in pt.get('funcoes', {}).items()})
        for nome, (i, d, b, g, e) in imgs.items():
            nm, nt = nomes[nome], so_dela[nome]                          # cada imagem tem os seus: modulos diferentes usam o mesmo endereco
            if pt.get('marcas', True):
                R, vers = marcas.reconhece(d, b); nm.update(R)
                if R: print('%s: %d funcoes da Sony reconhecidas (%s)' % (nome, len(R), ', '.join('%s %s.%s' % (l, v[0], v[1:]) for l, v in sorted(vers.items()) if l in LIBS)))
            outras = [(c, c + len(x)) for o, x, c, *_ in imgs.values() if o is not i]
            for n, t in S.items():
                if b <= t < b + len(d) and (i.get('resident') or not any(p <= t < q for p, q in outras)): nm[t] = n       # o que o usuario disse vale mais
            for t, n in nm.items():
                if n == 'SetSp': j.setdefault('setsp', t)
                elif n in F and F[n][0] == 'A': nt[t] = 'pt_' + n
            B, fora = ponte.reconhece(d, b)
            for t, n in B.items(): nt[t] = 'ps1aot_a_' + n[1:] if n[0] == '*' else 'pt_' + n
            for t, n in sorted(fora.items()): print('%s: %08x chama a %s, que o kit nao tem' % (nome, t, n))
            nt.update({t: v for (o, t), v in extra.items() if o == nome}); nt.update({t: v for t, v in native.items() if b <= t < b + len(d)})
    geral = native
    resident = max([b + len(d) for i, d, b, g, e in imgs.values() if i.get('resident')], default=0)
    Aot.modulos = pt is not None and any(not i.get('resident') for i, *_ in imgs.values())
    Aot.outras = [(b, d) for i, d, b, *_ in imgs.values() if i.get('resident')]; gp_geral = None
    achou = set(); bad = 0; todos = []; gte = {'gte': bool(j.get('gte', j.get('ponte') is not None)), 'gte_flag': bool(j.get('gte_flag'))}; ops = set()
    for name, (i, data, base, gp, entry) in sorted(imgs.items(), key=lambda q: not q[1][0].get('resident')):      # as sempre presentes primeiro: os modulos usam o $gp delas
        if 'limit' in i: data = data[:num(i['limit']) - base]
        native = {**geral, **so_dela[name]}; nome_de = nomes[name]
        a = Aot(name, data, base, gp, num(j.get('setsp')), resident, **gte); a.light = lambda sym: sym not in full; a.nomes = set(nome_de); a.troca = i.get('troca')
        funcs = {}; cover = set(); keep = {t for t in native if a.inimg(t)}
        for t in keep: funcs[t] = 4; cover.update(range(t, t + 4, 4))
        seeds = set(entry) | {num(f) for f in i.get('functions', [])}
        # chamadas e ponteiros das outras imagens. O que cai dentro da propria imagem que cita e dela, mesmo que outro modulo use o mesmo endereco
        vizinhas = [(d, c, o['troca'][0] if 'troca' in o else num(o['limit']) if 'limit' in o else c + len(d)) for o, d, c, *_ in imgs.values() if o is not i]      # "troca": o fim da imagem e dividido com os modulos
        fora = {t for d, c, z in vizinhas for t in calls(d) if not c <= t < z and a.inimg(t) and t & 3 == 0}; seeds |= fora
        # funcoes citadas so em tabelas de dados: endereco para dentro desta imagem, logo depois do fim de outra funcao (jr $ra + delay slot)
        aponta = set()
        if j.get('ponteiros', True):
            for d, c, z in vizinhas + [(imgs[name][1], 0, 0)]: aponta.update(t for t in struct.unpack('<%dI' % (len(d) // 4), d[:len(d) & ~3]) if t & 3 == 0 and a.inimg(t) and not c <= t < z and a.w(t))
            seeds |= {t for t in aponta if a.comeca(t)}
        seeds = {t for t in seeds if a.inimg(t) and t & 3 == 0}; asked = set(entry) | {num(f) for f in i.get('functions', [])}
        reprova = set()
        while True:
            new = discover(a, funcs, cover - keep, keep, seeds, asked)
            for t in new: cover.update(range(t, t + funcs[t], 4))
            if not new and j.get('vaos', True): new = vaos(a, funcs, cover, keep)
            if not new:                                            # apontada por uma tabela e encostada no codigo conhecido: a primeira funcao depois dos dados
                for t in sorted(aponta - cover - reprova, reverse=True):
                    f2, c2 = {}, set(); discover(a, f2, cover, keep, {t}, {t}, False, c2); q = t + f2.get(t, 0)
                    if t not in f2: reprova.add(t)                 # nao se le como codigo: nao precisa tentar de novo
                    while q > t and q not in cover and a.inimg(q) and a.w(q) == 0: q += 4
                    if q > t and q in cover and any(a.w(x) == 0x03E00008 for x in range(t, t + f2[t], 4)): funcs.update(f2); cover.update(c2); new.append(t)
            if not new: break
            seeds = set()
        cover -= tira_dados(a, funcs, cover, keep, fora | asked, aponta)
        # funcao que ficou dentro do pedaco de outra: chamada por jal, ou abre pilha logo depois de um fim. Precisa de entrada propria para valer por ponteiro
        dentro = {t for x in cover if a.inimg(x) and a.w(x) >> 26 == 3 for t in [a.target(x, a.w(x))]} | {x for x in cover if a.w(x) >> 16 == 0x27BD and a.w(x) & 0x8000 and (x == a.b + 4 or a.inimg(x - 8) and a.w(x - 8) == 0x03E00008)} | {x for x in aponta & cover if a.inimg(x - 8) and a.w(x - 8) == 0x03E00008}
        dentro |= {t for t in a.citadas(cover) & cover if a.abre_pilha(t)}      # engolida por uma funcao que nunca volta, e citada so por endereco (rotina de tela, por exemplo)
        de_fora = {t for t in fora & cover if a.comeca(t)}; dentro |= de_fora      # chamada so por outra imagem
        abre = de_fora | {x for x in aponta & cover if a.w(x) >> 16 == 0x27BD and a.w(x) & 0x8000}; dentro |= abre
        chamadas = {a.target(x, a.w(x)) for x in cover if a.inimg(x) and a.w(x) >> 26 == 3} | asked | aponta | de_fora
        for t in [t for t in funcs if t not in keep and t not in chamadas and a.w(t) >> 16 != 0x27BD]:      # dado que por acaso se le como codigo, colado no comeco de verdade: nao pode ganhar entrada
            x = next((y for y in range(t + 4, t + 20, 4) if y in abre), None)
            if x and not any(a.is_branch(a.w(y)) for y in range(t, x, 4)): funcs[x] = max(funcs.get(x, 0), t + funcs[t] - x); del funcs[t]
        for t in (asked | dentro) & cover - set(funcs) - keep:                       # entrada no meio de outra funcao
            z = max((f + n for f, n in funcs.items() if f <= t < f + n), default=0)
            if z: funcs[t] = z - t
        if a.gp is None: a.gp = find_gp(a, cover) or gp_geral
        if i.get('resident') and gp_geral is None: gp_geral = a.gp
        # uma funcao que nao se traduz sai da lista (com o motivo) e as outras seguem
        reason = {}
        while True:
            b = Aot(name, data, base, a.gp, a.setsp, resident, **gte); b.light = a.light; b.troca = a.troca; at = None; meus = []
            if j.get('rsp'): b.lacos = {}; b.pede_lacos = lambda q: pede_lacos(q, j['rsp'], S if pt is not None else {}, funcs, keep, len(todos), meus)
            try:
                with contextlib.redirect_stderr(io.StringIO()): b.translate(funcs, keep, {t: native[t] for t in keep})
                if b.badjr: at, msg = b.badjr[0], 'salto por registrador em %08x (chamada da BIOS?)' % b.badjr[0]
            except SystemExit as e:
                msg = str(e).split(': ', 1)[-1]; m = re.search(r'em ([0-9a-f]{8})', msg)
                if not m: raise
                at = int(m.group(1), 16)
            if at is None: break
            hit = [f for f, z in funcs.items() if f <= at < f + z and f not in keep]
            if not hit: sys.exit('%s: %s' % (name, msg))
            for f in hit: reason[f] = msg; del funcs[f]
        a = b; todos += meus
        need = {t for x in a.code for t in [a.target(x, a.w(x))] if a.w(x) >> 26 == 3} | asked
        miss = sorted(t for t in need if a.inimg(t) and t not in a.code and t not in keep)
        if pt is not None:
            for t in miss:
                if nome_de.get(t) in F and t not in native: novas[name, t] = 'pt_' + nome_de[t]
            for t, n in nome_de.items():                               # citada so numa tabela de ponteiros: ninguem a chama pelo nome, mas o modulo existe
                if n in F and a.inimg(t) and t not in a.code and t not in native: novas[name, t] = 'pt_' + n
        for t in miss: print('%s: %08x fica de fora (%s): escreva em C e ponha em "native"' % (name, t, reason.get(t) or why(a, t)))
        bad += len(miss)
        if pt is not None:
            usadas |= {v[3:] for t, v in native.items() if t in keep and v[:3] == 'pt_'}; fichas.append((name, bool(i.get('resident')), a.table, [a.w(x) for x, l in a.table], {x: a.w(x) for x in a.code}))
            for f, t in sorted(mexe_no_aparelho(a, funcs, keep, asked).items()): print('%s: %08x %s fala direto com o aparelho (%08x): escreva em C e ponha em "native"' % (name, f, nome_de.get(f, ''), t))
        rit = (pt or {}).get('ritmo', {}); a.pula = [t for d in rit.get('desenho', []) for t in [num(d) if str(d)[:2] == '0x' or not isinstance(d, str) else S.get(d)] if t is not None and t in funcs and t not in keep]
        achou.update(a.pula)
        (out / (name + '.S')).write_text(emit(a, 'aot_' + name)); ops |= a.gteops
        print('%s: %d funcoes, %d instrucoes, %d em C; bytes/meias-palavras: %d sem custo, %d com troca' %
              (name, len(funcs) - len(keep), len(a.code), len(keep), a.stat['alinhado'], a.stat['trocado']) + (', %d lacos de espera' % a.stat['esperas'] if a.stat['esperas'] else '') + (', GTE: %d operacoes, %d com aviso de estouro' % (a.stat['gte'], a.stat['gte com aviso']) if a.gte else ''))
    (out / 'imagens.txt').write_text(''.join(n + '\n' for n in imgs))
    if pt is not None: (out / 'modulos.txt').write_text(''.join(f[0] + '\n' for f in fichas if not f[1] and f[2]))
    if pt is not None:
        (out / 'ponte_nat.c').write_text(ponte.gera(usadas, fichas, {'contador': {x for n, (i, d, b, *_) in imgs.items() if i.get('resident') for x in ponte.contador(d, b, nomes[n])}, **{k: num(v) if k in ('entrada', 'pilha') else v for k, v in pt.items()}}))
        if pt.get('ritmo'): print('ritmo: %d de %d funcoes de desenho achadas' % (len(achou), len(pt['ritmo'].get('desenho', []))))
        print('ponte: %d funcoes das bibliotecas ligadas aos modulos do kit' % len(usadas))
    if gte['gte']:
        T = list(gte_files(ops)); u, c, e = laco.arquivos(todos); (out / 'laco_t.c').write_text(c); (out / 'lacos.txt').write_text(''.join(n + '\n' for n in u))
        for n, t in u.items(): (out / (n + '.S')).write_text(t)
        if todos: T[1] += e
        for n, t in zip(('gte_ops.c', 'gte_ops.S'), T): (out / n).write_text(t)
        print('GTE: %d contas diferentes' % len(ops))
    return 1 if bad else 0
sys.exit(main())
