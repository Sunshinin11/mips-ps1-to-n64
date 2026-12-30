#!/usr/bin/env python3
"""Refaz ponte/tabela.txt a partir dos cabecalhos de psx/. So quem mexe no kit precisa rodar: python3 ponte/gera_tabela.py N64_INST  (pede pycparser)

Cada linha da tabela e uma funcao do PS1:  CLASSE NOME FUNCAO_DO_KIT RETORNO ARGUMENTOS...
  CLASSE   A = fala com o aparelho: sempre vai para o modulo do kit;  P = conta pura: so vai se o tradutor nao der conta do codigo original;  B = so quando for chamada da BIOS
  i        numero                           z        texto (entra)                    fX       funcao do jogo (X = tipo do aviso, ver ponte64.c)
  e:T*n    n estruturas T, o jogo escreveu  o:T*n    o modulo escreve                  x:T*n    os dois
  E:n O:n  n bytes crus que entram / saem   =k       (retorno) o argumento k, ou 0     v        nada
a0, a1... nas contas sao os argumentos do jogo."""
import re, subprocess, sys, os
from pycparser import c_parser, c_ast
K = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CAB = 'libapi libetc libpad libtap libgun libcomb libsio libcd libds libspu libsnd libpress libmcrd libmcx mcgui libgte'.split()
src = ''.join('#include "%s.h"\n' % c if c != 'libapi' else '' for c in CAB) + '#include "libapi.h"\n'
def pre(s): return subprocess.run([sys.argv[1] + '/bin/mips64-elf-gcc', '-std=gnu99', '-E', '-P', '-mabi=o64', '-D__attribute__(x)=', '-D__asm__(...)=', '-D__extension__=', '-D__inline__=', '-D__inline=', '-Drestrict=', '-D__restrict=', '-D__builtin_va_list=int'] +
    ['-I%s/%s' % (K, d) for d in ('testes/falso', 'psx', 'gte', 'desenho', 'som', 'sistema', 'dados')] + ['-xc', '-'], input=s, capture_output=True, text=True, check=True).stdout
arv = c_parser.CParser().parse(pre(src)); TD, ST = {}, {}
def reg(t):
    if isinstance(t, c_ast.Struct) and t.decls: ST[t.name] = t
    for _, c in t.children(): reg(c)
for e in arv.ext:
    reg(e)
    if isinstance(e, c_ast.Typedef): TD[e.name] = e.type
BAS = {'char': 'b', 'signed char': 'b', 'unsigned char': 'b', 'short': 'h', 'int': 'w', 'long': 'w', 'unsigned': 'w', '_Bool': 'b', 'float': 'w', 'unsigned long': 'w', 'long unsigned': 'w', 'unsigned int': 'w', 'short unsigned': 'h', 'unsigned short': 'h', 'long int': 'w', 'long unsigned int': 'w', 'short unsigned int': 'h', 'short int': 'h'}
def cru(t):
    while True:
        if isinstance(t, c_ast.TypeDecl): t = t.type
        elif isinstance(t, c_ast.IdentifierType) and t.names[0] in TD: t = TD[t.names[0]]
        else: return t
def fmt(t):
    """letras do formato: b, h, w por campo"""
    t = cru(t)
    if isinstance(t, c_ast.IdentifierType): return [(BAS[' '.join(t.names)], 1)]
    if isinstance(t, c_ast.PtrDecl): return [('w', 1)]
    if isinstance(t, c_ast.ArrayDecl):
        n = int(t.dim.value, 0); f = fmt(t.type); return [(f[0][0], f[0][1] * n)] if len(f) == 1 else f * n
    if isinstance(t, (c_ast.Struct, c_ast.Union)):
        if not t.decls: t = ST[t.name]
        r = []
        for d in t.decls: r += fmt(d.type)
        return r
    raise SystemExit('formato? %r' % t)
def junta(f):
    r = []
    for c, n in f:
        if r and r[-1][0] == c: r[-1][1] += n
        else: r.append([c, n])
    return ''.join(c + (str(n) if n > 1 else '') for c, n in r)
AVISO = {'CdlCB': 'fC', 'DslCB': 'fC', 'MemCB': 'fM', 'DslRCB': 'fr', 'SpuIRQCallbackProc': 'fv', 'SpuTransferCallbackProc': 'fv', 'SpuStCallbackProc': 'ft', 'SndTickCallback': 'fv'}
USO = {}
def tipo(d, dentro):
    """codigo de um argumento (dentro) ou do retorno"""
    t = d.type if isinstance(d, (c_ast.Decl, c_ast.Typename)) else d
    if isinstance(t, c_ast.TypeDecl) and isinstance(t.type, c_ast.IdentifierType):
        n = t.type.names[0]
        if n in AVISO: return AVISO[n]
        if n == 'void': return 'v'
    r = cru(t)
    if isinstance(r, c_ast.PtrDecl):
        if isinstance(cru(r.type), c_ast.FuncDecl) or isinstance(r.type, c_ast.FuncDecl): return 'fv'
        a = r.type; const = 'const' in (getattr(a, 'quals', None) or []); q = cru(a)
        if isinstance(q, c_ast.IdentifierType) and q.names == ['void']: return 'i'
        nome = a.type.names[-1] if isinstance(a, c_ast.TypeDecl) and isinstance(a.type, c_ast.IdentifierType) else a.type.name if isinstance(a, c_ast.TypeDecl) and isinstance(a.type, c_ast.Struct) else None
        if isinstance(q, c_ast.IdentifierType) and q.names == ['char']: return 'z' if dentro else 'z'
        if isinstance(q, c_ast.PtrDecl): return 'x:w'
        if isinstance(q, c_ast.Struct): USO[nome] = junta(fmt(a)); return ('e:' if const else 'x:' if dentro else 's:') + nome
        return ('e:' if const else 'x:' if dentro else 's:') + junta(fmt(a))
    return 'i'
# o que o cabecalho nao diz: tamanhos, sentido e nomes diferentes
R8 = 'o:b8'; CTL = 'i e:b4 ' + R8
MAO = {
 'bu_read': 'i i O:a2 i', 'bu_write': 'i i E:a2 i', 'bu_nextfile': '=0 x:DIRENTRY', 'bu_firstfile': '=1 z o:DIRENTRY', '_card_write': 'i i i E:128', '_card_read': 'i i i O:128', 'OpenEvent': 'i i i i fV',
 'PAD_init': 'i i i', 'CdMix': 'i e:b4', 'CdIntToPos': '=1 i o:b4', 'CdSearchFile': '=0 o:CdlFILE z', 'CdControl': 'i ' + CTL, 'CdControlB': 'i ' + CTL, 'CdControlF': 'i i e:b4', 'CdSync': 'i i ' + R8, 'CdRead': 'i i O:a0*2048 i',
 'CdReadSync': 'i i ' + R8, 'CdReady': 'i i ' + R8, 'CdGetSector': 'i O:a1*4 i', 'CdGetSector2': 'i O:a1*4 i', 'CdPlay': 'i i e:w16 i', 'CdGetToc': 'i o:b8', 'CdReadExec': 'i z', 'CdReadCallback': 'fc fc', 'CdLastPos': 's:b4', 'CdDataCallback': 'i fv',
 'def_cbsync': 'v i ' + R8, 'def_cbready': 'v i ' + R8, 'def_cbread': 'v i ' + R8, 'DsCommand': 'i i e:b4 fC i', 'DsPacket': 'i i e:b4 i fC i', 'DsControl': 'i ' + CTL, 'DsControlB': 'i ' + CTL, 'DsControlF': 'i i e:b4', 'DsSync': 'i i ' + R8, 'DsReady': 'i ' + R8,
 'DsLastPos': '=0 o:b4', 'DsGetSector': 'i O:a1*4 i', 'DsGetSector2': 'i O:a1*4 i', 'DsMix': 'i e:b4', 'DsRead': 'i e:b4 i O:a1*2048 i', 'DsReadSync': 'i ' + R8, 'DsRead2': 'i e:b4 i', 'DsSearchFile': '=0 o:CdlFILE z', 'DsIntToPos': '=1 i o:b4', 'DsPosToInt': 'i e:b4',
 'CdPosToInt': 'i e:b4', 'DsReadCallback': 'fc fc', 'DsGetToc': 'i o:b8', 'DsPlay': 'i i e:w16 i', 'DsReadExec': 'i z', 'DsDataCallback': 'fv fv', 'StGetBackloc': 'i o:b4',
 'SpuRead': 'i O:a1 i', 'SpuWrite': 'i E:a1 i', 'SpuWritePartly': 'i E:a1 i', 'SpuRGetAllKeysStatus': 'v i i O:a1-a0+1', 'SpuGetAllKeysStatus': 'v O:24', 'SpuLSetVoiceAttr': 'v i e:SpuLVoiceAttr*a0', 'SpuInitMalloc': 'i i i', 'SpuStInit': 'i i', 'SpuReadDecodedData': 'i o:SpuDecodeData i',
 'SsVabOpenHead': 'i E:pt_vh(a0) i', 'SsVabOpenHeadSticky': 'i E:pt_vh(a0) i i', 'SsVabFakeHead': 'i E:pt_vh(a0) i i', 'SsVabTransBody': 'i E:pt_vb(a1,0x7FFFFFFF) i', 'SsVabTransBodyPartly': 'i E:pt_vb(a2,a1) i i', 'SsVabTransfer': 'i E:pt_vh(a0) E:pt_vbh(a0) i i', 'SsVabOpen': 'i E:pt_vh(a0)+pt_vbh(a0) i', 'SsSetTableSize': 'v i i i',
 'SsUtGetVabHdr': 'i i o:VabHdr', 'SsUtSetVabHdr': 'i i e:VabHdr', 'SsUtGetProgAtr': 'i i i o:ProgAtr', 'SsUtSetProgAtr': 'i i i e:ProgAtr', 'SsUtGetVagAtr': 'i i i i o:VagAtr', 'SsUtSetVagAtr': 'i i i i e:VagAtr', 'SsSetMarkCallback': 'v i i fm',
 'DecDCTGetEnv': '=0 o:DECDCTENV', 'DecDCTPutEnv': '=0 e:DECDCTENV', 'DecDCTvlcBuild': 'v i', 'DecDCTBufSize': 'i E:8', 'MemCardReadData': 'i O:a2 i i', 'MemCardWriteData': 'i E:a2 i i', 'MemCardReadFile': 'i i z O:a4 i i', 'MemCardWriteFile': 'i i z E:a4 i i', 'MemCardGetDirentry': 'i i z o:DIRENTRY*a5 x:w i i',
 'McGuiSave': 'i i', 'McGuiLoad': 'i i', 'McGuiSetExternalFont': 'i i i'}
ESPECIAL = set('InterruptCallback GetIntrMask SetIntrMask EnterCriticalSection ExitCriticalSection SwEnterCriticalSection SwExitCriticalSection DecDCTout OpenTh CloseTh ChangeTh GetGp GetSp SetSp LoadTest Load Exec LoadExec InitHeap PadInitDirect InitPAD InitTAP PadInitMtap InitGUN PadInitGun PadSetAct VSync VSyncCallback VSyncCallbacks StSetRing StSetStream StGetNext StFreeRing SsSeqOpen SsSepOpen SsSeqOpenJ SsSepOpenJ SsSeqClose SsSepClose SsSeqPlayPtoP SsGetCurrentPoint SsSetCurrentPoint DecDCTvlc DecDCTvlc2 DecDCTin CdReadFile DsReadFile EncSPU EncSPU2 GetConf DMACallback SystemError'.split())
FORA = set('bios64_passo pad64_passo cd64_passo ds64_passo cd64_volume CdFlush_ tap64_passo'.split()) | {n for n in ()}
NOME = {'bu_open': 'open', 'bu_lseek': 'lseek', 'bu_read': 'read', 'bu_write': 'write', 'bu_close': 'close', 'bu_erase': 'erase', 'bu_format': 'format', 'bu_nextfile': 'nextfile', 'bu_firstfile': 'firstfile', 'bu_rename': 'rename', 'bu_ioctl': 'ioctl', 'ps1_csin': 'csin', 'ps1_ccos': 'ccos', 'ps1_catan': 'catan'}
SO_BIOS = set(NOME[n] for n in NOME if n.startswith('bu_')) | {'undelete', 'Exception', 'Load', 'Exec'}
# desenho: escritas a mao em ponte64.c, sobre a tela64
TELA = 'ResetGraph SetGraphDebug SetGraphReverse SetGraphQueue GetGraphType GetGraphDebug SetDispMask DrawSync DrawSyncCallback ClearImage ClearImage2 LoadImage LoadImage2 StoreImage StoreImage2 MoveImage MoveImage2 ClearOTag ClearOTagR DrawPrim DrawOTag DrawOTag2 DrawOTagIO DrawOTagEnv PutDrawEnv PutDispEnv GetDrawEnv GetDrawEnv2 GetDispEnv GetODE IsIdleGPU BreakDraw ContinueDraw SetDrawEnv SetDrawArea'.split()
# o mesmo pedido com outro nome: enganos de grafia da propria Sony, versoes antigas e variantes
APELIDO = {'DesablePAD': 'DisablePAD', 'DesableTAP': 'DisableTAP', 'DesableGUN': 'PadRemoveGun', 'StartGun': 'StartGUN', 'StopGun': 'StopGUN', 'SelectGun': 'SelectGUN', 'DsIntstr': 'DsInstr', 'McxFlushAcs': 'McxFlashAcs', 'McxGetApr': 'McxGetApl', 'McxExecApr': 'McxExecApl',
 'SpuReadDecodeData': 'SpuReadDecodedData', 'InitCARD2': 'InitCARD', 'StartCARD2': 'StartCARD', 'StopCARD2': 'StopCARD', 'InitPAD2': 'InitPAD', 'StartPAD2': 'StartPAD', 'StopPAD2': 'StopPAD', 'PAD_init2': 'PAD_init', 'erase2': 'erase', 'delete': 'erase', 'firstfile2': 'firstfile', 'SsVabOpenHeadWithMode': 'SsVabOpenHead', 'StCdInterrupt2': 'StCdInterrupt',
 '_SpuInit': 'SpuInit', '_SsInit': 'SsInit', '_SpuRGetAllKeysStatus': 'SpuRGetAllKeysStatus'}
L, visto = [], set(); quem = subprocess.run(['true']); gte = set(re.findall(r'\b(\w+)\s*\(', open(K + '/gte/psyq_gte.h').read()))
for e in arv.ext:
    d = e.decl if isinstance(e, c_ast.FuncDef) else e
    if not isinstance(d, c_ast.Decl) or not isinstance(d.type, c_ast.FuncDecl): continue
    n = d.name; f = NOME.get(n, n)
    if n in visto or n in FORA or n.startswith('gte64_'): continue
    visto.add(n); classe = 'B' if f in SO_BIOS else 'P' if n in gte or n.startswith('ps1_') else 'A'
    if n in ESPECIAL: L.append((classe, f, '!', '')); continue
    if n in MAO: s = MAO[n]
    else:
        A = [] if not d.type.args else [tipo(p, True) for p in d.type.args.params if not isinstance(p, c_ast.EllipsisParam)]
        s = ' '.join([tipo(d.type.type, False)] + [a for a in A if a != 'v'])
    if s.startswith('s:') and classe == 'P': 
        k = [i for i, a in enumerate(s.split()[1:]) if a[0] in 'xo' and a[1:] == s.split()[0][1:]]
        if k: s = '=%d %s' % (k[-1], s.split(' ', 1)[1])
    L.append((classe, f, n, s))
L += [('A', n, '!', '') for n in TELA]
for a, n in APELIDO.items():
    q = [x for x in L if x[1] == n]
    if not q: sys.exit('apelido sem dono: ' + a)
    if not any(x[1] == a for x in L): L.append((q[0][0], a, '!' + n if q[0][2] == '!' else q[0][2], q[0][3]))
for m in re.findall(r'[eox]:(\w+)', ' '.join(x[3] for x in L)):
    if m not in USO and not re.fullmatch(r'([bhw]\d*)+', m): USO[m] = junta(fmt(TD[m]))
with open(K + '/ponte/tabela.txt', 'w') as o:
    o.write('# gerado por gera_tabela.py; o formato esta explicado la\n')
    for n in sorted(USO): o.write('T %s %s\n' % (n, USO[n]))
    for x in L: o.write(' '.join(x).rstrip() + '\n')
print(len(L), 'funcoes,', len(USO), 'estruturas')
