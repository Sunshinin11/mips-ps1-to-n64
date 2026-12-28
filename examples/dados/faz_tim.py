#!/usr/bin/env python3
"""Duas texturas de exemplo no formato do PS1, feitas do zero: uma de 4 bits com duas paletas e uma de 16 bits."""
import struct, sys, os, math
os.makedirs(sys.argv[1], exist_ok=True)
def bloco(x, y, w, h, d): return struct.pack('<IHHHH', 12 + len(d), x, y, w, h) + d
c = lambda r, g, b: r | g << 5 | b << 10 | 0x8000
p1 = [0] + [c(31, i * 2, 0) for i in range(1, 16)]; p2 = [0] + [c(0, i * 2, 31) for i in range(1, 16)]
def bola(x, y): d = math.hypot(x - 31.5, y - 31.5); return 0 if d > 31 else max(1, 15 - int(math.hypot(x - 22, y - 22) / 3.4))
px = bytes(bola(x, y) | bola(x + 1, y) << 4 for y in range(64) for x in range(0, 64, 2))
open(sys.argv[1] + '/bola.tim', 'wb').write(struct.pack('<II', 16, 8) + bloco(0, 480, 16, 2, struct.pack('<32H', *p1, *p2)) + bloco(320, 0, 16, 64, px))
open(sys.argv[1] + '/cores.tim', 'wb').write(struct.pack('<II', 16, 2) + bloco(0, 0, 32, 32, struct.pack('<1024H', *[c(x, y, 31 - x) for y in range(32) for x in range(32)])))
