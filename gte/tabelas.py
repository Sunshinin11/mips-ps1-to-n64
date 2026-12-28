#!/usr/bin/env python3
"""Gera gte64_inv.inc e psyq_gte.inc: seno, arco-tangente, raiz, inverso da raiz e inverso da divisao, por formula. python3 tabelas.py"""
import math
from pathlib import Path
aqui = Path(__file__).parent
def poe(v, n=24): return ',\n'.join(', '.join(map(str, v[i:i + n])) for i in range(0, len(v), n)) + '\n'
def arred(x): return int(math.copysign(math.floor(abs(x) + .5), x))
inv = [max(0, (0x40000 // (i + 256) + 1) // 2 - 0x101) for i in range(257)]
seno = [arred(math.sin(i * math.pi / 2048) * 4096) for i in range(5120)]               # 1024 a mais: o cosseno e o mesmo vetor um quarto adiante
raiz = [int(math.sqrt((i + 64) / 64) * 4096) for i in range(192)]
rinv = [int(4096 / math.sqrt((i + 64) / 64)) for i in range(192)]
atan = [int(math.atan((i + .5) / 1024) * 2048 / math.pi + .44) for i in range(1025)]
AJUSTE = {57: -1, 87: -1, 237: -1, 267: -1, 344: -1, 374: -1, 795: 1, 868: 1}                                                                             # onde a tabela do PS1 foge da formula por 1
for i, d in AJUSTE.items(): atan[i] += d
(aqui / 'gte64_inv.inc').write_text(poe(inv))
(aqui / 'psyq_gte.inc').write_text('static const int16_t t_sen[5120] = {\n%s};\nstatic const int16_t t_atan[1025] = {\n%s};\nstatic const int16_t t_raiz[192] = {\n%s};\nstatic const int16_t t_rinv[192] = {\n%s};\n' % tuple(poe(t) for t in (seno, atan, raiz, rinv)))
