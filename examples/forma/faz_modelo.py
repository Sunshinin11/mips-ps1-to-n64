#!/usr/bin/env python3
"""inventa tres modelos que mudam de forma: pano, cabeca com duas expressoes e braco de ossos. python3 faz_modelo.py PASTA
cena.m64 = para o RSP; cena.bin = os mesmos dados do jeito que um jogo de PS1 os guarda, para comparar"""
import math, os, struct, sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '../../malha'))
from malha import Malha, Vram
P = sys.argv[1]; cor = lambda r, g, b: r | g << 5 | b << 10
L = 128; d = bytes(f(x) | f(x + 1) << 4 for y in range(L) for f in [lambda x: 2 if (x // 4 + y // 4) % 8 == 0 else 6 + ((x // 16 ^ y // 16) & 1) * 6 + (x * 7 ^ y * 5) % 3] for x in range(0, L, 2))
tim = struct.pack('<IIIHHHH', 16, 8, 12 + 32, 640, 480, 16, 1) + struct.pack('<16H', *[cor(7 + i, 4 + i, 14 - i // 2) for i in range(16)]) + struct.pack('<IHHHH', 12 + len(d), 640, 0, L // 4, L) + d
open(P + '/estampa.tim', 'wb').write(tim); TP = 640 >> 6; CL = 480 << 6 | 640 >> 4
v = Vram(); v.tim(tim); m = Malha(v); saida = b''
def norm(n): l = math.sqrt(sum(c * c for c in n)); return tuple(c / l for c in n)
def objeto(V, N, F, osso=None, dupla=False):
    """V pontos, N normais (uma por ponto), F (indices, uv)"""
    global saida; o = m.objeto(forma=osso is None, ossos=6 if osso else 0); V = [tuple(map(round, p)) for p in V]; N = [tuple(round(c * 4096) for c in n) for n in N]
    def canto(i): k = osso[i] - 100; x, y, z = V[i]; return osso[i] if k < 0 else ([(k, .5, V[i]), (k + 1, .5, (x, y - 120, z))], [(k, .5, N[i]), (k + 1, .5, N[i])])
    for q, uv in F: o.face([V[i] for i in q], None, [N[i] for i in q], uv, TP, CL, dupla=dupla, **({'osso': [canto(i) for i in q]} if osso else {'ponto': q, 'pnormal': q}))
    saida += struct.pack('>HH', len(V), len(F)) + b''.join(struct.pack('>hhhh', *p, osso[i] if osso else 0) for i, p in enumerate(V)) + b''.join(struct.pack('>hhhh', *n, 0) for n in N) + b''.join(struct.pack('>4H8B', *q, *[c for t in uv for c in t]) for q, uv in F)
def grade(n, k, volta=False, uv=lambda i, j: (0, 0)):            # n colunas, k linhas
    c = n if volta else n + 1; F = []
    for j in range(k):
        for i in range(n): u, w, t = uv(i, j); F.append(([j * c + i, j * c + (i + 1) % c, (j + 1) * c + i, (j + 1) * c + (i + 1) % c], [(u, w), (u + t, w), (u, w + t), (u + t, w + t)]))
    return F
# pano: 12 x 8, 64 x 64 da estampa em cada quadrado. Nao cabe na memoria de textura: o conversor corta, e os pontos novos acompanham o movimento
objeto([(-480 + 80 * i, -320 + 80 * j, 0) for j in range(9) for i in range(13)], [(0, 0, -1)] * 117, grade(12, 8, uv=lambda i, j: (i % 2 * 64, j % 2 * 64, 63)), dupla=True)
# cabeca: bola de 16 x 12 e as diferencas de duas expressoes
R = 200; B = [(math.sin(math.pi * (j + .5) / 13) * math.cos(2 * math.pi * i / 16), -math.cos(math.pi * (j + .5) / 13), math.sin(math.pi * (j + .5) / 13) * math.sin(2 * math.pi * i / 16)) for j in range(13) for i in range(16)]
objeto([tuple(R * c for c in p) for p in B], B, grade(16, 12, True, lambda i, j: (i % 4 * 32, j % 4 * 32, 31)))
nariz = [(0, 0, -150 * max(0, -z) ** 12) for x, y, z in B]; ovo = [(-60 * x, 110 * y, -60 * z) for x, y, z in B]
saida += b''.join(struct.pack('>hhhh', *map(round, p), 0) for D in (nariz, ovo) for p in D)
# braco: 6 ossos de 120 de comprimento, dois aneis de 10 pontos por osso; a faixa entre os aneis liga ossos vizinhos. No meio dela, um anel de costura: cada
# ponto e a media dos dois ossos (osso 100 + k: entre k e k + 1)
V, N, O = [], [], []
for a in range(17):
    k, w = divmod(a, 3)
    for i in range(10): t = 2 * math.pi * i / 10; r = 70 - a * 2.6; V.append((math.cos(t) * r, (25, 95, 120)[w], math.sin(t) * r)); N.append((math.cos(t), 0, math.sin(t))); O.append(100 + k if w == 2 else k)
objeto(V, N, grade(10, 16, True, lambda i, j: (i % 5 * 24, j % 5 * 24, 23)), O)
n = m.grava(P + '/cena.m64'); print('cena.m64: %s, %d KB' % (m.resumo(), n + 1023 >> 10)); open(P + '/cena.bin', 'wb').write(saida)
