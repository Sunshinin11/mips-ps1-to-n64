"""marcas: da nome as funcoes das bibliotecas da Sony dentro de um executavel, comparando com as impressoes digitais de marcas.json.gz"""
import collections, gzip, hashlib, json, re, struct
from pathlib import Path
CHAVE = 5
def _g(w):
    op = w >> 26
    if op in (2, 3): return w & 0xFC000000
    if op in (9, 13, 15) or op >= 0x20: return w & 0xFFFF0000           # onde o ligador pode ter posto um endereco
    return w
def geral(W): return ''.join('%08x' % _g(w) for w in W)  if len(W) < 2 else hashlib.blake2b(struct.pack('<%dI' % len(W), *map(_g, W)), digest_size=5).hexdigest()
_M = (0xFFFFFFFF, 0xFFFF0000, 0xFC000000, 0)
def resumo(W, M): return hashlib.blake2b(struct.pack('<%dI' % len(W), *(w & _M[m] for w, m in zip(W, M))), digest_size=7).hexdigest()

def aprendidas(J):
    """revisoes que nenhum SDK publico tem, aprendidas de jogos com decompilacao (aprende.py). Valem com qualquer versao da biblioteca"""
    p = Path(__file__).with_name('marcas_mais.json')
    if not p.exists(): return []
    v = range(len(J['versoes'])); return [[r['c'], r['n'], r['m'], r['h'], r['nomes'], [J['libs'].index(r['lib']) * 32 + i for i in v], 1, [r['ordem']] * len(v)] for r in json.loads(p.read_text())]

def reconhece(d, base):
    """({endereco: nome}, {biblioteca: versao}). So codigo que confere palavra por palavra ganha nome"""
    J = json.loads(gzip.decompress(Path(__file__).with_name('marcas.json.gz').read_bytes())); J['marcas'] += aprendidas(J); W = struct.unpack('<%dI' % (len(d) // 4), d[:len(d) & ~3]); I = collections.defaultdict(list)
    for r in J['marcas']: I[min(r[1], CHAVE), r[0]].append(r)
    H = []; tams = sorted({n for n, _ in I})
    for k, w in enumerate(W):
        if not w and W[k - 1:k] != (0x03E00008,): continue
        for n in tams:
            for r in I.get((n, geral(W[k:k + n])), ()) if k + n <= len(W) else ():
                if k + r[1] > len(W): continue
                M = r[2] if isinstance(r[2], list) else [('.abc').index(c) for q, c in re.findall(r'(\d+)(.)', r[2]) for _ in range(int(q))]; r[2] = M
                if resumo(W[k:k + r[1]], M) == r[3]: H.append((k, r))
    # a versao de cada biblioteca e a que explica mais codigo
    P = collections.defaultdict(collections.Counter)
    for k, r in H:
        if r[1] >= 8:
            for lv in r[5]: P[lv >> 5][lv & 31] += r[1]
    ver = {l: max(c, key=lambda v: (c[v], v)) for l, c in P.items()}; bom = lambda r: any(ver.get(q >> 5) == q & 31 for q in r[5])
    # biblioteca de que so se achou um pedacinho, igual a um pedaco de outra que o jogo usa de verdade: nao e ela
    forca = lambda r: max(P[q >> 5][ver[q >> 5]] if q >> 5 in ver else 0 for q in r[5]); mais = collections.Counter()
    for k, r in H:
        f = forca(r)
        for x in range(k, k + r[1]): mais[x] = max(mais[x], f)
    H = [(k, r) for k, r in H if r[1] < 8 or forca(r) >= 64 or forca(r) * 8 >= max(mais[x] for x in range(k, k + r[1]))]
    # objeto grande se prova sozinho; pequeno (ha codigo de jogo igual por acaso) so vale encostado num que ja valeu, da mesma biblioteca
    H.sort(key=lambda x: (not bom(x[1]), -x[1][6], -x[1][1])); dono = {}; N = {}; pontas = collections.defaultdict(set); aceitos = []
    def aceita(k, r):
        if any(x in dono for x in range(k, k + r[1])): return False
        for x in range(k, k + r[1]): dono[x] = 1
        for a, n in r[4]: N.setdefault(base + (k + a) * 4, n)
        aceitos.append((k, r))
        for q in r[5]: pontas[k].add(q >> 5); pontas[k + r[1]].add(q >> 5)
        return True
    fixas = lambda r: sum(m == 0 for m in r[2])
    for k, r in H:
        if r[1] >= 12 and fixas(r) >= 8: aceita(k, r)
    resto = [x for x in H if not (x[1][1] >= 12 and fixas(x[1]) >= 8)]; mudou = True
    while mudou:
        mudou = False
        for k, r in resto:
            L = {q >> 5 for q in r[5]}; e = k + r[1]
            perto = L & pontas[k] or L & pontas[e] or W[k - 1:k] == (0,) and L & pontas[k - 1]
            if perto and bom(r) and aceita(k, r): mudou = True
    desempata(H, aceitos, ver, N, base); pela_chamada(H, aceitos, W, N, base)
    return N, {J['libs'][l]: J['versoes'][v] for l, v in ver.items() if any(True for k, r in H if bom(r))}

# gemeas que so mudam na funcao que chamam: a ordem da biblioteca nem sempre decide, a chamada sim
CHAMA = {'SpuRead': '_spu_Fr', 'SpuWrite': '_spu_Fw', 'CdSync': 'CD_sync', 'CdReady': 'CD_ready', 'CdFlush': 'CD_flush', 'CdDataSync': 'CD_datasync', 'CdGetSector': 'CD_getsector', 'CdGetSector2': 'CD_getsector2'}
def pela_chamada(H, aceitos, W, N, base):
    V = collections.defaultdict(set)
    for k, r in H:
        if len(r[4]) == 1: V[k, r[1]].add(r[4][0][1])
    for k, r in aceitos:
        for n in V[k, r[1]] if len(V[k, r[1]]) > 1 else ():
            if n in CHAMA and any(w >> 26 == 3 and N.get(0x80000000 | (w & 0x3FFFFFF) << 2) == CHAMA[n] for w in W[k:k + r[1]]): N[base + k * 4] = n

def desempata(H, aceitos, ver, N, base):
    """Objetos pequenos podem ser iguais palavra por palavra (CdFlush, CdSync e CdReady so mudam no endereco que chamam). O ligador da Sony poe os objetos
    na ordem da biblioteca: entre vizinhos que ja tem nome, so um dos nomes possiveis deixa a fila crescente."""
    V = collections.defaultdict(list)
    for k, r in H: V[k, r[1]].append(r)
    for l, v in ver.items():
        q = l * 32 + v; fila = []
        for k, r in sorted(aceitos, key=lambda x: x[0]):
            if r[6] and q in r[5]: fila.append((k, sorted(((c[7][c[5].index(q)], c) for c in V[k, r[1]] if c[6] and q in c[5]), key=lambda x: x[0])))
        if not any(len(c) > 1 for _, c in fila): continue
        custo = [(0, None)] * len(fila[0][1]); passos = [custo]              # o caminho mais curto: andar para tras na biblioteca custa caro
        for (_, A), (_, B) in zip(fila, fila[1:]):
            custo = [min((passos[-1][i][0] + (b[0] - a[0] if b[0] > a[0] else 1000), i) for i, a in enumerate(A)) for b in B]; passos.append(custo)
        i = min(range(len(custo)), key=lambda x: custo[x][0])
        for (k, C), p in zip(reversed(fila), reversed(passos)):
            if len(C) > 1:
                for a, n in C[i][1][4]: N[base + (k + a) * 4] = n
            i = p[i][1]
