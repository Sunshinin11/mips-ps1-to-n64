#!/usr/bin/env python3
"""Jogo de PS1 -> projeto de N64 em arquivos soltos, pronto para voce ajustar.
uso: converte.py JOGO.json PASTA

O JSON e o de sempre (TRADUTOR.md), com "ponte" e "disco": "jogo.cue". Em "images", "file": "cd:DIR/ARQ.BIN" pega o arquivo de dentro do disco,
e "corte": [inicio, tamanho] usa so um pedaco dele (modulos guardados dentro de outro arquivo).
"abre": "script.py" e para modulo que o jogo guarda comprimido: o script tem uma funcao abre(bytes) que devolve o codigo como fica na RAM.
Nada e comprimido e nenhuma ROM e montada: codigo traduzido, arquivos do disco, som em WAV e filmes no formato original saem como estao.
O que cabe na ROM, como comprimir cada coisa e o acerto fino de velocidade sao decisoes suas, no projeto. O LEIAME.md da PASTA diz onde fica cada ajuste."""
import json, os, re, shutil, struct, subprocess as sp, sys, tempfile
KIT = os.path.dirname(os.path.abspath(__file__)); MOD = 'gte desenho som sistema dados ponte laco psx runtime ordem'.split()
def corre(*c, **k):
    r = sp.run(c, capture_output=True, text=True, errors='replace', **k)
    if r.returncode: sys.exit('%s falhou:\n%s%s' % (os.path.basename(c[0]), r.stdout[-3000:], r.stderr[-3000:]))
    return r.stdout
def grava(p, t): open(p, 'w', encoding='utf-8', newline='\n').write(t)
def tamanho(d): return sum(os.path.getsize(os.path.join(r, f)) for r, _, fs in os.walk(d) for f in fs) / 1048576
def main():
    if len(sys.argv) != 3: sys.exit(__doc__)
    jp, S = map(os.path.abspath, sys.argv[1:]); P = S + '.fazendo'; j = json.load(open(jp, encoding='utf-8')); aqui = os.path.dirname(jp); q = lambda *x: os.path.join(P, *x)
    if 'ponte' not in j or 'disco' not in j: sys.exit('o JSON precisa de "ponte" e de "disco": "jogo.cue"')
    if os.path.isdir(S) and os.listdir(S): sys.exit(S + ' ja existe e nao esta vazia: nada foi feito, para nao apagar ajustes seus')
    img = os.path.join(aqui, j['disco']); T = tempfile.mkdtemp(); exe = '.exe' if os.name == 'nt' else ''; cc = os.environ.get('HOSTCC', 'cc')
    if not os.path.isfile(img): sys.exit('nao achei o disco ' + img)
    shutil.rmtree(P, ignore_errors=True)
    try:
        disco, xa = T + '/disco' + exe, T + '/xa' + exe
        corre(cc, '-O2', '-w', '-o', disco, KIT + '/sistema/disco.c'); corre(cc, '-O2', '-w', '-o', xa, KIT + '/dados/xa.c')
        for d in ('filesystem/d', 'filesystem/x', 'filesystem/v', 'audio', 'filmes', 'originais', 'codigo'): os.makedirs(q(d), exist_ok=True)
        print('disco: ' + corre(disco, img, q('filesystem/d')).strip().split('\n')[-1])
        # arquivo so de zeros (enchimento do disco) nao precisa ocupar a ROM: o que nao esta na pasta ja e lido como zeros
        Z = []
        for r, _, fs in os.walk(q('filesystem/d')):
            for f in fs:
                a = os.path.join(r, f); n = os.path.getsize(a)
                if n >= 65536:
                    with open(a, 'rb') as h:
                        if all(not any(b) for b in iter(lambda: h.read(1 << 20), b'')): Z.append(a)
        for a in Z: print('  %s: %.1f MB so de zeros, ficou de fora (o jogo le os mesmos zeros)' % (os.path.relpath(a, q('filesystem/d')), os.path.getsize(a) / 1048576)); os.remove(a)
        # ---- musicas e falas: WAV, com a tabela que diz ao jogo de que setor e cada uma
        r = sp.run([xa, 'som', img, q('audio'), '*'], capture_output=True, text=True); L = [l.split(maxsplit=8) for l in open(q('audio/lista.txt'), encoding='latin-1')] if not r.returncode else []
        if L: open(q('filesystem/x/xa.tab'), 'wb').write(struct.pack('>4sI', b'XAT1', len(L)) + b''.join(struct.pack('>IIIBBH', int(l[1]), int(l[2]), int(l[5]) * 1000 // int(l[6]), int(l[3]), int(l[4]), int(l[0])) for l in L))
        grava(q('audio/lista.txt'), 'arquivo  duracao  canais  taxa   canal  de onde veio\n' + ''.join('%s.wav  %6.1f s  %d  %s Hz  %3s  %s\n' % (l[0], int(l[5]) / int(l[6]), int(l[7]), l[6], l[4], l[8].strip()) for l in L))
        print('som: %d gravacoes em WAV, %.1f MB' % (len(L), tamanho(q('audio'))))
        # ---- filmes: os setores como estao no disco
        V = []; nome = ''
        for l in corre(xa, 'lista', img).split('\n'):
            if l and l[0] != ' ': nome = l
            elif 'video:' in l: n, s = nome.rsplit(' (setor ', 1); V.append((n, int(s.rstrip(')'))))
        for k, (n, s) in enumerate(V): corre(xa, 'cru', img, n, q('filmes', '%02d_%s.str' % (k, re.sub(r'\W+', '_', n.rsplit('/', 1)[-1].rsplit('.', 1)[0]))))
        open(q('filesystem/v/filmes.tab'), 'wb').write(struct.pack('>4sI', b'FIL1', len(V)) + b''.join(struct.pack('>II', *f) for f in sorted((s, k) for k, (n, s) in enumerate(V))))
        grava(q('filmes/lista.txt'), ''.join('%02d  %s\n' % (k, n) for k, (n, s) in enumerate(V))); print('filmes: %d no formato original, %.1f MB' % (len(V), tamanho(q('filmes'))))
        # ---- codigo: os executaveis que serao traduzidos ficam guardados, para "make traduz"
        for i in j['images']:
            o = q('filesystem/d', i['file'][3:]) if i['file'].startswith('cd:') else os.path.join(aqui, i['file']); d = '%s_%s' % (i['name'], os.path.basename(o)); b = open(o, 'rb').read(); c = i.pop('corte', None)
            if c:
                if c[0] + c[1] > len(b): sys.exit('%s: o corte passa do fim de %s. O disco e o mesmo do JSON?' % (i['name'], i['file']))
                b = b[c[0]:c[0] + c[1]]
            if 'abre' in i:                                       # modulo comprimido no disco: o script do projeto devolve os bytes como ficam na RAM
                f = os.path.join(aqui, i.pop('abre')); m = {}; exec(compile(open(f, encoding='utf-8').read(), f, 'exec'), m); b = m['abre'](b)
            open(q('originais', d), 'wb').write(b); i['file'] = 'originais/' + d
        s = j['ponte'].get('simbolos') if isinstance(j['ponte'], dict) else None
        if s:
            s = [s] if isinstance(s, str) else s
            for k, f in enumerate(s): shutil.copy(os.path.join(aqui, f), q('originais', 'simbolos%d.txt' % k))
            j['ponte']['simbolos'] = ['originais/simbolos%d.txt' % k for k in range(len(s))]
        # o executavel com que o jogo comeca: o SYSTEM.CNF do disco diz
        pt = j['ponte'] = j['ponte'] if isinstance(j['ponte'], dict) else {}
        if 'exe' not in pt:
            c = q('filesystem/d/SYSTEM.CNF'); m = re.search(r'BOOT\s*=\s*cdrom:?[\\/]*([^;\s]+)', open(c, encoding='latin-1').read() if os.path.exists(c) else '', re.I)
            if m: pt['exe'] = m.group(1).replace('\\', '/').upper()
            elif os.path.exists(q('filesystem/d/PSX.EXE')): pt['exe'] = 'PSX.EXE'
            else: sys.exit('nao achei no disco qual e o executavel do jogo: ponha "ponte": {"exe": "NOME"} no JSON')
        del j['disco']; grava(q('jogo.json'), json.dumps(j, indent=1, ensure_ascii=False) + '\n')
        for m in MOD: shutil.copytree(os.path.join(KIT, m), q('kit', m), ignore=shutil.ignore_patterns('__pycache__', '*.pyc', 'build'))
        for f in ('kit.mk', 'translate.py', 'ps1aot.py', 'LICENSE'):
            if os.path.exists(os.path.join(KIT, f)): shutil.copy(os.path.join(KIT, f), q('kit', f))
        r = sp.run([sys.executable, q('kit/translate.py'), q('jogo.json'), q('codigo')], capture_output=True, text=True, errors='replace'); grava(q('codigo/relatorio.txt'), r.stdout + r.stderr)
        falta = [l for l in r.stdout.split('\n') if 'fica de fora' in l]
        if r.returncode and not falta: sys.exit(r.stdout[-2000:] + r.stderr[-2000:])
        print('codigo: %d arquivos traduzidos%s' % (len([f for f in os.listdir(q('codigo')) if f.endswith('.S')]), ', %d funcoes para escrever a mao (codigo/relatorio.txt)' % len(falta) if falta else ''))
        nome = (j.get('nome') or os.path.splitext(os.path.basename(j['images'][0]['file']))[0])[:20]; arq = re.sub(r'[^a-z0-9]+', '_', nome.lower()).strip('_') or 'jogo'
        for f in ('Makefile', 'ajustes.mk', 'main.c', 'LEIAME.md', 'gitignore'):
            t = open('%s/novo/projeto/%s' % (KIT, f), encoding='utf-8').read()
            for x, y in (('@NOME@', nome.upper()), ('@ARQ@', arq), ('@MB@', '%.0f' % (tamanho(q('filesystem')) + tamanho(q('audio')) + tamanho(q('filmes'))))): t = t.replace(x, y)
            grava(q('.gitignore' if f == 'gitignore' else f), t)
        shutil.copytree(KIT + '/sistema/intro', q('kit/sistema/intro'), dirs_exist_ok=True) if os.path.isdir(KIT + '/sistema/intro') else None
        if os.path.isdir(S): os.rmdir(S)
        os.rename(P, S); P = S
        print('pronto: %s\nleia %s antes de montar: do jeito que saiu, sem compressao, o jogo pode nao caber numa ROM' % (P, q('LEIAME.md')))
    finally:
        shutil.rmtree(T, ignore_errors=True); shutil.rmtree(S + '.fazendo', ignore_errors=True)
if __name__ == '__main__': main()
