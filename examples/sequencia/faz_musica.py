#!/usr/bin/env python3
"""uma musica inventada, nos formatos do PS1: SEQ e um SEP de duas partes. python3 faz_musica.py PASTA"""
import struct, sys
def var(n):
    o = [n & 127]; n >>= 7
    while n: o.insert(0, n & 127 | 128); n >>= 7
    return bytes(o)
def faixa(ev):
    """ev: (tempo em batidas/480, bytes). Volta: cabecalho sem id, dados"""
    o = b''; t = 0
    for q, e in sorted(ev, key=lambda x: x[0]): o += var(q - t) + e; t = q
    return struct.pack('>H', 480) + (500000).to_bytes(3, 'big') + bytes((4, 2)), o
B = 480; nota = lambda c, t, n, d, v=100: [(t, bytes((0x90 | c, n, v))), (t + d, bytes((0x90 | c, n, 0)))]
ev = [(0, bytes((0xC0, 0))), (0, bytes((0xC1, 0))), (0, bytes((0xB0, 7, 110))), (0, bytes((0xB1, 7, 80))), (0, bytes((0xB1, 10, 20))), (1, bytes((0xB0, 99, 20))), (2, bytes((0xB0, 98, 2)))]
for i, n in enumerate((60, 64, 67, 72)): ev += nota(0, 10 + i * B, n, B - 40)
for i, n in enumerate((48, 43)): ev += nota(1, 10 + i * 2 * B, n, 2 * B - 40)
ev += [(10 + 4 * B, bytes((0xB0, 99, 30)))]                                                 # fim do trecho que toca duas vezes
ev += nota(0, 20 + 4 * B, 67, 4 * B) + [(20 + 4 * B + i * 60, bytes((0xE0, 0, 64 + i * 2))) for i in range(1, 32)] + [(30 + 8 * B, b'\xff\x2f\0')]
h, d = faixa(ev); open(sys.argv[1] + '/musica.seq', 'wb').write(b'pQES\0\0\0\1' + h + d)
o = b'pQES\0\0'
for k, N in enumerate(((72, 76, 79), (79, 76, 72))):
    h, d = faixa([(0, bytes((0xC0, 0)))] + sum((nota(0, i * 240, n, 200) for i, n in enumerate(N)), []) + [(3 * 240, b'\xff\x2f\0')]); o += struct.pack('>H', k) + h + struct.pack('>I', len(d)) + d
open(sys.argv[1] + '/vinhetas.sep', 'wb').write(o)
