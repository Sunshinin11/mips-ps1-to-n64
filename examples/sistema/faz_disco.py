#!/usr/bin/env python3
"""Disco de exemplo feito do zero (nenhum dado de jogo): uma imagem ISO9660 pequena, e a lista das somas para a ROM conferir."""
import struct, random, sys
random.seed(7)
A = {'SYSTEM.CNF': b'BOOT = cdrom:\\EXEMPLO.EXE;1\r\n', 'VAZIO.BIN': b'', 'ACASO.BIN': bytes(random.randrange(256) for _ in range(70001)), 'ZEROS.BIN': bytes(200000),
     'TEXTO.TXT': b''.join(b'linha %d de um texto que se repete\n' % (k % 97) for k in range(5000)), 'DADOS/FASE1.BIN': bytes((x * x >> 3) & 255 for x in range(98304)), 'DADOS/FASE2.BIN': bytes((x >> 4) & 255 for x in range(32768))}
def dois(v, f): return struct.pack('<' + f, v) + struct.pack('>' + f, v)
def reg(nome, lba, tam, pasta):
    n = 33 + len(nome); n += n & 1
    return (bytes([n, 0]) + dois(lba, 'I') + dois(tam, 'I') + bytes(7) + bytes([2 if pasta else 0, 0, 0]) + dois(1, 'H') + bytes([len(nome)]) + nome).ljust(n, b'\0')
lba, L = 22, {}
for n, d in A.items(): L[n] = lba; lba += (len(d) + 2047) // 2048
raiz = reg(b'\0', 20, 2048, 1) + reg(b'\1', 20, 2048, 1) + reg(b'DADOS', 21, 2048, 1) + b''.join(reg(n.encode() + b';1', L[n], len(d), 0) for n, d in A.items() if '/' not in n)
sub = reg(b'\0', 21, 2048, 1) + reg(b'\1', 20, 2048, 1) + b''.join(reg(n.split('/')[1].encode() + b';1', L[n], len(d), 0) for n, d in A.items() if '/' in n)
pvd = bytearray(2048); pvd[0:7] = b'\1CD001\1'; pvd[80:88] = dois(lba, 'I'); pvd[128:132] = dois(2048, 'H'); pvd[156:190] = reg(b'\0', 20, 2048, 1)
img = bytearray(lba * 2048); img[16 * 2048:17 * 2048] = pvd; img[17 * 2048:17 * 2048 + 7] = b'\xffCD001\1'; img[20 * 2048:20 * 2048 + len(raiz)] = raiz; img[21 * 2048:21 * 2048 + len(sub)] = sub
for n, d in A.items(): img[L[n] * 2048:L[n] * 2048 + len(d)] = d
open(sys.argv[1], 'wb').write(img)
def soma(b):
    h = 0x811C9DC5
    for x in b: h = (h ^ x) * 0x01000193 & 0xFFFFFFFF
    return h
open(sys.argv[2], 'w').write(''.join('{ "%s", %d, %d, 0x%08Xu },\n' % (n, L[n], len(d), soma(d)) for n, d in A.items()))
