#!/usr/bin/env python3
"""Acha a ordem das funcoes que menos briga pelo cache de codigo do N64, para qualquer jogo.
uso: ordem.py PROGRAMA.map TRACO [TRACO...] SAIDA.ld [--segundos 300]

1. compile o port; 2. grave um ou mais tracos de uma cena pesada (traco.js); 3. rode isto; 4. ponha  KIT_ORDEM = SAIDA.ld  no Makefile e compile de novo.
Um traco de outro projeto entra como TRACO,PROGRAMA.map: a ordem sai boa para os dois.
A saida so tem nomes de funcoes. O nome vale mesmo se o codigo mudar: a funcao que sumiu e ignorada e a nova vai para o fim."""
import argparse, bisect, os, re, struct, subprocess as sp, tempfile
from concurrent.futures import ThreadPoolExecutor
a = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter); a.add_argument('map'); a.add_argument('tracos', nargs='+'); a.add_argument('saida'); a.add_argument('--kit', action='store_true', help='so as funcoes do conversor, sem as do jogo: a ordem serve para outros projetos (e como padrao.ld foi feito)'); a.add_argument('--segundos', type=float, default=300); a.add_argument('--trechos', type=int, default=700000); a = a.parse_args()
def secoes(mapa):
    L = open(mapa, encoding='latin-1').read().split('\n'); i = next(k for k, l in enumerate(L) if re.match(r'\.text\s', l + ' ') and k > 5 and not l.startswith(' ')); S = []; k = i + 1
    while k < len(L) and (not L[k] or L[k][0] == ' '):
        l = L[k]; m = re.match(r'^ (\.text\S*)\s*$', l)
        if m: l += L[k + 1]; k += 1
        m = re.match(r'^ (\.text\S*)\s+0x([0-9a-f]+)\s+0x([0-9a-f]+)\s+(\S.*)$', l)
        if m and int(m[3], 16) and not (a.kit and m[1].startswith('.text.aot_')): S.append((int(m[2], 16) & 0xFFFFFFFF, int(m[3], 16), m[1]))
        k += 1
    S.sort(); return S
S = secoes(a.map); I = [s[0] for s in S]; N = {}
for s in S: N[s[2]] = N.get(s[2], 0) + 1
def le(p):
    if ',' not in p: return le1(p, S, I, None)
    p, m = p.split(',', 1); s2 = secoes(m); onde = {s[2]: k for k, s in enumerate(S) if N[s[2]] == 1}      # cena de outro projeto: as funcoes se acham pelo nome
    return le1(p, s2, [s[0] for s in s2], [onde.get(s[2], -1) if onde.get(s[2], -1) >= 0 and S[onde[s[2]]][1] == s[1] else -1 for s in s2])
def le1(p, S, I, troca):
    d = open(p, 'rb').read(); assert d[:8] == b'P64XTRC1', p + ': nao e um traco'; R = []
    for x, y, t in struct.iter_unpack('<III', d[2080:len(d) - (len(d) - 2080) % 12]):
        if t >> 28: continue
        while x < y:
            j = bisect.bisect_right(I, x) - 1; s = S[j] if j >= 0 else None
            if s is None or x >= s[0] + s[1] or N.get(s[2], 0) > 1 or not s[2].startswith('.text.'): z = min(y, I[j + 1] if j + 1 < len(I) else 1 << 32); R.append((-1, x, z))
            else:
                z = min(y, s[0] + s[1]); t = j if troca is None else troca[j]; R.append((j if troca is None else t, x - s[0], z - s[0]) if t >= 0 else (-1, x, z))
            x = z
    return R
R = [r for t in a.tracos for r in le(t)]; passo = max(1, len(R) // a.trechos)
if passo > 1:                                                        # traco longo: pedacos inteiros, espalhados, para a busca render mais voltas
    b = 40000; R = [r for x in range(0, len(R), b * passo) for r in R[x:x + b]]
usa = {}
for s, x, y in R:
    if s >= 0: usa[s] = usa.get(s, 0) + 1
V = sorted(usa, key=lambda s: -usa[s] / S[s][1]); pos = {s: k for k, s in enumerate(V)}
with tempfile.TemporaryDirectory() as T:
    exe = T + '/simula'; sp.run([os.environ.get('HOSTCC', 'cc'), '-O3', '-march=native', '-w', '-o', exe, os.path.join(os.path.dirname(os.path.abspath(__file__)), 'simula.c'), '-lm'], check=True)
    sec = struct.pack('<I', len(V)) + b''.join(struct.pack('<3I', S[s][1], max(4, min(32, S[s][0] & -S[s][0])) if S[s][0] & 31 else 32, usa[s]) for s in V); tra = struct.pack('<i', len(R)) + b''.join(struct.pack('<iII', pos.get(s, -1), x, y) for s, x, y in R)
    n = os.cpu_count() or 1
    def um(k):
        b = '%s/%d' % (T, k); open(b + '.sec', 'wb').write(sec); open(b + '.tra', 'wb').write(tra); sp.run([exe, b, str(a.segundos), str(k + 1)], check=True); return open(b + '.fim').read().split('\n')
    # a ordem de agora, para comparar
    F = list(ThreadPoolExecutor(n).map(um, range(n))); F.sort(key=lambda f: int(f[0].split()[1]))
    mel = [int(x) for x in F[0][1].split()]; ini, fim, it = F[0][0].split()
tag = [0] * 512; agora = 0
for s, x, y in R:
    b = S[s][0] if s >= 0 else 0
    for l in range(b + x >> 5, (b + y - 1 >> 5) + 1):
        if tag[l & 511] != l: tag[l & 511] = l; agora += 1
with open(a.saida, 'w') as f: f.write('.text : {\n  /* ordem/ordem.py: %d funcoes */\n' % len(V) + ''.join('  *(%s)\n' % S[V[k]][2] for k in mel) + '}\n')
print('recargas do cache de codigo no traco: %d agora, %s com a ordem nova (%.0f%% a menos); %s voltas, %d funcoes, %d trechos' % (agora, fim, 100 - 100 * int(fim) / max(1, agora), it, len(V), len(R)))
