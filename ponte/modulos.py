#!/usr/bin/env python3
"""Modulos do jogo (overlays) traduzidos -> arquivos soltos na ROM, carregados so enquanto o jogo usa cada um (ponte/ponte64.c).
uso: modulos.py PASTA_AOT PASTA_SAIDA MKASSET [PASTA_OBJETOS]        (kit.mk chama sozinho; os nomes vem de PASTA_AOT/modulos.txt)

No PS1 os modulos se revezam no mesmo pedaco de memoria. Ligados todos no programa, cada um ficaria na memoria do N64 o tempo inteiro.
Arquivo: 'MOD1', bytes do codigo, posicao da tabela de funcoes, numero de ajustes | codigo | ajustes.
Ajuste: posicao no codigo (multiplo de 4) | tipo. 0: palavra e 1: jal/j, para dentro do modulo; 2: para fora, seguido de uma palavra
(tipo do ajuste << 24 | numero em ps1aot_importa, escrito em PASTA_OBJETOS/importa.c)."""
import os, struct, subprocess as sp, sys
R32, R26, HI, LO, GP = 2, 4, 5, 6, 7
def elf(p):
    d = open(p, 'rb').read(); assert d[:6] == b'\x7fELF\1\2', p + ': nao e um objeto do N64'
    so, = struct.unpack_from('>I', d, 32); ne, nx = struct.unpack_from('>HH', d, 48); S = [struct.unpack_from('>10I', d, so + i * 40) for i in range(ne)]
    st = lambda t, o: d[S[t][4] + o:d.index(b'\0', S[t][4] + o)].decode(); return d, S, st, nx
def modulo(p, nome, imp):
    d, S, st, nx = elf(p); pos = {}; cod = bytearray(); A = []
    for i, s in enumerate(S):
        if s[1] == 1 and s[2] & 2 and s[5]:                                       # PROGBITS que ocupa memoria: codigo primeiro, tabelas depois
            A.append((0 if s[2] & 4 else 1, i))
    for _, i in sorted(A):
        s = S[i]; al = max(s[8], 4); cod += b'\0' * (-len(cod) % al); pos[i] = len(cod); cod += d[s[4]:s[4] + s[5]]
    cod += b'\0' * (-len(cod) % 4); t = next(i for i, s in enumerate(S) if s[1] == 2); Y = [struct.unpack_from('>IIIBBH', d, S[t][4] + k * 16) for k in range(S[t][5] // 16)]; nm = lambda y: st(S[t][6], y[0])
    tab = next((pos[y[5]] + y[1] for y in Y if y[5] in pos and nm(y) == 'ps1aot_' + nome), None); assert tab is not None, nome + ': sem tabela de funcoes'; R = []
    for s in S:
        if s[1] not in (4, 9) or s[7] not in pos: continue
        assert s[1] == 9, nome + ': ajuste no formato RELA'
        for k in range(s[5] // 8):
            o, inf = struct.unpack_from('>II', d, s[4] + k * 8); y = Y[inf >> 8]; q = inf & 255; o += pos[s[7]]; w, = struct.unpack_from('>I', cod, o)
            if y[5] in pos:
                v = pos[y[5]] + y[1]
                if q == R32: struct.pack_into('>I', cod, o, w + v & 0xFFFFFFFF); R.append((o, None))
                elif q == R26: struct.pack_into('>I', cod, o, w & 0xFC000000 | ((w & 0x3FFFFFF) + (v >> 2)) & 0x3FFFFFF); R.append((o | 1, None))
                else: sys.exit('%s: ajuste de tipo %d para dentro do modulo' % (nome, q))
            else:
                n = nm(y); assert y[5] == 0, '%s: simbolo estranho %s' % (nome, n)
                if q not in (R32, R26, HI, LO, GP): sys.exit('%s: ajuste de tipo %d para %s' % (nome, q, n))
                if q in (HI, LO) and w & 0xFFFF: sys.exit('%s: ajuste com soma para %s' % (nome, n))
                R.append((o | 2, q << 24 | imp.setdefault(n, len(imp))))
    r = b''.join(struct.pack('>I', o) + (struct.pack('>I', x) if x is not None else b'') for o, x in sorted(R, key=lambda x: x[0]))
    return struct.pack('>4s3I', b'MOD1', len(cod), tab, len(R)) + bytes(cod) + r
def main():
    aot, saida, mk = sys.argv[1:4]; obj = (sys.argv + [aot])[4]; nomes = open(aot + '/modulos.txt').read().split(); imp = {}; T = obj + '/mod'; os.makedirs(T, exist_ok=True); os.makedirs(saida, exist_ok=True)
    for f in os.listdir(saida): os.remove(os.path.join(saida, f))
    for f in os.listdir(T): os.remove(os.path.join(T, f))
    n = 0
    for x in nomes:
        b = modulo('%s/%s.o' % (obj, x), x, imp); n += len(b); open('%s/%s.mod' % (T, x), 'wb').write(b)
    if nomes: sp.run([mk, '-c', '0', '-o', saida] + ['%s/%s.mod' % (T, x) for x in nomes], check=True, stdout=sp.DEVNULL)
    with open(obj + '/importa.c', 'w') as f:
        f.write('/* gerado por modulos.py: o que os modulos do jogo chamam no programa */\n' + ''.join('extern char %s[] __asm__("%s");\n' % ('i%d' % k, s) for s, k in imp.items()))
        f.write('void *const ps1aot_importa[] = { %s };\n' % ', '.join(['i%d' % k for k in range(len(imp))] + ['0']))
    open(saida + '/lista.txt', 'w').write('\n'.join(nomes) + '\n')
    print('modulos: %d, %.0f KB fora da memoria fixa, %.0f KB na ROM' % (len(nomes), n / 1024, sum(os.path.getsize(os.path.join(saida, f)) for f in os.listdir(saida)) / 1024))
main()
