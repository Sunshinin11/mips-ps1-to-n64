#!/usr/bin/env python3
"""confere_mdec.py PROGRAMA ARQUIVO.BSS... : cada fundo (um a cada 64 KB, 320x240) aberto pelo kit e pelo ffmpeg, comparados ponto a ponto"""
import struct, subprocess as sp, sys, os, tempfile, numpy as np
def st(bs, n, L, A):
    k = (len(bs) + 2015) // 2016; o = b''
    for i in range(k):
        d = bs[i * 2016:(i + 1) * 2016].ljust(2016, b'\0'); h = struct.pack('<IHHIIHHI4s4x', 0x80010160, i, k, n, len(bs), L, A, 0, bs[:4])
        o += b'\0' + b'\xff' * 10 + b'\0' + bytes((0, 2, 0, 2)) + bytes((1, 0, 0x48, 0)) * 2 + h + d + bytes(280)
    return o
T = tempfile.mkdtemp(); n = pior = 0; soma = 0.; erros = []; L, A = 320, 240
for a in sys.argv[2:]:
    d = open(a, 'rb').read(); Q = [d[i:i + 65536] for i in range(0, len(d), 65536)]
    Q = [q for q in Q if len(q) > 8 and struct.unpack_from('<H', q, 2)[0] == 0x3800]
    if not Q: continue
    open(T + '/v.str', 'wb').write(b''.join(st(q, i + 1, L, A) for i, q in enumerate(Q)) + st(Q[-1], len(Q) + 1, L, A))
    r = sp.run(['ffmpeg', '-v', 'error', '-f', 'psxstr', '-i', T + '/v.str', '-frames:v', str(len(Q)), '-fps_mode', 'passthrough', '-f', 'rawvideo', '-pix_fmt', 'yuvj420p', '-'], capture_output=True).stdout; tam = L * A * 3 // 2
    for i, q in enumerate(Q):
        open(T + '/q.bs', 'wb').write(q); p = sp.run(['qemu-mips', sys.argv[1], T + '/q.bs', str(L), str(A), T + '/q.rgb'], capture_output=True, text=True); n += 1
        if p.returncode or len(r) < (i + 1) * tam: erros.append('%s quadro %d: %s' % (os.path.basename(a), i, p.stdout.strip() or 'ffmpeg nao abriu')); continue
        f = np.frombuffer(r[i * tam:(i + 1) * tam], np.uint8).astype(float); Y = f[:L * A].reshape(A, L) - 128; U, V = (f[L * A + k * L * A // 4:][:L * A // 4].reshape(A // 2, L // 2).repeat(2, 0).repeat(2, 1) - 128 for k in (0, 1))
        R = np.stack([Y + 1.402 * V, Y - .3437 * U - .7143 * V, Y + 1.772 * U], 2) + 128; e = np.abs(np.clip(R, 0, 255) - np.fromfile(T + '/q.rgb', np.uint8).reshape(A, L, 3)); soma += e.mean(); pior = max(pior, e.mean())
        if e.mean() > 3: erros.append('%s quadro %d: diferenca media %.1f' % (os.path.basename(a), i, e.mean()))
print('%d fundos, %d com erro; diferenca media %.2f de 255, pior quadro %.2f' % (n, len(erros), soma / max(1, n - len(erros)), pior)); print('\n'.join(erros[:12])); sys.exit(bool(erros))
