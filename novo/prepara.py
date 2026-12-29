#!/usr/bin/env python3
"""Prepara os fontes de um jogo decompilado para o kit e diz o que ainda falta.
uso: prepara.py FONTES SAIDA          copia, trocando so o que e do processador do PS1
     prepara.py FONTES                so o relatorio
Projetos de decompilacao trazem as macros gte_* escritas em assembly, muitas vezes repetidas em cada arquivo. Aqui elas saem, e valem as do kit (gte/psyq_gte.h).
O relatorio lista as funcoes da biblioteca do PS1 que o jogo chama e o kit nao tem, e cada trecho de assembly que sobrou: esses precisam virar C."""
import os, re, sys, collections
KIT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
def le(p): return open(p, encoding='latin-1', newline='').read()
def sem(t): return re.sub(r'"(?:\\.|[^"\\\n])*"', '""', re.sub(r'//[^\n]*', '', re.sub(r'/\*.*?\*/', lambda m: '\n' * m[0].count('\n'), t, flags=re.S)))
def fontes(d, ext): return sorted(os.path.join(r, f) for r, _, fs in os.walk(d) for f in fs if f.lower().endswith(ext))
# comecos de nome da biblioteca do PS1. O que o proprio jogo define nao entra
LIB = re.compile(r'^(gte_\w+|(Cd|Ds|Spu|Ss|DecDCT|Pad|Fnt|Tim)[A-Z]\w*|St(SetRing|ClearRing|UnSetRing|SetStream|SetMask|GetNext\w*|FreeRing|CdInterrupt\w*|GetBackloc|RingStatus)|(Init|Start|Stop)PAD|_?(card|bu)_\w+|_new_card|(Open|Close|Enable|Disable|Test|Wait)Event|(Un)?DeliverEvent|(Set|Get|Start|Stop|Reset)RCnt|(Open|Close|Change)Th|Get[GS]p|(Open|Read)TIM|VSync\w*|(Load|Store|Move|Clear)Image2?|DrawSync\w*|DrawOTag\w*|DrawPrim|(Put|Get|SetDef)(Draw|Disp)Env|ClearOTagR?|(Add|Cat|Term|Next|Marge)Prims?|Set(Poly|Line|Sprt|Tile)\w*|SetDraw\w+|SetTexWindow|Load(TPage|Clut2?)|Get(TPage|Clut)|Reset(Graph|Callback)|RestartCallback|SetDispMask|'
    r'Rot(Matrix\w*|Trans\w*|Average\w*)|(Mul|Comp|Trans|Scale|Transpose|Apply|Set|Read|Push|Pop|SetMul)(Rot|Light|Color|Trans)?Matrix\w*|(Vector)?Normal(Color|Clip|S|SS)\w*|(Vector|Matrix)Normal\w*|Average(S?Z)[34]|Square(Root)?(0|12)|InvSquareRoot|OuterProduct\w+|LoadAverage\w+|InitGeom|SetGeom\w+|Set(Back|Far)Color|SetFog\w+|LocalLight|(Dpq|Color)(Color|Col|Dpq)\w*|[rc]sin|[rc]cos|r?catan2?|ratan2|(First|Next)file|InitCARD|StartCARD|StopCARD|(Enter|Exit)CriticalSection|InitHeap|SetSp|SetMem|Exec|LoadExec|LoadTest)$')
def nomes_kit():
    t = ''.join(sem(le(p)) for d in ('psx', 'gte', 'desenho', 'som', 'sistema', 'dados') for p in fontes(os.path.join(KIT, d), ('.h', '.c'))); return set(re.findall(r'\b[A-Za-z_]\w*\b', t)) | {'gte_' + n for n in re.findall(r'X\((\w+), 0x', le(KIT + '/gte/gte64.h'))}
def limpa(t):
    """tira as #define gte_* escritas em assembly"""
    n = 0; o = []; L = t.split('\n'); i = 0
    while i < len(L):
        j = i
        while L[j].rstrip('\r').endswith('\\') and j + 1 < len(L): j += 1
        b = '\n'.join(L[i:j + 1])
        if re.match(r'\s*#\s*define\s+gte_\w+', b): n += 1; o += ['\r' if L[k].endswith('\r') else '' for k in range(i, j + 1)]      # linhas vazias: a numeracao continua a mesma
        else: o += L[i:j + 1]
        i = j + 1
    return '\n'.join(o), n
def main():
    if len(sys.argv) not in (2, 3): sys.exit(__doc__)
    F = os.path.abspath(sys.argv[1]); S = os.path.abspath(sys.argv[2]) if len(sys.argv) > 2 else None
    if not os.path.isdir(F): sys.exit('nao achei a pasta ' + F)
    if S and (S + os.sep).startswith(F + os.sep): sys.exit('a saida nao pode ficar dentro dos fontes')
    if S and os.path.isdir(S) and os.listdir(S): sys.exit(S + ' ja existe e nao esta vazia: nada foi feito')
    tem = nomes_kit(); T = {}; tirou = 0
    for p in fontes(F, ('.c', '.h')):
        t, n = limpa(le(p)); tirou += n; T[os.path.relpath(p, F)] = t
        if S: q = os.path.join(S, os.path.relpath(p, F)); os.makedirs(os.path.dirname(q), exist_ok=True); open(q, 'w', encoding='latin-1', newline='').write(t)
    C = {p: sem(t) for p, t in T.items()}; tudo = '\n'.join(C.values()); defs = set(re.findall(r'^[A-Za-z_][\w \t\*]*?\b([A-Za-z_]\w*)\s*\([^;{}]*\)\s*\{', tudo, flags=re.M)) | set(re.findall(r'^\s*#\s*define\s+(\w+)', tudo, flags=re.M))
    falta = collections.defaultdict(set); usa = set()
    for p, t in C.items():
        for w in set(re.findall(r'\b([A-Za-z_]\w*)\s*\(', t)):
            if LIB.match(w) and w not in defs: usa.add(w); (falta[w].add(p) if w not in tem else None)
    print('%d arquivos, %d macros gte_* trocadas pelas do kit' % (len(T), tirou)); print('%d funcoes da biblioteca do PS1 em uso; o kit tem %d' % (len(usa), len(usa) - len(falta)))
    for w in sorted(falta): print('  falta %-24s %s' % (w, ', '.join(sorted(falta[w])[:4])))
    A = []
    for p, t in C.items():
        for i, l in enumerate(t.split('\n'), 1):
            if re.search(r'\bINCLUDE_ASM\s*\(', l) and 'define' not in l: A.append((p, i, 'INCLUDE_ASM ' + ', '.join(re.findall(r',\s*(\w+)\s*\)', l))))
            elif re.search(r'\b(__asm__|asm)\s*(__)?(volatile(__)?)?\s*\(', l) and not re.search(r'\)\s*(__asm__|asm)\s*\(|\w[\]\w]*\s+(__asm__|asm)\s*\(""\)', l) and 'define' not in l: A.append((p, i, 'assembly'))
    if A: print('%d trechos em assembly para reescrever em C:' % len(A))
    for p, i, o in A: print('  %s:%d %s' % (p, i, o))
if __name__ == '__main__': main()
