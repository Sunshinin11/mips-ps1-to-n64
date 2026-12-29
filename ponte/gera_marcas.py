#!/usr/bin/env python3
"""Refaz ponte/marcas.json.gz: impressoes digitais das bibliotecas da Sony, para o tradutor dar nome as funcoes de um jogo sem decompilacao.
python3 ponte/gera_marcas.py PASTA     PASTA = copia de https://github.com/lab313ru/psx_psyq_signatures (versoes 2.6 a 4.7)

Nenhum codigo da Sony entra no arquivo: de cada objeto ficam o tamanho, quais palavras o ligador muda, um hash do resto, os nomes com as posicoes e o lugar do objeto na biblioteca."""
import collections, gzip, json, struct, sys
from pathlib import Path
from marcas import geral, resumo, CHAVE
R = {}; vers = sorted(p.name for p in Path(sys.argv[1]).iterdir() if p.is_dir() and p.name[0].isdigit()); libs = []
def poe(W, M, nomes, lib, v, inteiro, ordem):
    if not nomes or all(m == 3 for m in M): return
    k = (len(W), bytes(M), resumo(W, M), json.dumps(nomes)); r = R.setdefault(k, [geral(W[:CHAVE]), {}, inteiro]); r[1].setdefault((lib, v), ordem); r[2] |= inteiro
for iv, v in enumerate(vers):
    for f in sorted((Path(sys.argv[1]) / v).glob('*.json')):
        lib = f.name.split('.')[0]
        if lib not in libs: libs.append(lib)
        for no, o in enumerate(json.load(open(f))):
            s = o.get('sig', '').split(); W, M = [], []
            for i in range(0, len(s) - 3, 4):
                b = s[i:i + 4]; q = [x == '??' for x in b]; w = int.from_bytes(bytes(0 if x == '??' else int(x, 16) for x in b), 'little')
                m = 0 if not any(q) else 1 if q == [True, True, False, False] else 2 if q[:3] == [True] * 3 else 3
                W.append(w & ~0x3FFFFFF if m == 2 else w); M.append(m)
            L = sorted((l['offset'] // 4, l['name']) for l in o.get('labels', []) if l['offset'] % 4 == 0 and l['offset'] // 4 < len(W)); L = [x for x in L if not x[1].startswith('loc_')]
            N = [[a, n] for a, n in L if not n.startswith('text_')]
            if not W or not N: continue
            li = libs.index(lib); poe(W, M, N, li, iv, True, no)
            C = sorted({a for a, _ in L} | {len(W)})                    # e cada funcao comprida sozinha, para quem ligou um objeto mexido
            for a, b in zip(C, C[1:]):
                n = [[0, x] for q, x in N if q == a]
                if n and b - a >= 12 and (a or b < len(W)): poe(W[a:b], M[a:b], n, li, iv, False, no)
def corre(M):                                                           # mascara em corridas: "12.1a2" = 12 palavras livres, 1 com 16 bits trocados, 2 com 26
    o = ''; i = 0
    while i < len(M):
        j = i
        while j < len(M) and M[j] == M[i]: j += 1
        o += '%d%s' % (j - i, '.abc'[M[i]]); i = j
    return o
O = [[ch, n, corre(M), h, json.loads(L), sorted(l * 32 + v for l, v in q), int(t), [q[k] for k in sorted(q)]] for (n, M, h, L), (ch, q, t) in R.items()]
O.sort(key=lambda r: (r[0], -r[1])); d = json.dumps({'versoes': vers, 'libs': libs, 'marcas': O}, separators=(',', ':')).encode()
Path(__file__).with_name('marcas.json.gz').write_bytes(gzip.compress(d, 9, mtime=0)); print(len(O), 'marcas,', len({n for r in O for _, n in r[4]}), 'nomes,', len(gzip.compress(d, 9)) // 1024, 'KB')
