#!/usr/bin/env python3
"""Cria a pasta de um port novo, ja ligada ao kit e pronta para compilar.
uso: novo.py PASTA [--nome "NOME DO JOGO"] [--modulos gte,desenho,som,seq,sistema]     (modulos: gte desenho malha som seq sistema dados)"""
import os, re, sys
A = os.path.dirname(os.path.abspath(__file__)); KIT = os.path.dirname(A)
def main():
    a = sys.argv[1:]; op = {'--nome': None, '--modulos': 'gte,desenho,som,seq,sistema'}
    for k in list(op):
        if k in a: i = a.index(k); op[k] = a[i + 1]; del a[i:i + 2]
    if len(a) != 1: sys.exit(__doc__)
    P = a[0]; m = op['--modulos'].replace(',', ' ').split(); ruim = set(m) - set('gte desenho malha som seq sistema dados'.split())
    if ruim: sys.exit('modulo desconhecido: ' + ' '.join(ruim))
    if 'desenho' not in m or 'gte' not in m or 'sistema' not in m: sys.exit('o ponto de partida usa gte, desenho e sistema; tire-os do Makefile depois')
    if os.path.exists(P) and os.listdir(P): sys.exit('%s ja existe e nao esta vazia: nada foi feito' % P)
    nome = (op['--nome'] or os.path.basename(os.path.abspath(P)))[:20]; arq = re.sub(r'[^a-z0-9]+', '_', nome.lower()).strip('_') or 'jogo'
    os.makedirs(P + '/src', exist_ok=True); kit = os.path.relpath(KIT, os.path.abspath(P)).replace(os.sep, '/')
    for o, d in (('Makefile', 'Makefile'), ('main.c', 'src/main.c'), ('jogo.c', 'src/jogo.c'), ('LEIAME.md', 'README.md'), ('gitignore', '.gitignore')):
        t = open('%s/modelo/%s' % (A, o), encoding='utf-8').read()
        for x, y in (('@KIT@', kit), ('@MODULOS@', ' '.join(m)), ('@NOME@', nome), ('@ARQ@', arq)): t = t.replace(x, y)
        open('%s/%s' % (P, d), 'w', encoding='utf-8', newline='\n').write(t)
    print('%s criado. Para montar: cd %s && make N64_INST=/caminho/da/libdragon%s' % (P, P, ' T3D=/caminho/do/tiny3d' if 'malha' in m else ''))
if __name__ == '__main__': main()
