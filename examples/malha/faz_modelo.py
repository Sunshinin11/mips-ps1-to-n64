#!/usr/bin/env python3
"""inventa um modelo TMD e duas TIM, nos formatos do PS1. python3 faz_modelo.py PASTA"""
import math, struct, sys
P = sys.argv[1]
def tim(nome, bpp, x, y, cx, cy, pal, L, A, f):
    n = 2 if bpp == 4 else 1; d = b''.join(bytes(f(i, j) | f(i + 1, j) << 4 for i in range(0, L, 2)) if bpp == 4 else bytes(f(i, j) for i in range(L)) for j in range(A))
    c = struct.pack('<%dH' % len(pal), *pal); open('%s/%s.tim' % (P, nome), 'wb').write(struct.pack('<IIIHHHH', 16, 8 | bpp // 8, 12 + len(c), cx, cy, len(pal), 1) + c + struct.pack('<IHHHH', 12 + len(d), x, y, len(d) // A // 2, A) + d)
cor = lambda r, g, b: r | g << 5 | b << 10
tim('pedra', 4, 640, 0, 640, 480, [cor(6 + i, 5 + i, 3 + i) for i in range(16)], 128, 128, lambda x, y: 2 if (x + (y // 16 & 1) * 16) % 32 < 2 or y % 16 < 2 else 8 + (x * 7 ^ y * 5) % 7)
tim('piso', 8, 704, 0, 640, 481, [cor(i >> 3, 31 - (i >> 3) if i & 32 else 12, 8 + (i >> 5)) for i in range(256)], 256, 256, lambda x, y: ((x // 32 ^ y // 32) & 1) * 128 + 64 + ((x ^ y) & 15) * 2)
tp = lambda m, x: m << 7 | x >> 6; CL4 = 480 << 6 | 640 >> 4; CL8 = 481 << 6 | 640 >> 4; h = struct.Struct('<H').pack
def objeto(V, N, prims): return V, N, prims
def anel(n=24, k=12, R=300, r=110):                              # GT4 com luz, textura de 4 bits
    V, N, p = [], [], []
    for i in range(n):
        for j in range(k): a, b = 2 * math.pi * i / n, 2 * math.pi * j / k; d = (math.cos(a) * math.cos(b), math.sin(b), math.sin(a) * math.cos(b)); V.append((math.cos(a) * R + d[0] * r, d[1] * r, math.sin(a) * R + d[2] * r)); N.append(d)
    for i in range(n):
        for j in range(k):
            q = [i * k + j, (i + 1) % n * k + j, i * k + (j + 1) % k, (i + 1) % n * k + (j + 1) % k]; u, w = i % 4 * 32, j % 4 * 32; uv = [(u, w), (u + 31, w), (u, w + 31), (u + 31, w + 31)]
            c = b''.join(bytes(t) + h(e) for t, e in zip(uv, (CL4, tp(0, 640), 0, 0))) + b''.join(h(x) + h(x) for x in q); p.append((0x3C, 0, c))
    return V, N, p
def cubo(a=130):                                                 # F4 com luz, uma cor por face
    V = [((i & 1 or -1) * a if i & 1 else -a, a if i & 2 else -a, a if i & 4 else -a) for i in range(8)]; N = [(0, 0, -1), (0, 0, 1), (-1, 0, 0), (1, 0, 0), (0, -1, 0), (0, 1, 0)]
    F = [(0, 1, 2, 3), (5, 4, 7, 6), (4, 0, 6, 2), (1, 5, 3, 7), (4, 5, 0, 1), (2, 3, 6, 7)]; C = [(200, 60, 50), (60, 170, 90), (60, 120, 220), (230, 180, 40), (170, 80, 200), (210, 210, 210)]
    return V, N, [(0x28, 0, bytes(C[i]) + b'\x28' + h(i) + b''.join(map(h, f)) + h(0)) for i, f in enumerate(F)]
def piso(a=900, n=3):                                            # FT4 sem luz, textura de 8 bits com 256x256 por quadrado: o conversor tem de cortar
    V = [(-a + 2 * a * i / n, 0, a - 2 * a * j / n) for j in range(n + 1) for i in range(n + 1)]; p = []
    for j in range(n):
        for i in range(n): q = [j * (n + 1) + i, j * (n + 1) + i + 1, (j + 1) * (n + 1) + i, (j + 1) * (n + 1) + i + 1]; p.append((0x2D, 1, b''.join(bytes(t) + h(e) for t, e in zip([(0, 0), (255, 0), (0, 255), (255, 255)], (CL8, tp(1, 704), 0, 0))) + bytes((128, 128, 128, 0x2C)) + b''.join(map(h, q))))
    return V, [], p
def vidro(a=200): return [(-a, -a, 0), (a, -a, 0), (-a, a, 0), (a, a, 0)], [], [(0x3B, 3, b''.join(bytes(c) + b'\x38' for c in ((90, 160, 255), (160, 255, 200), (255, 160, 90), (255, 255, 255))) + b''.join(map(h, range(4))))]
O = [anel(), cubo(), piso(), vidro()]; tab = b''; dado = b''; ini = 28 * len(O)
for V, N, p in O:
    ov = ini + len(dado); dado += b''.join(struct.pack('<hhhh', *[round(c) for c in v], 0) for v in V); on = ini + len(dado); dado += b''.join(struct.pack('<hhhh', *[round(c * 4096) for c in v], 0) for v in N); op = ini + len(dado); dado += b''.join(bytes((0, len(c) // 4, f, m)) + c for m, f, c in p)
    tab += struct.pack('<IIIIIIi', ov, len(V), on, len(N), op, len(p), 0)
open(P + '/cena.tmd', 'wb').write(struct.pack('<III', 0x41, 0, len(O)) + tab + dado)
