#!/usr/bin/env python3
"""Bancos de som do PS1 (VAB: .VH + .VB) -> amostras do N64 (wav64) e a tabela bancos.tab, lidas por som64.c.

uso: vab.py SAIDA ENTRADA... [--soltas ARQ[:POS[:FIM]]]... [--usos arq] [--copias N] [--sdk PASTA] [--sem-busca]
  ENTRADA   um .VH (o .VB do lado e achado sozinho), um .VAB inteiro, ou uma pasta (procura dentro)
  --soltas  amostras sem banco, uma atras da outra, dentro de um arquivo qualquer (jogos com driver proprio); POS e FIM em bytes, 0x vale.
            Vai para soltas.tab, usada por som_ram e som_toca_direto. O tom quem decide e o jogo: se ele toca acima de 32 kHz (pitch 0xB9C),
            --copias-soltas 1 ou 2 evita frequencia falsa, com arquivo maior. Acima de 96 kHz (pitch 0x22DC) sem copia, o tom trava
  --usos    texto com "ARQUIVO prog tom nota" por linha (ARQUIVO aceita *): as notas que o jogo toca. Com isso so ganham copia de meia
            taxa as amostras tocadas acima de 32 kHz. Sem isso, ganha copias (ate --copias) toda amostra que o banco deixa chegar la
"""
import sys, os, glob, struct, hashlib, argparse, fnmatch, tempfile, subprocess as sp
from concurrent.futures import ThreadPoolExecutor
from math import sin, cos, pi
FMAX = 32000                                            # igual a FMAX em som64.c
FILTROS = (0, 0), (60, 0), (115, -52), (98, -55), (122, -60)

def descomprime(d):
    """ADPCM do PS1 -> (amostras, ponto de volta ou -1)"""
    out, h1, h2, volta, rep = [], 0, 0, -1, 0
    for i in range(0, len(d) - 15, 16):
        s, f, fl = d[i] & 15, min(d[i] >> 4, 4), d[i + 1]; s = 9 if s > 12 else s
        if fl & 4: volta = len(out)
        a, b = FILTROS[f]
        for k in range(28):
            x = d[i + 2 + k // 2] >> (4 * (k & 1)) & 15; x = (x - 16 if x > 7 else x) << 12
            v = max(-32768, min(32767, (x >> s) + ((h1 * a + h2 * b + 32) >> 6))); h1, h2 = v, h1; out.append(v)
        if fl & 1: rep = fl & 2; break
    return out, (max(volta, 0) if rep else -1)

NUCLEO = [(.5 if not k else sin(pi * k / 2) / (pi * k)) * (.54 + .46 * cos(pi * k / 16)) for k in range(-15, 16)]
def meia(w, volta):
    """metade da taxa, com filtro para os agudos nao virarem frequencia falsa. Onde a onda repete, o filtro enxerga a emenda"""
    n, g = len(w), sum(NUCLEO); c = w[volta:] if volta >= 0 else [w[-1]]
    z = (([w[k % n] for k in range(-15, 0)]) if volta == 0 else [0] * 15) + w + [c[k % len(c)] for k in range(16)]
    return [max(-32768, min(32767, round(sum(a * b for a, b in zip(NUCLEO, z[i:i + 31])) / g))) for i in range(0, n, 2)]

def grava(nome, w):
    n = len(w) * 2
    open(nome, 'wb').write(struct.pack('<4sI4s4sIHHIIHH4sI', b'RIFF', 36 + n, b'WAVE', b'fmt ', 16, 1, 1, 44100, 88200, 2, 16, b'data', n) + struct.pack('<%dh' % len(w), *w))

def bancos(entradas):
    L = []
    for e in entradas:
        if os.path.isdir(e): L += sorted(p for p in glob.glob(e + '/**/*', recursive=True) if p.upper().endswith(('.VH', '.VAB')))
        elif os.path.exists(e): L.append(e)
        else: sys.exit('nao achei ' + e)
    for p in L:
        h = open(p, 'rb').read()
        if h[:4] != b'pBAV': print('nao e banco:', p); continue
        ps = struct.unpack_from('<H', h, 18)[0]; hs = 0x820 + ps * 512 + 512
        if p[-1] in 'hH':
            vb = p[:-1] + ('B' if p[-1] == 'H' else 'b')
            if not os.path.exists(vb): print('sem amostras (.VB):', p); continue
            yield os.path.basename(p), h[:hs], open(vb, 'rb').read()
        else: yield os.path.basename(p), h[:hs], h[hs:]

def main():
    a = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    a.add_argument('saida'); a.add_argument('entrada', nargs='*'); a.add_argument('--soltas', action='append', default=[]); a.add_argument('--copias-soltas', type=int, default=0); a.add_argument('--usos'); a.add_argument('--copias', type=int, default=2)
    a.add_argument('--sdk', default=os.environ.get('N64_INST')); a.add_argument('--sem-busca', action='store_true'); a = a.parse_args()
    if not a.sdk: sys.exit('diga onde o SDK esta instalado: N64_INST ou --sdk')
    conv = os.path.join(a.sdk, 'bin', 'audioconv64' + ('.exe' if os.name == 'nt' else ''))
    if not a.sem_busca and 'search=true' not in sp.run([conv, '--help-compress'], capture_output=True, text=True).stdout:
        sys.exit('este audioconv64 nao tem a traducao direta: rode som/sdk/aplica.sh (ou use --sem-busca)')
    usos = [(l[0], *map(int, l[1:4])) for l in (x.split('#')[0].split() for x in open(a.usos)) if l] if a.usos else None
    os.makedirs(a.saida, exist_ok=True); S, T, sons, fmax, limite = {}, {}, [], {}, 3 if usos else a.copias
    for nome, H, D in bancos(a.entrada):
        ps, vs = struct.unpack_from('<H', H, 18)[0], struct.unpack_from('<H', H, 22)[0]; vt = struct.unpack_from('<256H', H, len(H) - 512)
        chave = 0x811C9DC5
        for x in H[:32] + H[0x820:]: chave = (chave ^ x) * 0x01000193 & 0xFFFFFFFF
        if chave in T: continue
        ids, p = [0xFFFF] * (vs + 1), 0
        for v in range(1, vs + 1):
            d = D[p:p + vt[v] * 8]; p += vt[v] * 8; m = hashlib.md5(d).digest()
            if m not in S:
                w, volta = descomprime(d)
                if volta < 0:                           # tira o silencio do fim
                    e = len(w)
                    while e > 64 and abs(w[e - 1]) < 24: e -= 1
                    w = w[:e + 64]
                S[m] = len(S); sons.append((w or [0] * 64, volta))
            ids[v] = S[m]
        T[chave] = ids; pos = 0
        for pr in range(128):
            if not H[32 + pr * 16]: continue
            for t in range(min(16, H[32 + pr * 16])):
                q = H[0x820 + pos * 512 + t * 32:][:32]; v = q[22] | q[23] << 8
                if not 0 < v <= vs: continue
                N = [n for f, x, y, n in usos if (x, y) == (pr, t) and fnmatch.fnmatch(nome, f)] if usos else [min(q[7], q[4] + 24)]
                for n in N: fmax[ids[v]] = max(fmax.get(ids[v], 0), 44100 * 2 ** (((n + 60 - q[4]) * 16 + q[5] // 8) / 192 - 5))
            pos += 1
    soltas, soltas_id = {}, set()
    for e in a.soltas:
        q = e.split(':'); n = len(q) - next((i for i, x in enumerate(reversed(q)) if not x or x[0] not in '0123456789'), len(q)) ; arq = ':'.join(q[:n]); lim = [int(x, 0) for x in q[n:]]
        if not os.path.exists(arq): sys.exit('nao achei ' + arq)
        d = open(arq, 'rb').read(); d = d[lim[0] if lim else 0:lim[1] if len(lim) > 1 else None]; p = ruins = 0
        while p + 16 <= len(d):
            if not any(d[p:p + 16]): p += 16; continue
            f = p; ok = True
            while f + 16 <= len(d):
                ok &= d[f] & 15 <= 12 and d[f] >> 4 <= 4 and d[f + 1] <= 7; f += 16
                if d[f - 15] & 1: break
            else: break
            x = d[p:f]; p = f
            if not ok or len(x) < 32: ruins += 1; continue
            h = 0x811C9DC5
            for w in struct.unpack('>%dI' % (len(x) // 4), x): h = (h ^ w) * 0x01000193 & 0xFFFFFFFF
            m = hashlib.md5(x).digest()
            if m not in S: S[m] = len(sons); w, v = descomprime(x); sons.append((w, v))
            soltas[h] = (len(x), S[m]); soltas_id.add(S[m])
        print('%s: %d amostras soltas%s' % (arq, len(soltas), ', %d trechos que nao sao som' % ruins if ruins else ''))
    if not sons: sys.exit('nenhuma amostra')
    tmp = tempfile.mkdtemp(); lista, niveis = [], [0] * len(sons)
    for i, (w, v) in enumerate(sons):
        f, n = fmax.get(i, 0), '%03d' % i; grava('%s/%s.wav' % (tmp, n), w); lista.append((n, v))
        lim = limite
        if i in soltas_id and a.copias_soltas: lim = max(limite, a.copias_soltas); f = max(f, 40000 * 2 ** (a.copias_soltas - 1))
        while f > FMAX and niveis[i] < lim and (len(w) >= 128 if v < 0 else len(w) >= 56 and not v & 1 and not len(w) & 1):
            w = meia(w, v); v = v // 2 if v >= 0 else -1; f /= 2; niveis[i] += 1; n = '%03d%c' % (i, 96 + niveis[i]); grava('%s/%s.wav' % (tmp, n), w); lista.append((n, v))
    def um(x):
        n, v = x; r = sp.run([conv, '--wav-compress', 'vadpcm' + ('' if a.sem_busca else ',search=true'), *(['--wav-loop', 'true', '--wav-loop-offset', str(v)] if v >= 0 else []), '-o', a.saida, '%s/%s.wav' % (tmp, n)], capture_output=True, text=True)
        os.remove('%s/%s.wav' % (tmp, n))
        if r.returncode: raise SystemExit('falhou %s: %s' % (n, r.stderr))
        return os.path.getsize('%s/%s.wav64' % (a.saida, n))
    with ThreadPoolExecutor(os.cpu_count()) as e: total = sum(e.map(um, lista))
    os.rmdir(tmp); o = struct.pack('>II', len(T), len(sons))
    for k in sorted(T): o += struct.pack('>IH', k, len(T[k])) + struct.pack('>%dH' % len(T[k]), *T[k])
    open(os.path.join(a.saida, 'bancos.tab'), 'wb').write(o + bytes(niveis))
    if soltas: open(os.path.join(a.saida, 'soltas.tab'), 'wb').write(b''.join(struct.pack('>IIHH', h, *soltas[h], 0) for h in sorted(soltas)))
    print('%d bancos, %d amostras, %d copias de meia taxa, %d KB' % (len(T), len(sons), sum(niveis), total // 1024))
main()
