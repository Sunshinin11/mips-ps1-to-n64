#!/usr/bin/env python3
"""Varredura: escreve um programa de PS1 que chama as funcoes da tabela que o teste principal nao usa, com argumentos validos, e confere que cada uma so
escreveu onde os seus parametros dizem. python3 faz_varre.py > varre.c"""
import re, sys; from pathlib import Path
A = Path(__file__).resolve().parent; sys.path.insert(0, str(A.parent.parent / 'ponte')); import ponte
F, T = ponte.tabela(); usa = (A / 'jogo.c').read_text()
# param o programa, dependem de estado que o teste principal ja montou, ou recebem um ponteiro que so vale com dados de verdade
FORA = set('exit SystemError LoadExec _boot Exception ReturnFromException ChangeTh Exec Load LoadTest CdReadExec DsReadExec SsEnd SsQuit SpuQuit CdControl DsControl _card_format format MemCardFormat'.split())
print('/* gerado por faz_varre.py */\ntypedef unsigned char u8; typedef unsigned u32; void inicio(char *), ok(const char *, int); int printf(const char *, ...), VSync(int); void *memset(void *, int, u32);\n#define B(k) (0x80150000 + (k) * 0x2000)')
L = []
for n, (c, host, s) in sorted(F.items()):
    if host[0] == '!' or n in FORA or re.search(r'\b%s\(' % re.escape(n), usa) or c == 'B' or n in ponte.MAO and c == 'B': continue
    a, tam = [], []; k = 0; vals = []
    for t in s[1:]:
        if t == 'i': v = 1 if len(vals) else 0; vals.append(v); a.append((0, v)); continue
        if t == 'z': vals.append(0); a.append((1, 0)); continue
        if t[0] == 'f': vals.append(0); a.append((2, 0)); continue
        vals.append(0); a.append((3, t))
    out = []
    for kind, t in a:
        if kind != 3: out.append((kind, t)); continue
        conta = lambda e: eval(re.sub(r'\ba(\d)\b', lambda m: str(vals[int(m[1])]), e.replace('pt_vh', '')), {})
        if t[0] in 'EO': z = conta(t[2:]) if 'pt_' not in t else 0
        else: q, m = (t[2:].split('*') + ['1'])[:2]; z = ponte.tam(ponte.abre(T.get(q, q))) * conta(m)
        out.append((3, 0 if t[0] in 'eE' else max(z, 0)))
    L.append((n, out))
print('\n'.join('extern int %s();' % n for n, _ in L))
print('static const struct { int (*f)(); const char *nome; u8 n, t[16]; unsigned short v[16]; } V[] = {')
for n, o in L: print('{ (int (*)())%s, "%s", %d, { %s }, { %s } },' % (n, n, len(o), ', '.join(str(k) for k, _ in o) or '0', ', '.join(str(v) for _, v in o) or '0'))
print('''};
static int nada(void) { return 0; }
void varre(void) {
    int i, k, j, maus = 0; inicio("Varredura das outras funcoes"); for (i = 0; i < sizeof V / sizeof *V; i++) {
        int a[16]; for (k = 0; k < 16; k++) a[k] = 0;
        for (k = 0; k < V[i].n; k++) { int t = V[i].t[k]; a[k] = t == 0 ? V[i].v[k] : t == 1 ? (int)"cdrom:\\\\NAOHA.BIN;1" : t == 2 ? (int)nada : B(k); if (t == 3) memset((void *)B(k), 0, 0x2000), memset((void *)(B(k) + V[i].v[k]), 0x5A, 0x2000 - V[i].v[k] & ~0), *(int *)B(k) = *(int *)B(k); }
        V[i].f(a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7], a[8], a[9], a[10], a[11], a[12], a[13], a[14], a[15]);
        for (k = 0; k < V[i].n; k++) if (V[i].t[k] == 3) for (j = V[i].v[k]; j < 0x2000; j++) if (((u8 *)B(k))[j] != 0x5A) { printf("  ERRO: %s escreveu no byte %d do parametro %d\\n", V[i].nome, j, k); maus++; break; }
    }
    VSync(0); printf("  %d funcoes chamadas\\n", i); ok("todas escrevem so onde devem", !maus);
}''')
