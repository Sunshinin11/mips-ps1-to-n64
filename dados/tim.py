#!/usr/bin/env python3
"""Texturas do PS1 (TIM) -> sprites do N64, sem perder cor: a paleta e os indices sao os mesmos do original.
uso: tim.py lista ARQUIVO|PASTA...                        acha as TIM, mesmo dentro de outros arquivos
     tim.py sprite SAIDA ARQUIVO|PASTA... [--png] [--sdk PASTA]
     tim.py cru SAIDA.png ARQUIVO --em POS --larg L --alt A --bpp 4|8|16 [--paleta POS]     textura sem cabecalho, dentro de um arquivo qualquer
Cada TIM vira NOME.sprite (4 bits = CI4, 8 bits = CI8, 16 e 24 bits = RGBA16/RGBA32). TIM sem paleta sai em
tons de cinza (o jogo usa a paleta de outra). Se ela tem mais de uma paleta, as outras vao para NOME.pal:
16 ou 256 cores RGBA16 seguidas, prontas para rdpq_tex_upload_tlut."""
import sys, os, struct, zlib, argparse, tempfile, shutil, subprocess as sp
from concurrent.futures import ThreadPoolExecutor

def cor(c): return (c & 31, c >> 5 & 31, c >> 10 & 31, c >> 15)
def rgba16(c): return 0 if not c else (c & 31) << 11 | (c >> 5 & 31) << 6 | (c >> 10 & 31) << 1 | 1             # 0000 e o transparente do PS1
def rgba8(c): r, g, b, _ = cor(c); return bytes((r << 3 | r >> 2, g << 3 | g >> 2, b << 3 | b >> 2, 255 if c else 0))

def acha(d):
    """(posicao, tamanho, dados) de cada TIM valida"""
    p, out = 0, []
    while (p := d.find(b'\x10\0\0\0', p)) >= 0:
        t = le(d, p)
        if t: out.append((p, t[0], t[1])); p += t[0]
        else: p += 1
    return out
def le(d, p):
    if p + 20 > len(d): return None
    f, = struct.unpack_from('<I', d, p + 4); m = f & 7; q = p + 8; pal = []
    if f & ~15 or m > 3: return None
    if f & 8:
        n, cx, cy, cw, ch = struct.unpack_from('<IHHHH', d, q)
        if not cw or not ch or n != 12 + cw * ch * 2 or cx + cw > 1024 or cy + ch > 512 or q + n > len(d): return None
        c = struct.unpack_from('<%dH' % (cw * ch), d, q + 12); k = 16 if m == 0 else 256 if m == 1 else cw
        pal = [c[i:i + k] for i in range(0, len(c) - len(c) % k or len(c), k)]; q += n
    elif m < 2: pal = []
    if q + 12 > len(d): return None
    n, x, y, w, h = struct.unpack_from('<IHHHH', d, q)
    if not w or not h or not 12 + w * h * 2 <= n <= 12 + w * h * 2 + 3 or x + w > 1024 or y + h > 512 or q + n > len(d): return None
    return q + n - p, dict(modo=m, larg=w * 4 if m == 0 else w * 2 if m == 1 else w if m == 2 else w * 2 // 3, alt=h, linha=w * 2, dados=d[q + 12:q + 12 + w * h * 2], pal=pal, x=x, y=y)

def png(arq, L, A, modo, linhas, pal=None):
    """modo: 3 = paleta, 6 = RGBA"""
    def b(t, d): return struct.pack('>I', len(d)) + t + d + struct.pack('>I', zlib.crc32(t + d))
    o = b'\x89PNG\r\n\x1a\n' + b(b'IHDR', struct.pack('>IIBBBBB', L, A, 8, modo, 0, 0, 0))
    if pal: o += b(b'PLTE', b''.join(rgba8(c)[:3] for c in pal)) + b(b'tRNS', bytes(255 if c else 0 for c in pal))
    open(arq, 'wb').write(o + b(b'IDAT', zlib.compress(b''.join(b'\0' + l for l in linhas), 6)) + b(b'IEND', b''))
def indices(t):
    for y in range(t['alt']):
        l = t['dados'][y * t['linha']:(y + 1) * t['linha']]
        yield bytes(v for b in l for v in (b & 15, b >> 4)) if t['modo'] == 0 else l         # no PS1 o ponto da esquerda e a metade de baixo do byte
def grava(arq, t):
    L, A, m = t['larg'], t['alt'], t['modo']
    if m < 2:
        n = 16 if m == 0 else 256; pal = list(t['pal'][0]) if t['pal'] else [i * 31 // (n - 1) * 0x421 | 0x8000 for i in range(n)]; pal += [0] * (n - len(pal)); png(arq, L, A, 3, indices(t), pal); return 'CI4' if m == 0 else 'CI8'
    if m == 2: png(arq, L, A, 6, (b''.join(rgba8(c) for c in struct.unpack_from('<%dH' % L, t['dados'], y * t['linha'])) for y in range(A))); return 'RGBA16'
    png(arq, L, A, 6, (b''.join(t['dados'][y * t['linha'] + x * 3:][:3] + b'\xff' for x in range(L)) for y in range(A))); return 'RGBA32'

def entradas(L):
    for e in L:
        if os.path.isdir(e):
            for r, _, fs in sorted(os.walk(e)):
                for f in sorted(fs): yield os.path.join(r, f), os.path.relpath(os.path.join(r, f), e)
        elif os.path.exists(e): yield e, os.path.basename(e)
        else: sys.exit('nao achei ' + e)
def main():
    a = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter); a.add_argument('acao', choices=['lista', 'sprite', 'cru']); a.add_argument('arq', nargs='+'); a.add_argument('--png', action='store_true'); a.add_argument('--sdk', default=os.environ.get('N64_INST'))
    for o in 'em', 'larg', 'alt', 'bpp', 'paleta': a.add_argument('--' + o, type=lambda x: int(x, 0))
    a = a.parse_args(); tot = 0
    if a.acao == 'cru':
        if None in (a.em, a.larg, a.alt, a.bpp) or len(a.arq) != 2: sys.exit('cru precisa de SAIDA.png ARQUIVO --em --larg --alt --bpp')
        d = open(a.arq[1], 'rb').read(); n = a.larg * a.bpp // 8; m = {4: 0, 8: 1, 16: 2}[a.bpp]; pal = [struct.unpack_from('<%dH' % (16 if m == 0 else 256), d, a.paleta)] if a.paleta is not None and m < 2 else []
        if a.em + n * a.alt > len(d): sys.exit('passa do fim do arquivo')
        print(grava(a.arq[0], dict(modo=m, larg=a.larg, alt=a.alt, linha=n, dados=d[a.em:a.em + n * a.alt], pal=pal))); return
    if a.acao == 'lista':
        for c, n in entradas(a.arq):
            for p, t, i in acha(open(c, 'rb').read()):
                tot += 1; print('%s em 0x%X: %dx%d, %d bits, %d paleta(s), na memoria de video em %d,%d%s' % (n, p, i['larg'], i['alt'], (4, 8, 16, 24)[i['modo']], len(i['pal']), i['x'], i['y'], ', com cores semitransparentes' if any(c & 0x8000 and c != 0x8000 for q in i['pal'] for c in q) else ''))
        print(tot, 'texturas'); return
    if not a.sdk: sys.exit('diga onde o SDK esta instalado: N64_INST ou --sdk')
    conv = os.path.join(a.sdk, 'bin', 'mksprite' + ('.exe' if os.name == 'nt' else '')); saida = a.arq.pop(0); T = tempfile.mkdtemp(); L = []
    if not a.arq: sys.exit('faltam os arquivos de entrada')
    try:
        for c, n in entradas(a.arq):
            I = acha(open(c, 'rb').read())
            for p, t, i in I:
                b = os.path.splitext(n)[0].replace(os.sep, '_') + ('' if len(I) == 1 else '_%06X' % p); b = b.lower()
                while any(b == x[0] for x in L): b += '_'
                L.append((b, grava('%s/%s.png' % (T, b), i), i))
        os.makedirs(saida, exist_ok=True)
        def um(x):
            b, f, i = x; r = sp.run([conv, '-f', f, '-o', saida, '%s/%s.png' % (T, b)], capture_output=True, text=True)
            if r.returncode: raise SystemExit('falhou %s: %s' % (b, r.stderr))
            if len(i['pal']) > 1 and i['modo'] < 2: open('%s/%s.pal' % (saida, b), 'wb').write(b''.join(struct.pack('>%dH' % len(p), *map(rgba16, p)) for p in i['pal']))
            if a.png: shutil.copy('%s/%s.png' % (T, b), saida)
        with ThreadPoolExecutor(os.cpu_count()) as e: list(e.map(um, L))
        z = sum(1 for x in L if x[2]['modo'] < 2 and not x[2]['pal']); print(len(L), 'texturas' + (', %d sem paleta propria' % z if z else ''))
    finally: shutil.rmtree(T)
if __name__ == '__main__': main()
