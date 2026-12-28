#!/usr/bin/env python3
"""Musicas e falas do disco de PS1 -> arquivos do N64 e a tabela xa.tab, lida por xa64.c.
uso: xa.py IMAGEM(.cue/.bin) SAIDA [PADRAO] [--taxa HZ] [--qualidade 1-100] [--formato ulc|vadpcm|opus] [--lista ARQ] [--sdk PASTA]
  --lista grava em ARQ o que e cada gravacao: numero, setores, arquivo, canal, amostras, taxa, canais e nome no disco
  ulc     padrao: pequeno e barato para o N64
  vadpcm  quase igual ao original e barato, mas 3 a 5 vezes maior: bom para falas curtas
  opus    um pouco melhor que ulc no mesmo tamanho, mas custa cerca de dez vezes mais processador"""
import sys, os, struct, shutil, tempfile, argparse, subprocess as sp
from concurrent.futures import ThreadPoolExecutor
a = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
a.add_argument('imagem'); a.add_argument('saida'); a.add_argument('padrao', nargs='?', default='*'); a.add_argument('--taxa', type=int, default=22050); a.add_argument('--qualidade', type=int, default=50)
a.add_argument('--formato', choices=['ulc', 'vadpcm', 'opus'], default='ulc'); a.add_argument('--lista'); a.add_argument('--sdk', default=os.environ.get('N64_INST')); a = a.parse_args()
if not a.sdk: sys.exit('diga onde o SDK esta instalado: N64_INST ou --sdk')
conv = os.path.join(a.sdk, 'bin', 'audioconv64' + ('.exe' if os.name == 'nt' else '')); aqui = os.path.dirname(os.path.abspath(__file__))
os.makedirs(a.saida, exist_ok=True); T = tempfile.mkdtemp()
try:
    xa = T + '/xa'; sp.run([os.environ.get('HOSTCC', 'cc'), '-O2', '-o', xa, aqui + '/xa.c'], check=True)
    if sp.run([xa, 'som', a.imagem, T, a.padrao]).returncode: sys.exit(1)
    L = [l.split(maxsplit=8) for l in open(T + '/lista.txt')]
    if len(L) > 1000: sys.exit('mais de 1000 gravacoes: converta em partes, com PADRAO')
    fmt = {'ulc': 'ulc,quality=%d' % a.qualidade, 'vadpcm': 'vadpcm,search=true', 'opus': 'opus'}[a.formato]
    def um(l):
        w = '%s/%s.wav' % (T, l[0]); hz = int(l[6]); r = sp.run([conv, *(['--wav-resample', str(a.taxa)] if hz > a.taxa else []), '--wav-compress', fmt, *(['--wav-seek', '5'] if a.formato != 'vadpcm' else []), '-o', a.saida, w], capture_output=True, text=True); os.remove(w)
        if r.returncode: raise SystemExit('falhou %s: %s' % (l[0], r.stderr))
        return os.path.getsize('%s/%s.wav64' % (a.saida, l[0]))
    with ThreadPoolExecutor(os.cpu_count()) as e: t = sum(e.map(um, L))
    # inicio, fim, duracao em ms, arquivo, canal, numero
    open(a.saida + '/xa.tab', 'wb').write(struct.pack('>4sI', b'XAT1', len(L)) + b''.join(struct.pack('>IIIBBH', int(l[1]), int(l[2]), int(l[5]) * 1000 // int(l[6]), int(l[3]), int(l[4]), int(l[0])) for l in sorted(L, key=lambda l: int(l[1]))))
    if a.lista: shutil.copy(T + '/lista.txt', a.lista)
    print('%d gravacoes, %.0f minutos, %.1f MB' % (len(L), sum(int(l[5]) / int(l[6]) for l in L) / 60, t / 1048576))
finally: shutil.rmtree(T)
