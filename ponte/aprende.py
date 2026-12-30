#!/usr/bin/env python3
"""Ensina ao kit uma revisao de biblioteca da Sony que nenhum SDK publico tem, a partir de um jogo com decompilacao.
python3 ponte/aprende.py EXECUTAVEL SIMBOLOS LIBGPU 0x80012434 0x80013FFF      o objeto inteiro, do comeco ao fim (o mapa da decompilacao diz)

Nenhum codigo entra no arquivo: ficam o tamanho, quais palavras o ligador muda, um hash do resto e os nomes com as posicoes, em marcas_mais.json."""
import json, re, struct, sys
from pathlib import Path
import marcas, ponte
def mascara(W):
    """quais palavras o ligador muda: saltos (2) e a metade baixa de lui e do que usa o registrador dele (1)"""
    M = []; alto = set()
    for w in W:
        op, rs, rt, rd = w >> 26, w >> 21 & 31, w >> 16 & 31, w >> 11 & 31; m = 0
        if op in (2, 3): m = 2
        elif op == 15 and 0x8001 <= w & 0xFFFF < 0x8021: m = 1; alto.add(rt)
        elif op == 0: alto.add(rd) if w & 63 == 0x21 and {rs, rt} & alto else alto.discard(rd)
        elif (op in (9, 13) or op >= 0x20) and rs in alto:
            m = 1
            if op in (9, 13) and rt != rs or 0x20 <= op < 0x28: alto.discard(rt)
        elif op in range(8, 16) or 0x20 <= op < 0x28: alto.discard(rt)
        M.append(m)
    return M
def main():
    if len(sys.argv) != 6: sys.exit(__doc__)
    d = open(sys.argv[1], 'rb').read(); base = struct.unpack_from('<I', d, 24)[0]; d = d[2048:]; lib = sys.argv[3]; a, b = (int(x, 0) for x in sys.argv[4:]); n = b - a >> 2
    W = list(struct.unpack_from('<%dI' % n, d, a - base)); M = mascara(W); S = ponte.simbolos(sys.argv[2])
    N = sorted((v - a >> 2, k) for k, v in S.items() if a <= v < b and not re.match(r'(D|func|jtbl|jpt)_[0-9A-F]{6,8}$', k))
    if not N or N[0][0]: sys.exit('a primeira funcao do pedaco precisa ter nome')
    p = Path(__file__).with_name('marcas_mais.json'); L = json.loads(p.read_text()) if p.exists() else []; h = marcas.resumo(W, M)
    corre = re.sub(r'(.)\1*', lambda m: '%d%s' % (len(m[0]), m[1]), ''.join('.abc'[m] for m in M))
    L = [x for x in L if x['h'] != h] + [{'lib': lib, 'c': marcas.geral(W[:marcas.CHAVE]), 'n': n, 'm': corre, 'h': h, 'ordem': 0, 'nomes': N}]
    p.write_text('[\n' + ',\n'.join(json.dumps(x, separators=(',', ':')) for x in L) + '\n]\n'); print('%s: %d palavras, %d nomes' % (lib, n, len(N)))
if __name__ == '__main__': main()
