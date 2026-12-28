#!/usr/bin/env python3
"""Traduz as imagens descritas num JSON: python3 translate.py jogo.json SAIDA/ [--check]

Cada imagem vira SAIDA/NOME.S (uma secao por funcao + tabela ps1aot_NOME). O formato do JSON esta no README."""
import contextlib, io, json, re, struct, sys
from pathlib import Path
from ps1aot import Aot, calls, discover, emit, gte_files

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
        if op in (0x22, 0x26, 0x2A, 0x2E): return 'lwl/lwr/swl/swr em %08x' % x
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

def main():
    if len(sys.argv) < 3: sys.exit(__doc__)
    cfg = Path(sys.argv[1]); out = Path(sys.argv[2]); out.mkdir(parents=True, exist_ok=True)
    j = json.loads(cfg.read_text()); native = {num(k): v for k, v in j.get('native', {}).items()}; full = set(j.get('full_state', []))
    imgs = {i['name']: (i,) + load(cfg, i) for i in j['images']}
    resident = max([b + len(d) for i, d, b, g, e in imgs.values() if i.get('resident')], default=0)
    bad = 0; gte = {'gte': bool(j.get('gte')), 'gte_flag': bool(j.get('gte_flag'))}; ops = set()
    for name, (i, data, base, gp, entry) in imgs.items():
        if 'limit' in i: data = data[:num(i['limit']) - base]
        a = Aot(name, data, base, gp, num(j.get('setsp')), resident, **gte); a.light = lambda sym: sym not in full
        funcs = {}; cover = set(); keep = {t for t in native if a.inimg(t)}
        for t in keep: funcs[t] = 4; cover.update(range(t, t + 4, 4))
        seeds = set(entry) | {num(f) for f in i.get('functions', [])}
        for o, d, *_ in imgs.values():
            if o is not i: seeds |= calls(d)                       # chamadas vindas das outras imagens
        seeds = {t for t in seeds if a.inimg(t) and t & 3 == 0}; asked = set(entry) | {num(f) for f in i.get('functions', [])}
        while True:
            new = discover(a, funcs, cover - keep, keep, seeds, asked)
            for t in new: cover.update(range(t, t + funcs[t], 4))
            if not new: break
            seeds = set()
        for t in asked & cover - set(funcs):                       # entrada no meio de outra funcao
            z = max((f + n for f, n in funcs.items() if f <= t < f + n), default=0)
            if z: funcs[t] = z - t
        if a.gp is None: a.gp = find_gp(a, cover)
        # uma funcao que nao se traduz sai da lista (com o motivo) e as outras seguem
        reason = {}
        while True:
            b = Aot(name, data, base, a.gp, a.setsp, resident, **gte); b.light = a.light; at = None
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
        a = b
        need = {t for x in a.code for t in [a.target(x, a.w(x))] if a.w(x) >> 26 == 3} | asked
        miss = sorted(t for t in need if a.inimg(t) and t not in a.code and t not in keep)
        for t in miss: print('%s: %08x fica de fora (%s): escreva em C e ponha em "native"' % (name, t, reason.get(t) or why(a, t)))
        bad += len(miss)
        (out / (name + '.S')).write_text(emit(a, 'aot_' + name)); ops |= a.gteops
        print('%s: %d funcoes, %d instrucoes, %d em C; bytes/meias-palavras: %d sem custo, %d com troca' %
              (name, len(funcs) - len(keep), len(a.code), len(keep), a.stat['alinhado'], a.stat['trocado']) + (', GTE: %d operacoes, %d com aviso de estouro' % (a.stat['gte'], a.stat['gte com aviso']) if a.gte else ''))
    if gte['gte']:
        for n, t in zip(('gte_ops.c', 'gte_ops.S'), gte_files(ops)): (out / n).write_text(t)
        print('GTE: %d contas diferentes' % len(ops))
    return 1 if bad else 0
sys.exit(main())
