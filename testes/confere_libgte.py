#!/usr/bin/env python3
"""confere_libgte.py EXE_DO_PS1 LIB.so SIMBOLOS.txt [vezes]: funcoes do kit contra as originais do jogo. SIMBOLOS: linhas "nome = 0xENDERECO" """
import ctypes, random, re, struct, sys
from r3000 import R3000
exe, lib, sim = sys.argv[1:4]; N = int(sys.argv[4]) if len(sys.argv) > 4 else 3000; S = {m[1]: int(m[2], 16) for m in re.finditer(r'^(\w+) *= *0x([0-9A-Fa-f]+)', open(sim).read(), re.M)}
P = R3000(exe, lib); L = ctypes.CDLL(lib); g = random.Random(7); ruins = 0; I, O = 0x801F0000, 0x801F0100
sh = lambda n, a=32767: [g.randint(-a, a) for _ in range(n)]; ang = lambda: [g.choice((g.randint(-4096, 4096), g.randint(-32768, 32767), 0, 1024, 2048)) for _ in range(3)] + [0]; mat = lambda: sh(9, 4096) + [0] + [0] * 6
def buf(f, v): return ctypes.create_string_buffer(struct.pack('<' + f, *v), struct.calcsize('<' + f))
def testa(nome, fe, gera, fs, chama=lambda f, e, o, x: f(e, o), pre=None, orig=None):
    global ruins
    if nome not in S: print('%-20s nao esta no jogo' % nome); return
    dif = pior = 0; ex = ''; k = struct.calcsize('<' + fs)
    for _ in range(N):
        v, x = gera(); b = struct.pack('<' + fe, *v); a = P.mem(I); a[0][a[1]:a[1] + len(b)] = b; z = P.mem(O); z[0][z[1]:z[1] + k] = bytes(k); e = ctypes.create_string_buffer(b, len(b)); o = ctypes.create_string_buffer(k)
        if pre: pre()
        P.call(S[nome], I, O) if orig is None else orig(S[nome], x); r = P.m[O & 0x1FFFFF:(O & 0x1FFFFF) + k]
        if pre: pre()
        chama(getattr(L, nome), e, o, x)
        if bytes(r) != o.raw[:k]:
            dif += 1; p, q = struct.unpack('<' + fs, r), struct.unpack('<' + fs, o.raw[:k]); pior = max(pior, max(abs(c - d) for c, d in zip(p, q))); ex = ex or '%s -> %s x %s' % (v[:9], p, q)
    ruins += dif > 0; print('%-20s %d casos, %d diferentes%s' % (nome, N, dif, ' (ate %d) %s' % (pior, ex[:230]) if dif else ''))
def valor(nome, gera):
    global ruins; d = 0; ex = ''
    for _ in range(N):
        x = gera(); p, q = P.call(S[nome], x), getattr(L, ('' if nome[0] == 'r' else 'ps1_') + nome)(ctypes.c_int(x)) 
        if p != q: d += 1; ex = ex or '%d -> %d x %d' % (x, p, q)
    ruins += d > 0; print('%-20s %d casos, %d diferentes %s' % (nome, N, d, ex))
for n in ('rsin', 'rcos', 'csin', 'ccos'): valor(n, lambda: g.randint(-9000, 9000))
valor('catan', lambda: g.choice((g.randint(-9000, 9000), g.randint(-2 ** 31, 2 ** 31 - 1), g.randint(-300000, 300000))))
for n in ('RotMatrix', 'RotMatrix_gte', 'RotMatrixZYX_gte'): testa(n, '4h', lambda: (ang(), None), '9h')
def quase():      # rotacao com um pouco de erro acumulado, como nos jogos
    e, m = ctypes.create_string_buffer(struct.pack('<4h', *ang())), ctypes.create_string_buffer(32); L.RotMatrix(e, m); return [max(-4096, min(4096, c + g.randint(-250, 250))) for c in struct.unpack('<9h', m.raw[:18])] + [0], None
for n in ('MatrixNormal', 'MatrixNormal_0', 'MatrixNormal_1', 'MatrixNormal_2'): testa(n, '10h', quase, '9h')
M = [0]
def carrega():
    b = struct.pack('<9h', *M[0]); 
    for i in range(5): L.t_ctc(i, struct.unpack_from('<I', b + b'\0\0', i * 4)[0])
def nova(): M[0] = sh(9, 4096); return sh(3, g.choice((4000, 200000, 2 ** 30))) + [0], None
testa('ApplyRotMatrixLV', '4i', nova, '3i', pre=carrega)
def lv(nome, e, k):
    testa(nome, e, lambda: (sh(8, k), (p := g.randint(0, 4096), 4096 - p)), e.replace('8', '3'), lambda f, a, o, x: f(a, ctypes.byref(a, struct.calcsize('<' + e) // 2), x[0], x[1], o), orig=lambda f, x: P.call(f, I, I + struct.calcsize('<' + e) // 2, x[0], x[1], O))
lv('LoadAverage12', '8i', 32767); sys.exit(ruins > 0)
