#!/usr/bin/env python3
"""Modelos 3D do PS1 -> malha pronta para o RSP do N64 (Tiny3D), no computador, antes de montar a ROM.
uso: malha.py lista ARQUIVO...                               acha modelos TMD, mesmo dentro de outros arquivos
     malha.py tmd SAIDA.m64 MODELO.tmd [TEXTURA.tim ...] [--em POS] [--forma]   --forma: pontos podem mudar em jogo
As texturas entram na posicao de memoria de video que cada TIM diz, como o jogo faria.

Jogo com formato proprio de modelo: use como biblioteca.
    from malha import Malha, Vram
    v = Vram(); v.tim(open('casa.tim', 'rb').read())
    m = Malha(v); o = m.objeto()
    o.face([(x, y, z), ...3 ou 4], cor=[(r, g, b), ...], normal=[(nx, ny, nz), ...], uv=[(u, w), ...], pagina=tpage, clut=clut, dupla=False, semi=False)
    m.grava('casa.m64')
Modelo que muda de forma (rosto, pano, quadros de animacao): m.objeto(forma=True) e face(..., ponto=[indices], pnormal=[indices]); no jogo, malha64_poe recebe as
listas de pontos e normais nessa ordem. Personagem com faces que ligam dois ossos: m.objeto(ossos=N) e face(..., osso=[um por canto]), com pos e normal nas
coordenadas do proprio osso; no jogo, malha64_desenha_ossos recebe uma MATRIX por osso.
Costura (canto que mistura ossos, ou com a normal de outro osso): no lugar do numero do osso, o par ([(osso, peso, (x, y, z)), ...], [(osso, peso, (nx, ny, nz)), ...]),
com pesos que somam 1. Uma face que precise ser cortada entre dois ossos vira costura sozinha.
Cor: 128 = cor cheia da textura, como no PS1. Quadrado na ordem do PS1 (0 1 / 2 3). A frente e o sentido do relogio na tela."""
import math, os, struct, sys
MAXV = 60                                                                    # pontos por leva: cabem 70 no RSP, e a sobra guarda os indices

class Vram:
    """a memoria de video do PS1 (1024x512) so para achar as texturas"""
    def __init__(s): s.m = [0] * (1024 * 512)
    def poe(s, x, y, w, h, d):
        v = struct.unpack_from('<%dH' % (w * h), d)
        for j in range(h): s.m[(y + j) * 1024 + x:(y + j) * 1024 + x + w] = v[j * w:(j + 1) * w]
    def tim(s, d, p=0):
        m, f = struct.unpack_from('<II', d, p); q = p + 8
        if m != 16: raise ValueError('nao e uma TIM')
        for _ in range(1 + (f >> 3 & 1)): n, x, y, w, h = struct.unpack_from('<IHHHH', d, q); s.poe(x, y, w, h, d[q + 12:]); q += n
    def texel(s, tp, u, v):
        m = tp >> 7 & 3; b = ((tp >> 4 & 1) * 256 + v) * 1024 + (tp & 15) * 64
        return s.m[b + u // 4] >> (u & 3) * 4 & 15 if m == 0 else s.m[b + u // 2] >> (u & 1) * 8 & 255 if m == 1 else s.m[b + u] if (tp & 15) * 64 + u < 1024 else 0
    def paleta(s, clut, n): b = (clut >> 6 & 511) * 1024 + (clut & 63) * 16; return s.m[b:b + n]
def puro(r, g, b, menos):
    """somar no N64 da a volta quando passa do branco. Entao: cor pura (o maior canal cheio) e a forca dela na transparencia; fundo * (1 - forca) + cor * forca nunca passa"""
    m = max(r, g, b); return (0, 0, 0, m) if menos or not m else (round(r * 255 / m), round(g * 255 / m), round(b * 255 / m), m)
def luz32(c, menos): return bytes(puro(*[(c >> i & 31) * 255 // 31 for i in (0, 5, 10)], menos)) if c & 0x8000 else bytes(4)
def cor_ponto(c, tex, semi):
    c = [min(255, round(x * 255 / 128) if tex else x) for x in c]
    if not semi: return (*c, 255 if semi is None else 128)
    r, g, b, a = puro(*c, semi == 2); return r, g, b, a + 2 >> 2 if semi == 3 else a
def rgba16(c): return 0 if not c else (c & 31) << 11 | (c >> 5 & 31) << 6 | (c >> 10 & 31) << 1 | 1

# ------------------------------------------------------------------ texturas: a pagina de 256x256 do PS1 nao cabe na memoria de textura do N64 (4 KB). Cada malha usa so pedacos
def bytes_linha(m, w): return w * 4 if m == 3 else ((w + 15 & ~15) >> 1) if m == 0 else w + 7 & ~7 if m == 1 else (w + 3 & ~3) * 2
def cabe(m, w, h): return (w * 2 + 7 & ~7) * h <= 2048 if m == 3 else bytes_linha(m, w) * h <= (4096 if m == 2 else 2048)
def caixa(v):
    """texels que a face usa (u0, v0, u1, v1), sem margem: fora do pedaco o N64 repete a borda. De 0 a 64 e o mesmo que de 0 a 63: o ultimo nunca chega a aparecer"""
    a = [math.floor(min(p[3][k] for p in v)) for k in (0, 1)]; b = [min(255, math.ceil(max(p[3][k] for p in v))) for k in (0, 1)]; return (*a, *[y - (y > x and (y - x) % 8 == 0) for x, y in zip(a, b)])
def normal565(n):
    l = math.sqrt(sum(c * c for c in n)) or 1; k = [max(-a - 1, min(a, round(c / l * (a + .5)))) for c, a in zip(n, (15, 31, 15))]; return (k[0] & 31) << 11 | (k[1] & 63) << 5 | k[2] & 31

def junta(L):
    """pesos em 1/4096; o mesmo ponto do mesmo osso entra uma vez so"""
    d = {}
    for b, w, x in L: k = (b, tuple(round(c) for c in x)); d[k] = d.get(k, 0) + w
    return tuple((b, w, x) for (b, x), w in sorted(d.items()))
class Objeto:
    def __init__(s, m, forma=False, ossos=0): s.m = m; s.f = []; s.tipo = 2 if ossos else 1 if forma else 0; s.ossos = ossos; s.np = s.nn = 0; s.meios = ({}, {}); s.cost = ({}, {})
    def costura(s, p, n): return s.cost[0].setdefault(junta(p), len(s.cost[0])), s.cost[1].setdefault(junta(n), len(s.cost[1])) if n else 0
    def influencias(s, v):
        if v[6] == s.ossos: return [list(d)[i] for d, i in zip(s.cost, (v[4], v[5]))] if v[1] else [list(s.cost[0])[v[4]], []]
        return [[(v[6], 1, v[0])], [(v[6], 1, v[1])] if v[1] else []]
    def meio(s, k, a, b): c = (min(a, b), max(a, b)); return a if a == b else -1 - s.meios[k].setdefault(c, len(s.meios[k]))      # ponto criado na divisao: negativo
    def face(s, pos, cor=None, normal=None, uv=None, pagina=0, clut=0, dupla=False, semi=False, abr=None, ponto=None, pnormal=None, osso=None):
        """normal: uma por face ou uma por canto; None = sem luz. cor: idem"""
        n = len(pos); cor = [(128,) * 3] if cor is None else list(cor); cor = cor * n if len(cor) == 1 else cor
        nr = [None] * n if normal is None else list(normal) * n if len(normal) == 1 else list(normal); uv = [None] * n if uv is None else list(uv)
        if s.tipo == 1 and (ponto is None or normal is not None and pnormal is None): raise ValueError('objeto com forma: diga ponto e pnormal de cada face')
        if s.tipo == 2 and osso is None: raise ValueError('objeto com ossos: diga o osso de cada canto')
        pt = list(ponto) if s.tipo == 1 else [0] * n; pn = (list(pnormal) * n)[:n] if s.tipo == 1 and normal is not None else [0] * n; os_ = list(osso) if s.tipo == 2 else [0] * n
        if s.tipo == 2:
            pos = list(pos)
            for i in range(n):
                if not isinstance(os_[i], int): pt[i], pn[i] = s.costura(*os_[i]); pos[i] = (0, 0, 0); nr[i] = nr[i] and (0, 0, 4096); os_[i] = s.ossos
        if s.tipo == 1: s.np = max(s.np, *[i + 1 for i in pt]); s.nn = max(s.nn, *[i + 1 for i in pn]) if normal is not None else s.nn
        v = [(tuple(map(float, pos[i])), nr[i], tuple(cor[i]), None if uv[i] is None else tuple(map(float, uv[i])), pt[i], pn[i], os_[i]) for i in range(n)]
        tex = None if uv[0] is None else (pagina & 0x19F if pagina >> 7 & 3 < 3 else pagina & 0x11F, clut if (pagina >> 7 & 3) < 2 else 0)
        for t in ((0, 1, 2), (1, 3, 2))[:n - 2]: s.f.append(([v[i] for i in t], tex, normal is not None, bool(dupla), (abr if abr is not None else pagina >> 5 & 3) if semi else None))

class Malha:
    def __init__(s, vram=None): s.v = vram or Vram(); s.o = []; s.t = []; s.tk = {}; s.divididos = 0
    def objeto(s, forma=False, ossos=0): o = Objeto(s, forma, ossos); s.o.append(o); return o
    def divide(s, f, o):
        """triangulo que usa mais textura do que cabe: corta ao meio a maior aresta (na textura), ate caber"""
        v, tex = f[0], f[1]; m = 3 if f[4] else tex[0] >> 7 & 3; b = caixa(v)
        if cabe(m, b[2] - b[0] + 1, b[3] - b[1] + 1): return [f]
        s.divididos += 1; i = max(range(3), key=lambda i: sum((v[i][3][k] - v[(i + 1) % 3][3][k]) ** 2 for k in (0, 1))); p, q, r = v[i], v[(i + 1) % 3], v[(i + 2) % 3]; med = lambda x, y: None if x is None else tuple((c + d) / 2 for c, d in zip(x, y))
        if o.tipo == 2 and (p[6] != q[6] or p[6] == o.ossos):                       # meio entre ossos: costura
            k = [o.influencias(x) for x in (p, q)]; pt, pn = o.costura(*[[(b, w / 2, x) for a in k for b, w, x in a[j]] for j in (0, 1)]); c = ((0, 0, 0), p[1] and (0, 0, 4096), med(p[2], q[2]), med(p[3], q[3]), pt, pn, o.ossos)
        else: c = tuple(med(p[k], q[k]) for k in range(4)) + (o.meio(0, p[4], q[4]), o.meio(1, p[5], q[5]), p[6])
        return s.divide(([p, c, r],) + f[1:], o) + s.divide(([c, q, r],) + f[1:], o)
    def textura(s, tex, r, var):
        """pedaco r = (u0, v0, w, h); var: 0 todas as cores, 1 so as opacas, 2 so as semitransparentes, 3 semitransparentes para somar, 4 para subtrair"""
        k = (tex, r, var)
        if k in s.tk: return s.tk[k]
        tp, cl = tex; m = tp >> 7 & 3; u0, v0, w, h = r; bl = bytes_linha(m, w); d = bytearray(); pal = b''
        if var > 2:
            for y in range(h):
                for x in range(w): i = s.v.texel(tp, min(u0 + x, 255), min(v0 + y, 255)); d += luz32(i if m == 2 else s.v.paleta(cl, 256 if m else 16)[i], var == 4)
            s.tk[k] = len(s.t); s.t.append((w, h, 3, bytes(d), pal)); return s.tk[k]
        quer = lambda c: c if var == 0 or (var == 2) == bool(c & 0x8000) else 0
        for y in range(h):
            l = [s.v.texel(tp, min(u0 + x, 255), min(v0 + y, 255)) for x in range(bl * 2 >> m if m < 2 else bl // 2)]
            d += bytes(l[i] << 4 | l[i + 1] for i in range(0, len(l), 2)) if m == 0 else bytes(l) if m == 1 else struct.pack('>%dH' % len(l), *[rgba16(quer(c)) for c in l])
        if m < 2: p = s.v.paleta(cl, 16 if m == 0 else 256); pal = struct.pack('>%dH' % len(p), *[rgba16(quer(c)) for c in p])
        s.tk[k] = len(s.t); s.t.append((w, h, m, bytes(d), pal)); return s.tk[k]
    def tem_stp(s, tex, r):
        """(ha cor opaca, ha cor semitransparente) no pedaco: no PS1 so as cores com o bit 15 misturam"""
        tp, cl = tex; m = tp >> 7 & 3; u0, v0, w, h = r; us = {s.v.texel(tp, min(u0 + x, 255), min(v0 + y, 255)) for y in range(h) for x in range(w)}
        c = us if m == 2 else {s.v.paleta(cl, 256 if m else 16)[i] for i in us}; return any(x and not x & 0x8000 for x in c), any(x & 0x8000 for x in c)
    def grupos(s, o):
        """triangulos por material; os de textura, por pedaco de textura que cabe"""
        G = {}
        for f in [g for f in o.f for g in (s.divide(f, o) if f[1] else [f])]: G.setdefault(f[1:], []).append(f)
        out = []
        for (tex, luz, dupla, semi), fs in G.items():
            if tex is None: out.append((-1, luz, dupla, semi, (0, 0), fs)); continue
            m = 3 if semi else tex[0] >> 7 & 3; ps = []
            cx = lambda f: caixa(f[0])
            for f in sorted(fs, key=lambda f: (cx(f)[1] // 32, cx(f)[0] // 32)):
                c = cx(f); melhor = None
                for p in ps:
                    b = p[0]; u = (min(b[0], c[0]), min(b[1], c[1]), max(b[2], c[2]), max(b[3], c[3]))
                    if cabe(m, u[2] - u[0] + 1, u[3] - u[1] + 1):
                        cresce = (u[2] - u[0] + 1) * (u[3] - u[1] + 1) - (b[2] - b[0] + 1) * (b[3] - b[1] + 1)
                        if melhor is None or cresce < melhor[0]: melhor = (cresce, p, u)
                if melhor: melhor[1][0] = melhor[2]; melhor[1][1].append(f)
                else: ps.append([c, [f]])
            for b, fl in ps:
                r = (b[0], b[1], b[2] - b[0] + 1, b[3] - b[1] + 1); g = lambda var, se: out.append((s.textura(tex, r, var), luz, dupla, se, (b[0], b[1]), fl))
                if semi is None: g(0, None); continue
                opaca, mistura = s.tem_stp(tex, r)
                if opaca: g(1 if mistura else 0, None)
                if mistura: g((4 if semi == 2 else 3) if semi else 2 if opaca else 0, semi)
        return sorted(out, key=lambda g: (g[3] is not None, g[0], g[1], g[2]))
    def binario(s, brilho=None):
        O = []
        for o in s.o:
            P = [p[0] for f in o.f for p in f[0]] or [(0, 0, 0)]; mx = max(1, max(abs(c) for p in P for c in p)); e = 0
            while o.tipo != 1 and e < 4 and mx * 2 ** (e + 1) <= 32767: e += 1                # casas de fracao: pontos criados na divisao nao arredondam
            c = [(min(p[k] for p in P) + max(p[k] for p in P)) / 2 for k in range(3)]; raio = math.ceil(math.sqrt(max(sum((p[k] - c[k]) ** 2 for k in range(3)) for p in P)))
            gs = []; ntri = 0
            for tex, luz, dupla, semi, org, fs in s.grupos(o):
                T = []
                for v, *_ in fs:
                    t = []
                    for p, n, cor, uv, pt, pn, osso in v: t.append((tuple(round(x * 2 ** e) for x in p), normal565(n) if luz else 0, cor_ponto(cor, tex >= 0, semi), (0, 0) if tex < 0 else (round((uv[0] - org[0]) * 32) + 16, round((uv[1] - org[1]) * 32) + 16), pt, pn if luz else None, osso))
                    if len({(x[0], x[4], x[6]) for x in t}) == 3: T.append(t)
                ntri += len(T)
                if T: gs.append((tex, luz, dupla, semi, partes(T)))
            O.append((e, [round(x) for x in c], raio, gs, ntri, o))
        return empacota(O, s.t)
    def grava(s, arq): b = s.binario(); open(arq, 'wb').write(b); return len(b)
    def resumo(s):
        n = sum(len(o.f) for o in s.o); return '%d objeto(s), %d triangulos%s, %d pedacos de textura (%d KB)' % (len(s.o), n, ' (+%d cortados para a textura caber)' % s.divididos if s.divididos else '', len(s.t), sum(len(t[3]) + len(t[4]) for t in s.t) + 1023 >> 10)

def partes(T):
    """levas de ate MAXV pontos, escolhendo sempre o triangulo que traz menos pontos novos; dentro delas, tiras"""
    usa = {}
    for i, t in enumerate(T):
        for v in t: usa.setdefault(v, []).append(i)
    falta = set(range(len(T))); out = []; prox = 0
    while falta:
        V = {}; L = []; perto = {}
        while True:
            i = min(perto, key=lambda i: (sum(v not in V for v in T[i]), perto[i])) if perto else None
            if i is None:
                while prox not in falta: prox += 1
                i = prox
            if len(V) + sum(v not in V for v in set(T[i])) + len({v[6] for v in V} | {v[6] for v in T[i]}) - 1 > MAXV: break
            falta.discard(i); perto.pop(i, None); L.append(T[i])
            for v in T[i]:
                if v not in V:
                    V[v] = len(V)
                    for j in usa[v]:
                        if j in falta: perto.setdefault(j, len(perto) + len(L) * 1000)
            if not falta: break
        out.append((list(V), tiras([tuple(V[v] for v in t) for t in L])))
    return out
def tiras(L):
    """triangulos -> tiras: cada indice novo faz um triangulo com os dois anteriores, trocando o sentido; bit 15 = comeca outra"""
    ar = {}; falta = set(range(len(L))); out = []
    for i, t in enumerate(L):
        for k in range(3): ar.setdefault((t[k], t[(k + 1) % 3]), []).append(i)
    def segue(i, k, tira=True):
        f = {i}; t = L[i]; s = [t[k], t[(k + 1) % 3], t[(k + 2) % 3]]; par = 1
        while True:
            a, b = s[-2], s[-1]; e = (b, a) if par else (a, b)               # no triangulo seguinte esta aresta aparece neste sentido
            j = next((j for j in ar.get(e, []) if j in falta and j not in f), None)
            if j is None: return s, f
            f.add(j); s.append(next(v for v in L[j] if v != a and v != b)); par ^= 1
    while falta:
        viz = lambda i: sum(1 for k in range(3) for j in ar.get((L[i][(k + 1) % 3], L[i][k]), []) if j in falta); i = min(falta, key=lambda i: (viz(i), i)); s, f = max((segue(i, k) for k in range(3)), key=lambda x: len(x[1])); falta -= f; out += [s[0] | 0x8000 if out else s[0]] + s[1:]
    return out

def corta(I, cabe_):
    """a lista de indices em pedacos que cabem na sobra da memoria do RSP; uma tira longa continua no pedaco seguinte"""
    ts = []
    for x in I:
        if x & 0x8000 or not ts: ts.append([x & 0x7FFF])
        else: ts[-1].append(x)
    out = [[]]
    for s in ts:
        while s:
            livre = cabe_ - len(out[-1])
            if livre < 3: out.append([]); continue
            n = min(len(s), livre)
            if n < len(s): n = n - n % 2 if n > 3 else 0                     # corta depois de um numero par de triangulos: o sentido se mantem
            if n < 3: out.append([]); continue
            out[-1] += [s[0] | (0x8000 if out[-1] else 0)] + s[1:n]; s = s[n - 2:] if n < len(s) else []
    return out

def vert(a, z): return struct.pack('>hhhHhhhHBBBBBBBBhhhh', *a[0], a[1], *z[0], z[1], *a[2], *z[2], *a[3], *z[3])
def empacota(O, T):
    """formato .m64 (malha64.h): cabecalho, objetos, grupos, levas, texturas, dados. Enderecos sao posicoes no arquivo; malha64_abre os troca por ponteiros"""
    n = 16; po = n; n += len(O) * 56; pt = n; n += len(T) * 16; pg = n; n += sum(len(o[3]) for o in O) * 12; pp = n; n += sum(len(g[4]) for o in O for g in o[3]) * 16; D = bytearray(); ini = n + 15 & ~15
    def dado(b, al=16):
        while len(D) % al: D.append(0)
        q = len(D); D.extend(b); return ini + q
    ob = gr = pa = tx = b''; ng = np = 0
    for w, h, m, d, pal in T: tx += struct.pack('>HHBBHII', w, h, m, 0, bytes_linha(m, w), dado(d), dado(pal) if pal else 0)
    for e, c, raio, gs, tri, o in O:
        VT = []; mapa = b''; real = lambda k, i: 0xFFFF if i is None else i if i >= 0 else (o.nn if k else o.np) - 1 - i
        ob += struct.pack('>hhhBBIHHI', *[max(-32768, min(32767, x)) for x in c], e, o.tipo, raio, len(gs), min(65535, tri), pg + ng * 12) + bytes(4); fim = len(ob)
        pb = pc = b''; VC = []
        for tex, luz, dupla, semi, ps in gs:
            gr += struct.pack('>hBBHHI', tex, luz | dupla << 1 | (semi is not None) << 2, semi or 0, len(ps), 0, pp + np * 16); ng += 1
            for V, I in ps:
                b = b''; cg = b''; N = []; de = {}
                for q in sorted({v[6] for v in V}):                                      # um osso de cada vez, em pares de pontos
                    for v in (l := [v for v in V if v[6] == q]): de[V.index(v)] = len(N); N.append(v)
                    if len(l) & 1: N.append(l[-1])
                    c_ = o.tipo == 2 and q == o.ossos; l += [l[-1]] * (len(l) & 1); cg += struct.pack('>HHI', q, len(l), (len(VC) if c_ else len(N) - len(l)) * 16)
                    if c_: VC += l; pc += b''.join(vert(a, z) for a, z in zip(l[::2], l[1::2]))
                V = N; I = [de[i & 0x7FFF] | i & 0x8000 for i in I]
                b = b''.join(vert(a, z) for a, z in zip(V[::2], V[1::2]))
                ls = corta(I, (70 - len(V)) * 18 - 4); tab = b''.join(struct.pack('>HHI', len(l), 0, dado(struct.pack('>%dH' % len(l), *l), 8)) for l in ls); pa += struct.pack('>HHIII', len(V), len(ls), len(VT) * 16 if o.tipo == 1 else dado(b), dado(tab, 8), dado(cg, 4) if o.tipo == 2 else 0); np += 1
                if o.tipo == 1: VT += V; pb = pb + b
        ex = [0] * 10
        if o.tipo == 1:
            md = [b''.join(struct.pack('>HH', real(k, x), real(k, y)) for x, y in o.meios[k]) for k in (0, 1)]; ex = [len(VT), o.np, len(o.meios[0]), o.nn, len(o.meios[1]), 0, dado(pb), dado(b''.join(struct.pack('>HH', real(0, v[4]), real(1, v[5])) for v in VT)), dado(md[0] + md[1], 4), 0]
        if o.tipo == 2:
            es = b''
            for q in range(o.ossos):
                P = [v[0] for f in o.f for v in f[0] if v[6] == q] + [x for c in o.cost[0] for b, w, x in c if b == q]; cc = [(min(p[k] for p in P) + max(p[k] for p in P)) / 2 for k in range(3)] if P else [0] * 3; es += struct.pack('>hhhH', *map(round, cc), math.ceil(max(math.dist(p, cc) for p in P)) + 1 if P else 0xFFFF)
            ex[5] = o.ossos; ex[9] = dado(es, 4)
            if VC:
                inf = lambda d: b''.join(struct.pack('>BBHffff', b, i == len(c) - 1, 0, w, *[y * w / 4096 for y in x]) for c in d for i, (b, w, x) in enumerate(c))
                ex[:5] = [len(VC), len(o.cost[0]), 0, len(o.cost[1]), 0]; ex[6:9] = [dado(pc), dado(b''.join(struct.pack('>HH', v[4], 0xFFFF if v[5] is None else v[5]) for v in VC)), dado(inf(o.cost[0]) + inf(o.cost[1]), 4)]
        ob += struct.pack('>6H4I', *ex) + bytes(4)
    cab = b'M644' + struct.pack('>HHII', len(O), len(T), po, pt); r = cab + ob + tx + gr + pa; return r + bytes(ini - len(r)) + bytes(D) + bytes(-len(D) % 16)

# ------------------------------------------------------------------ TMD: o formato de modelo da biblioteca do PS1
def tmd(d, m, p=0, forma=False):
    i, fl, no = struct.unpack_from('<III', d, p)
    if i != 0x41: raise ValueError('nao e um TMD')
    base = p + 12; pulou = {}
    for k in range(no):
        tv, nv, tn, nn, tp, np_, _ = struct.unpack_from('<IIIIIIi', d, base + 28 * k); o = m.objeto(forma); o.np, o.nn = (nv, nn) if forma else (0, 0); base2 = 0 if fl & 1 else base
        V = [struct.unpack_from('<hhh', d, base2 + tv + 8 * j) for j in range(nv)]; N = [struct.unpack_from('<hhh', d, base2 + tn + 8 * j) for j in range(nn)]; q = base2 + tp
        for _ in range(np_):
            ol, il, f, mo = d[q:q + 4]; c = d[q + 4:q + 4 + il * 4]; q += 4 + il * 4
            if mo >> 5 != 1: pulou[mo >> 5] = pulou.get(mo >> 5, 0) + 1; continue       # linhas e figuras
            n = 4 if mo & 8 else 3; tex = mo & 4; gour = mo & 16; luz = not f & 1; h = lambda i: struct.unpack_from('<H', c, i)[0]; x = 0; uv = cor = nor = None; pg = cl = 0
            if tex: uv = [(c[j * 4], c[j * 4 + 1]) for j in range(n)]; cl, pg = h(2), h(6); x = n * 4
            ni = None
            if luz:
                if not tex: r = n if f & 4 else 1; cor = [tuple(c[j * 4:j * 4 + 3]) for j in range(r)]; x = r * 4
                if gour: ni = [h(x + j * 4) for j in range(n)]; nor = [N[j] for j in ni]; vi = [h(x + j * 4 + 2) for j in range(n)]
                else: ni = [h(x)]; nor = [N[ni[0]]]; vi = [h(x + 2 + j * 2) for j in range(n)]
            else:
                r = n if gour else 1; cor = [tuple(c[x + j * 4:x + j * 4 + 3]) for j in range(r)]; x += r * 4; vi = [h(x + j * 2) for j in range(n)]
            o.face([V[j] for j in vi], cor, nor, uv, pg, cl, dupla=f & 2, semi=mo & 2, ponto=vi, pnormal=ni)
    return pulou
def acha(d):
    p = 0; out = []
    while (p := d.find(b'\x41\0\0\0', p)) >= 0:
        if p + 40 <= len(d):
            f, n = struct.unpack_from('<II', d, p + 4)
            if f < 2 and 0 < n < 1000 and p + 12 + 28 * n <= len(d):
                T = [struct.unpack_from('<IIIIIIi', d, p + 12 + 28 * k) for k in range(n)]
                if all(t[1] < 20000 and t[5] < 20000 and abs(t[6]) < 32 and not (t[0] | t[4]) & 3 and (f or p + 12 + t[0] + t[1] * 8 <= len(d) and p + 12 + t[4] <= len(d)) for t in T) and sum(t[1] for t in T) > 2 and sum(t[5] for t in T): out.append((p, n, sum(t[1] for t in T), sum(t[5] for t in T)))
        p += 4
    return out
def main():
    a = sys.argv[1:]; em = 0; forma = '--forma' in a; a = [x for x in a if x != '--forma']
    if '--em' in a: i = a.index('--em'); em = int(a[i + 1], 0); del a[i:i + 2]
    if len(a) < 2 or a[0] not in ('lista', 'tmd') or a[0] == 'tmd' and len(a) < 3: sys.exit(__doc__)
    if a[0] == 'lista':
        for f in a[1:]:
            for p, n, v, q in acha(open(f, 'rb').read()): print('%s em 0x%X: %d objeto(s), %d pontos, %d faces' % (f, p, n, v, q))
        return
    v = Vram()
    for t in a[3:]: v.tim(open(t, 'rb').read())
    m = Malha(v); pulou = tmd(open(a[2], 'rb').read(), m, em, forma); n = m.grava(a[1]); print('%s: %s, %d KB' % (a[1], m.resumo(), n + 1023 >> 10))
    for k, q in pulou.items(): print('  de fora: %d %s' % (q, {2: 'linhas', 3: 'figuras'}.get(k, 'primitivas de tipo %d' % k)))
if __name__ == '__main__': main()
