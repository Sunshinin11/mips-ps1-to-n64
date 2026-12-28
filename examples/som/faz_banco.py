#!/usr/bin/env python3
"""Banco de som de exemplo, feito aqui do zero (nenhum dado de jogo): um VAB do PS1 com um tom que repete e um estalo de ruido."""
import struct, math, random, sys
def adpcm(w, volta):
    """codificador simples: filtro 0, 28 amostras por bloco"""
    out = b''
    for i in range(0, len(w), 28):
        b = w[i:i + 28]; b += [0] * (28 - len(b)); m = max(map(abs, b)); s = 12
        while s and m > 7 * (4096 >> s): s -= 1
        n = [max(-8, min(7, round(x / (4096 >> s)))) & 15 for x in b]; fim = i + 28 >= len(w)
        out += bytes([s, (4 if volta and not i else 0) | (3 if fim and volta else 1 if fim else 0)]) + bytes(n[k] | n[k + 1] << 4 for k in range(0, 28, 2))
    return out
random.seed(1); tom = [int(20000 * math.sin(2 * math.pi * k / 112) + 5000 * math.sin(6 * math.pi * k / 112)) for k in range(112)]
ruido = [int(random.uniform(-1, 1) * 20000 * math.exp(-k / 1500)) for k in range(5600)]
S = [adpcm(tom, True), adpcm(ruido, False)]
def tone(vag, centro, a1, a2): return struct.pack('<14B2x2HhH8x', 0, 0, 127, 64, centro, 0, 0, 127, 0, 0, 0, 0, 2, 2, a1, a2, 0, vag)
H = bytearray(b'pBAV' + struct.pack('<IIIHHHHBBBBI', 7, 0, 0, 0, 1, 2, 2, 127, 64, 0, 0, 0)); H = H[:32].ljust(32, b'\0')
prog = bytearray(16 * 128); prog[0:5] = bytes([2, 127, 0, 0, 64]); H += prog
H += tone(1, 60, 0x80FF, 0x5FC9) + tone(2, 60, 0x80FF, 0x5FC5) + bytes(32 * 14)
H += struct.pack('<256H', 0, *[len(x) // 8 for x in S], *[0] * 253)
open(sys.argv[1], 'wb').write(bytes(H) + b''.join(S))
