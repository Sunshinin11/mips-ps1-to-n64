#!/usr/bin/env python3
"""O disco do teste, feito do zero: 2352 bytes por setor como num CD de verdade, com o executavel, modulos, sons, musica, fala em XA e uma imagem comprimida.
python3 faz_disco.py PASTA_DE_MONTAGEM SAIDA.bin"""
import math, random, struct, sys
from pathlib import Path
P = Path(sys.argv[1]); random.seed(3)
def soma(b):
    h = 0x811C9DC5
    for x in b: h = (h ^ x) * 0x01000193 & 0xFFFFFFFF
    return h
exe = (P / 'jogo.bin').read_bytes(); exe += bytes(-len(exe) % 2048); ent = int((P / 'entrada.txt').read_text(), 16)
cab = (b'PS-X EXE' + bytes(8) + struct.pack('<10I', ent, 0, 0x80010000, len(exe), 0, 0, 0, 0, 0x801FFFF0, 0)).ljust(2048, b'\0')
fb = (P / 'filho.bin').read_bytes(); fb += bytes(-len(fb) % 2048); filho = (b'PS-X EXE' + bytes(8) + struct.pack('<10I', 0x80140000, 0, 0x80140000, len(fb), 0, 0, 0, 0, 0x801FE000, 0)).ljust(2048, b'\0') + fb
# imagem: dois blocos de 16x16, um de cinza claro e outro escuro, so com o primeiro coeficiente (BS versao 2)
bits = ''.join(format(dc & 1023, '010b') + '10' for Y in ((192 - 128) * 4, (64 - 128) * 4) for dc in (0, 0, Y, Y, Y, Y)); bits += '0' * (-len(bits) % 16)
bs = struct.pack('<4H', 12, 0x3800, 1, 2) + b''.join(struct.pack('<H', int(bits[i:i + 16], 2)) for i in range(0, len(bits), 16)) + bytes(64)
vab = (P / 'banco.vab').read_bytes(); H = 0x820 + 512 + 512; vb = vab[H:]
# fala: tom de 440 Hz, mono 18900 Hz, canal 0 do arquivo 1; um setor a cada 32
def xa(k):
    o = b''; t = k * 4032
    for g in range(18):
        cab_, dado = [0x03] * 16, bytearray(112)
        for u in range(8):
            for j in range(28): n = round(6 * math.sin(2 * math.pi * 440 * (t + u * 28 + j) / 18900)) & 15; dado[j * 4 + u // 2] |= n << (u & 1) * 4
        t += 224; o += bytes(cab_) + bytes(dado)
    return o + bytes(20)
fala = [(b'\1\0\x64\4', xa(s // 32)) if s % 32 == 0 else (b'\0\0\x20\0', bytes(2324)) for s in range(32 * 12)]
acaso = bytes(random.randrange(256) for _ in range(70001))
A = {'SYSTEM.CNF': b'BOOT = cdrom:\\TESTE.EXE;1\r\n', 'TESTE.EXE': cab + exe, 'FILHO.EXE': filho, 'MOD1.BIN': (P / 'mod1.bin').read_bytes(), 'MOD2.BIN': (P / 'mod2.bin').read_bytes(), 'QUADRO.BS': bs, 'VOZ.XA': fala, 'DADOS/ACASO.BIN': acaso, 'SOM/SOLTAS.VB': vb, 'SOM/BANCO.VH': vab[:H], 'SOM/BANCO.VB': vb,
     'SOM/MUSICA.SEQ': (P / 'musica.seq').read_bytes(), 'SOMAS.BIN': struct.pack('<8I', soma(acaso), soma(acaso[:8192]), soma(vb), 0, 0, 0, 0, 0x12345678)}
def dois(v, f): return struct.pack('<' + f, v) + struct.pack('>' + f, v)
def reg(nome, lba, tam, pasta): n = 33 + len(nome); n += n & 1; return (bytes([n, 0]) + dois(lba, 'I') + dois(tam, 'I') + bytes(7) + bytes([2 if pasta else 0, 0, 0]) + dois(1, 'H') + bytes([len(nome)]) + nome).ljust(n, b'\0')
ns = lambda d: len(d) if isinstance(d, list) else (len(d) + 2047) // 2048
pastas = sorted({n.split('/')[0] for n in A if '/' in n}); lba = 21 + len(pastas); L = {}
for n, d in A.items(): L[n] = lba; lba += ns(d)
arq = lambda pre: b''.join(reg(n[len(pre):].encode() + b';1', L[n], ns(d) * 2048 if isinstance(d, list) else len(d), 0) for n, d in A.items() if n.startswith(pre) and '/' not in n[len(pre):])
S = {20: reg(b'\0', 20, 2048, 1) + reg(b'\1', 20, 2048, 1) + b''.join(reg(p.encode(), 21 + i, 2048, 1) for i, p in enumerate(pastas)) + arq('')}
for i, p in enumerate(pastas): S[21 + i] = reg(b'\0', 21 + i, 2048, 1) + reg(b'\1', 20, 2048, 1) + arq(p + '/')
pvd = bytearray(2048); pvd[0:7] = b'\1CD001\1'; pvd[80:88] = dois(lba, 'I'); pvd[128:132] = dois(2048, 'H'); pvd[156:190] = reg(b'\0', 20, 2048, 1); S[16] = bytes(pvd); S[17] = b'\xffCD001\1'
for n, d in A.items():
    for k in range(ns(d)): S[L[n] + k] = d[k] if isinstance(d, list) else d[k * 2048:(k + 1) * 2048]
bcd = lambda v: v // 10 << 4 | v % 10
with open(sys.argv[2], 'wb') as f:
    for k in range(lba):
        d = S.get(k, b''); sub, d = d if isinstance(d, tuple) else (b'\0\0\x08\0', d.ljust(2048, b'\0')); t = k + 150
        f.write(b'\0' + b'\xff' * 10 + b'\0' + bytes([bcd(t // 4500), bcd(t // 75 % 60), bcd(t % 75), 2]) + sub * 2 + d.ljust(2352 - 24, b'\0'))
