#!/usr/bin/env python3
"""Raio-x de gravacoes do jogo: onde esta o chiado, se o som estoura, se falha ou se atrasa.
uso: mede.py original.wav port.wav [mais.wav ...]     (WAV de 16 bits; o primeiro e a referencia: o jogo no PS1, na mesma cena)"""
import sys, struct, numpy as np
FAIXAS = (60, 250), (250, 1000), (1000, 2500), (2500, 5000), (5000, 8000), (8000, 11000), (11000, 16000), (16000, 20000)
def le(p):
    d = open(p, 'rb').read(); i, sr, ch = 12, 44100, 2
    if d[:4] != b'RIFF': sys.exit(p + ': nao e WAV')
    while i < len(d) - 8:
        t, n = d[i:i + 4], struct.unpack_from('<I', d, i + 4)[0]
        if t == b'fmt ': ch, sr = struct.unpack_from('<HI', d, i + 10)
        if t == b'data': x = d[i + 8:i + 8 + n]; return sr, np.frombuffer(x[:len(x) // (2 * ch) * 2 * ch], '<i2').reshape(-1, ch).astype(float)
        i += 8 + n + (n & 1)
def analisa(sr, x):
    m = x.mean(1); k = len(m) // 2048; S = (np.abs(np.fft.rfft(m[:k * 2048].reshape(k, 2048) * np.hanning(2048), axis=1)) ** 2).mean(0); q = np.fft.rfftfreq(2048, 1 / sr)
    B = [10 * np.log10(S[(q >= a) & (q < b)].sum() / 2048 ** 2 + 1e-9) if a < sr / 2 else np.nan for a, b in FAIXAS]
    # falha: silencio exato de 2 a 200 ms com som forte encostado dos dois lados
    z = np.abs(x).max(1) < 2; e = np.flatnonzero(np.diff(np.r_[0, z.astype(int), 0])); f = 0; j = int(sr * .003)
    for a, b in zip(e[::2], e[1::2]):
        if .002 < (b - a) / sr < .2 and a > j and b + j < len(x) and min(np.abs(x[a - j:a]).max(), np.abs(x[b:b + j]).max()) > 600: f += 1
    return len(m) / sr, B, int((np.abs(x) >= 32700).sum()), int(np.abs(x).max()), f
R = [(p, *analisa(*le(p))) for p in sys.argv[1:]]
if not R: sys.exit(__doc__)
print('%-24s %7s %6s %6s %6s  ' % ('', 'segs', 'pico', 'corte', 'falhas') + ' '.join('%6d' % a for a, b in FAIXAS) + '  Hz em diante, dB')
for n, (p, s, B, c, pk, f) in enumerate(R): print('%-24s %7.1f %6d %6d %6d  ' % (p.split('/')[-1][-24:], s, pk, c, f) + ' '.join('%6.1f' % (b - (R[0][2][i] if n else 0)) for i, b in enumerate(B)) + ('  (diferenca)' if n else ''))
for p, s, B, c, pk, f in R[1:]:
    d = np.array(B) - np.array(R[0][2]); d -= np.nanmedian(d); L = []
    if f > R[0][5] + 1: L.append('som falhando (%d buracos): a fila de som seca; chame som_enche() no meio dos quadros longos e nas esperas' % f)
    if c > R[0][3] + 20: L.append('som estourando (%d amostras no limite): baixe o volume geral' % c)
    if np.nanmax(d[4:]) > 3: L.append('agudos sobrando (+%.0f dB): chiado de compressao ou frequencia falsa; use a traducao direta e saida de 32 kHz' % np.nanmax(d[4:]))
    if np.nanmin(d[4:7]) < -6: L.append('agudos faltando (%.0f dB): taxa de saida baixa ou amostra reduzida demais' % np.nanmin(d[4:7]))
    if s > R[0][1] * 1.03: L.append('durou %.0f%% a mais que o original: o jogo ou o som esta atrasando' % (100 * s / R[0][1] - 100))
    print(p.split('/')[-1] + ':', '; '.join(L) or 'dentro do original')
