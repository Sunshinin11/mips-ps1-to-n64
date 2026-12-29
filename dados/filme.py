#!/usr/bin/env python3
"""Videos do PS1 (STR) -> H.264 e som do N64, tocados por filme64.c.
uso: filme.py IMAGEM(.cue/.bin) ARQUIVO_NO_DISCO SAIDA/NOME [--largura 256] [--qualidade 60] [--fps N] [--sem-som] [--sdk PASTA]
     filme.py IMAGEM lista
Precisa do ffmpeg. Gera SAIDA/NOME.h264 e SAIDA/NOME.wav64. Largura maior = imagem melhor e mais trabalho: 256 e o que o N64 aguenta com folga a 15 quadros/s."""
import sys, os, struct, shutil, tempfile, argparse, subprocess as sp
a = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
a.add_argument('imagem'); a.add_argument('arquivo'); a.add_argument('saida', nargs='?'); a.add_argument('--largura', type=int, default=256); a.add_argument('--qualidade', type=int, default=60); a.add_argument('--fps', type=float); a.add_argument('--refs', type=int, default=2); a.add_argument('--sem-som', action='store_true'); a.add_argument('--sdk', default=os.environ.get('N64_INST')); a = a.parse_args()
aqui = os.path.dirname(os.path.abspath(__file__)); T = tempfile.mkdtemp(); exe = '.exe' if os.name == 'nt' else ''
def quadros(p):
    """(quadros, setores do primeiro ao ultimo, largura, altura, tem som), pelos cabecalhos dos setores"""
    n = set(); pri = ult = None; L = A = 0; som = False
    with open(p, 'rb') as f:
        i = 0
        while len(s := f.read(2352)) == 2352:
            if s[18] & 4: som = True
            elif s[24:28] == b'\x60\x01\x01\x80':
                q = struct.unpack_from('<I', s, 32)[0]
                if q not in n: n.add(q)
                L, A = struct.unpack_from('<HH', s, 40); pri = i if pri is None else pri; ult = i
            i += 1
    return len(n), (ult - pri + 1) if n else 0, L, A, som
try:
    xa = T + '/xa' + exe; sp.run([os.environ.get('HOSTCC', 'cc'), '-O2', '-o', xa, aqui + '/xa.c'], check=True)
    if a.arquivo == 'lista':
        L = sp.run([xa, 'lista', a.imagem], capture_output=True, text=True).stdout.split('\n'); nome = ''
        for l in L:
            if l and l[0] != ' ': nome = l
            elif 'video:' in l: print(nome)
        sys.exit()
    if not a.saida or not a.sdk: sys.exit('faltou SAIDA/NOME' if not a.saida else 'diga onde o SDK esta instalado: N64_INST ou --sdk')
    if sp.run([xa, 'cru', a.imagem, a.arquivo.upper(), T + '/v.str']).returncode: sys.exit(1)
    n, s, L, A, som = quadros(T + '/v.str')
    if not n: sys.exit(a.arquivo + ': nao achei quadros de video no formato comum do PS1 (STR)')
    # o disco gira a 150 setores por segundo: a taxa sai de quantos setores cada quadro ocupa
    fps = a.fps or min((10, 12, 15, 20, 24, 25, 30), key=lambda f: abs(f - 150 * n / s)); som = som and not a.sem_som
    e = ['ffmpeg', '-y', '-nostdin', '-v', 'error', '-f', 'psxstr', '-i', T + '/v.str']; os.makedirs(os.path.dirname(a.saida) or '.', exist_ok=True); nome = os.path.basename(a.saida)
    # passo intermediario sem perda, com o tempo certo; quem comprime para o N64 e o conversor do SDK
    sp.run(e + ['-map', '0:v:0', '-vf', 'setpts=N/(%g*TB),scale=%d:%d:flags=lanczos,setsar=1' % (fps, a.largura, (A + 8) // 16 * 16), '-r', '%g' % fps, '-c:v', 'ffv1', '-pix_fmt', 'yuv420p', '%s/%s.mkv' % (T, nome)], check=True)
    if som:
        sp.run(e + ['-map', '0:a:0', '%s/%s.wav' % (T, nome)], check=True)
        sp.run([a.sdk + '/bin/audioconv64' + exe, '--wav-compress', 'opus,space=2', '-o', os.path.dirname(a.saida) or '.', '%s/%s.wav' % (T, nome)], check=True, stdout=sp.DEVNULL)
    # o conversor do SDK deixa 8 quadros de referencia, e cada um ocupa memoria no N64: um atalho para o ffmpeg pede 2
    real = shutil.which('ffmpeg'); os.makedirs(T + '/at'); at = T + '/at/ffmpeg' + ('.bat' if os.name == 'nt' else '')
    open(T + '/at/at.py', 'w').write('import sys,subprocess as s\nv=[x+":ref=%d" if x.startswith("no-deblock") else x for x in sys.argv[1:]]\nsys.exit(s.call([%r]+v))' % (a.refs, real))
    open(at, 'w').write('@"%s" "%s" %%*\n' % (sys.executable, T + '/at/at.py') if os.name == 'nt' else '#!/bin/sh\nexec "%s" "%s" "$@"\n' % (sys.executable, T + '/at/at.py')); os.chmod(at, 0o755)
    amb = dict(os.environ, PATH=T + '/at' + os.pathsep + os.environ.get('PATH', ''))
    r = sp.run([a.sdk + '/bin/videoconv64' + exe, '-c', 'h264', '-w', str(a.largura), '-r', '%g' % fps, '-q', str(a.qualidade), '--no-audio', '--no-progress', '-o', os.path.dirname(a.saida) or '.', '%s/%s.mkv' % (T, nome)], capture_output=True, text=True, env=amb)
    if r.returncode or not os.path.exists(a.saida + '.h264'): sys.exit('videoconv64 falhou:\n' + r.stdout + r.stderr)
    print('%s: %dx%d, %d quadros a %g por segundo (%.1f s), %.1f MB%s' % (a.arquivo, L, A, n, fps, n / fps, sum(os.path.getsize(a.saida + x) for x in ('.h264', '.wav64') if os.path.exists(a.saida + x)) / 1048576, '' if som else ', sem som'))
finally: shutil.rmtree(T)
