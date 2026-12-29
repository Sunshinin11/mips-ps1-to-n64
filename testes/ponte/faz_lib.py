#!/usr/bin/env python3
"""As bibliotecas do PS1 so existem dentro dos jogos. Aqui cada funcao e so um lugar com nome, como o jogo a enxerga; as da BIOS sao a chamada de verdade,
sem nome nenhum na lista, para o tradutor ter de reconhecer sozinho. python3 faz_lib.py NM jogo.o... > lib.s"""
import sys, subprocess; from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent.parent.parent / 'ponte')); import ponte
le = lambda op: [l.split()[-1] for f in sys.argv[2:] for l in subprocess.run([sys.argv[1], op, f], capture_output=True, text=True).stdout.splitlines() if l.strip()]
falta = sorted(set(le('-u')) - set(le('--defined-only')))
B = {n.strip('*'): (t, k) for t, T in ((0xA0, ponte._A), (0xB0, ponte._B)) for k, n in T.items()}; print('.set noreorder\n.set noat\n.text')
F, _ = ponte.tabela(); S = {n: k for k, n in ponte.SYS.items()}
for n in falta:
    print('.globl %s\n%s:' % (n, n))
    if n in S: print('li $4,%d\nsyscall\njr $31\nnop' % S[n])
    elif n in B and not n.endswith('RCnt'): print('li $10,0x%X\njr $10\nli $9,0x%X\nnop' % B[n])
    elif n in F and F[n][0] == 'P': print('mtc0 $0,$12\njr $31\nnop')       # o tradutor nao aceita COP0: tem de ir para o modulo
    elif n in F: print('jr $31\nnop')
    else: sys.exit('a biblioteca do teste nao tem ' + n)
