"""ponte: liga o jogo traduzido aos modulos do kit. Usado por translate.py quando o JSON tem "ponte".

reconhece()  acha sozinho as chamadas da BIOS (e duas da biblioteca) dentro do codigo (nao precisa de nome nenhum)
simbolos()   le os nomes das funcoes: symbol_addrs.txt (nome = 0x80012345;), saida de nm, mapa "endereco nome" ou .elf ja passado por nm
gera()       escreve ponte_nat.c: uma funcao de ligacao para cada nativa que o jogo usa, com os dados trocados campo a campo"""
import re, struct
from pathlib import Path
AQUI = Path(__file__).resolve().parent
_A = {0x00: 'open', 0x01: 'lseek', 0x02: 'read', 0x03: 'write', 0x04: 'close', 0x05: 'ioctl', 0x06: 'exit', 0x09: 'putc', 0x0C: 'strtol', 0x0D: 'strtol', 0x0E: 'abs', 0x0F: 'abs', 0x10: 'atoi', 0x11: 'atoi', 0x13: '*setjmp', 0x14: '*longjmp', 0x15: 'strcat', 0x16: 'strncat', 0x17: 'strcmp', 0x18: 'strncmp',
      0x19: 'strcpy', 0x1A: 'strncpy', 0x1B: 'strlen', 0x1C: 'strchr', 0x1D: 'strrchr', 0x1E: 'strchr', 0x1F: 'strrchr', 0x20: 'strpbrk', 0x21: 'strspn', 0x22: 'strcspn', 0x23: 'strtok', 0x24: 'strstr', 0x25: 'toupper', 0x26: 'tolower', 0x27: 'bcopy', 0x28: 'bzero', 0x29: 'bcmp',
      0x2A: 'memcpy', 0x2B: 'memset', 0x2C: 'memmove', 0x2D: 'memcmp', 0x2E: 'memchr', 0x2F: 'rand', 0x30: 'srand', 0x31: 'qsort', 0x33: 'malloc', 0x34: 'free', 0x37: 'calloc', 0x38: 'realloc', 0x39: 'InitHeap', 0x3C: 'putchar', 0x3E: 'puts', 0x3F: 'printf', 0x41: 'LoadTest', 0x42: 'Load', 0x43: 'Exec',
      0x44: 'FlushCache', 0x49: 'GPU_cw', 0x70: '_bu_init', 0x71: '_96_init', 0x72: '_96_remove', 0x9C: 'SetConf', 0x9D: 'GetConf', 0x9F: 'SetMem', 0xA0: '_boot', 0xA1: 'SystemError', 0xAB: '_card_info', 0xAC: '_card_load', 0xAD: '_card_auto'}
_B = {0x02: 'SetRCnt', 0x03: 'GetRCnt', 0x04: 'StartRCnt', 0x05: 'StopRCnt', 0x06: 'ResetRCnt', 0x07: 'DeliverEvent', 0x08: 'OpenEvent', 0x09: 'CloseEvent', 0x0A: 'WaitEvent', 0x0B: 'TestEvent', 0x0C: 'EnableEvent', 0x0D: 'DisableEvent', 0x0E: 'OpenTh', 0x0F: 'CloseTh', 0x10: 'ChangeTh', 0x12: 'InitPAD', 0x13: 'StartPAD',
      0x14: 'StopPAD', 0x15: 'PAD_init', 0x16: 'PAD_dr', 0x17: 'ReturnFromException', 0x18: 'ResetEntryInt', 0x19: 'HookEntryInt', 0x20: 'UnDeliverEvent', 0x32: 'open', 0x33: 'lseek', 0x34: 'read', 0x35: 'write', 0x36: 'close', 0x37: 'ioctl', 0x38: 'exit', 0x3B: 'putc', 0x3D: 'putchar', 0x3F: 'puts', 0x41: 'format', 0x42: 'firstfile',
      0x43: 'nextfile', 0x44: 'rename', 0x45: 'erase', 0x46: 'undelete', 0x4A: 'InitCARD', 0x4B: 'StartCARD', 0x4C: 'StopCARD', 0x4E: '_card_write', 0x4F: '_card_read', 0x50: '_new_card', 0x51: 'Krom2RawAdd', 0x53: 'Krom2RawAdd2', 0x54: '_get_errno', 0x55: '_get_error', 0x56: 'GetC0Table', 0x57: 'GetB0Table', 0x58: '_card_chan',
      0x5B: 'ChangeClearPAD', 0x5C: '_card_status', 0x5D: '_card_wait'}
_C = {0x02: 'SysEnqIntRP', 0x03: 'SysDeqIntRP', 0x0A: 'ChangeClearRCnt'}
SYS = {1: 'EnterCriticalSection', 2: 'ExitCriticalSection'}
# escritas em ponte64.c so para a BIOS: textos, memoria e o que ela tem a mais
MAO = {v for t in (_A, _B, _C) for v in t.values() if v[0] != '*'}

def tabela():
    F, T = {}, {}
    for l in (AQUI / 'tabela.txt').read_text().splitlines():
        p = l.split()
        if not p or p[0] == '#': continue
        if p[0] == 'T': T[p[1]] = p[2]
        else: F[p[1]] = (p[0], p[2], p[3:])
    return F, T

def reconhece(d, base):
    """{endereco: nome} das chamadas da BIOS: li $t2,0xA0|0xB0|0xC0; jr $t2; li $t1,N  (em qualquer ordem) e li $a0,N; syscall; jr $ra"""
    W = struct.unpack('<%dI' % (len(d) // 4), d[:len(d) & ~3]); R = {}; fora = {}
    def li(w): return (w >> 16 & 31, w & 0xFFFF) if w >> 26 in (9, 13) and w >> 21 & 31 == 0 else None
    for k, w in enumerate(W):
        if w >> 26 == 0 and w & 0x1FFFFF == 8 and w != 0x03E00008 and k:
            r = w >> 21 & 31; perto = [li(W[j]) for j in range(max(0, k - 2), min(len(W), k + 2)) if j != k]; v = [x for x in perto if x]
            alvo = [x[1] for x in v if x[0] == r and x[1] in (0xA0, 0xB0, 0xC0)]; n = [x[1] for x in v if x[0] == 9 and r != 9]
            if alvo and n:
                ini = k - 1 if li(W[k - 1]) and li(W[k - 1])[0] == r else k - 2; nome = {0xA0: _A, 0xB0: _B, 0xC0: _C}[alvo[0]].get(n[0])
                if nome: R[base + ini * 4] = nome
                else: fora[base + ini * 4] = 'BIOS %02X:%02X' % (alvo[0], n[0])
        if w >> 26 == 0 and w & 63 == 12 and k and li(W[k - 1]) and li(W[k - 1])[0] == 4 and k + 1 < len(W) and W[k + 1] == 0x03E00008:
            nome = SYS.get(li(W[k - 1])[1])
            if nome: R[base + (k - 1) * 4] = nome
    # duas da biblioteca que o tradutor nunca aceita e que tem sempre a mesma cara: InitGeom (liga o GTE pelo COP0) e GetGp
    for k in range(len(W) - 4):
        if W[k] == 0x40026000 and W[k + 1] == 0x3C034000 and W[k + 3] == 0x40826000:
            ini = next((j for j in range(k, max(-1, k - 12), -1) if W[j] >> 16 == 0x3C01 and W[j + 1] >> 16 == 0xAC3F), None)
            if ini is not None: R[base + ini * 4] = 'InitGeom'
        if W[k] == 0x03E00008 and W[k + 1] in (0x03801021, 0x03801025): R[base + k * 4] = 'GetGp'
    return R, fora

def simbolos(p):
    S = {}
    for l in Path(p).read_text(errors='replace').splitlines():
        l = l.split('//')[0].strip(); m = re.match(r'([\w.$]+)\s*=\s*(0x[0-9A-Fa-f]+)', l) or re.match(r'(?:0x)?([0-9A-Fa-f]{8,16})\s+(?:[A-Za-z]\s+)?([\w.$]+)\s*$', l)
        if not m: continue
        a, b = m.groups(); n, e = (a, b) if b[:2] == '0x' else (b, a)
        try: S.setdefault(n, int(e, 16) & 0xFFFFFFFF)
        except ValueError: pass
    return S

def abre(f):
    """'h2w3' -> 'hhwww'"""
    return ''.join(c * int(n or 1) for c, n in re.findall(r'([bhw])(\d*)', f))
ALIN = {'b': 1, 'h': 2, 'w': 4}
def tam(f):
    o = 0; m = 1
    for c in f: a = ALIN[c]; m = max(m, a); o = (o + a - 1 & -a) + a
    return o + m - 1 & -m

def liga(nome, F, T):
    """texto da funcao de ligacao pt_NOME; None se ela e escrita a mao em ponte64.c"""
    c, host, s = F[nome]
    if host[0] == '!': return None if host == '!' else 'extern void pt_%s(Ps1Cpu *c); void pt_%s(Ps1Cpu *c) { pt_%s(c); }' % (host[1:], nome, host[1:])
    ret, args = s[0], s[1:]; pre, pos, cha = [], [], []; val = lambda n: re.sub(r'\ba(\d)\b', r'(int)a[\1]', n)
    for k, a in enumerate(args):
        if a == 'i': cha.append('(TIPO)a[%d]' % k)
        elif a == 'z': pre.append('char t%d[128]; const char *p%d = pt_texto(a[%d], t%d, sizeof t%d);' % (k, k, k, k, k)); cha.append('(void *)p%d' % k)
        elif a[0] == 'f': cha.append("(void *)pt_volta('%s', a[%d])" % (a[1], k))
        elif a[0] in 'EO':
            pre.append("PtCru c%d; void *p%d = pt_cru(&c%d, a[%d], %s);" % (k, k, k, k, val(a[2:]))); cha.append('p%d' % k); pos.append('pt_cru_fim(&c%d, %d);' % (k, a[0] == 'O'))
        else:
            q, n = (a[2:].split('*') + ['1'])[:2]; f = abre(T.get(q, q)); z = tam(f)
            pre.append('PT_ESTR(%d, %d, %s)' % (k, z, val(n)))
            if a[0] != 'o': pre.append('if (p%d) pt_traz(p%d, a[%d], "%s", %d, n%d);' % (k, k, k, f, z, k))
            if a[0] == 'x': pre.append('PT_GUARDA(%d, %d)' % (k, z)); pos.append('if (p%d && memcmp(p%d, g%d, %d * n%d)) pt_leva(a[%d], p%d, "%s", %d, n%d);' % (k, k, k, z, k, k, k, f, z, k))
            if a[0] == 'o': pos.append('if (p%d) pt_leva(a[%d], p%d, "%s", %d, n%d);' % (k, k, k, f, z, k))
            cha.append('(void *)p%d' % k)
    ch = '%s(%s)' % (host, ', '.join(x.replace('(TIPO)', '') for x in cha))
    if ret == 'v': corpo, fim = ch + ';', 'pt_sai(c, 0, false);'
    elif ret[0] == '=': corpo, fim = 'uint32_t r = %s ? a[%s] : 0;' % (ch, ret[1:]), 'pt_sai(c, r, true);'
    elif ret == 'z': corpo, fim = 'uint32_t r = pt_devolve_texto(%s);' % ch, 'pt_sai(c, r, true);'
    elif ret[0] == 'f': corpo, fim = "uint32_t r = pt_quem('%s', (void *)%s);" % (ret[1], ch), 'pt_sai(c, r, true);'
    elif ret[0] == 's': f = abre(T.get(ret[2:], ret[2:])); corpo, fim = 'uint32_t r = pt_devolve(%s, "%s", %d);' % (ch, f, tam(f)), 'pt_sai(c, r, true);'
    else: corpo, fim = 'uint32_t r = (uint32_t)%s;' % ch, 'pt_sai(c, r, true);'
    return 'void pt_%s(Ps1Cpu *c) { uint32_t a[%d]; pt_entra(c, a, %d); %s %s %s %s }' % (nome, max(len(args), 1), len(args), ' '.join(pre), corpo, ' '.join(pos), fim)

def assina(k, fichas):
    """palavras de codigo que dizem qual modulo esta na memoria: algumas espalhadas e, para cada modulo que carrega no mesmo lugar, duas que so este tem"""
    nome, res, tab, orig, cod = fichas[k]; ini = {a for a, _ in tab}; L = sorted(a for a in cod if a not in ini); E = {}
    for i in range(4):
        if L: a = L[(len(L) - 1) * i // 3]; E[a] = cod[a]
    for j, (_, r, _, _, outro) in enumerate(fichas):
        if j != k and not r:
            dif = [a for a in L if a in outro and outro[a] != cod[a]]
            for a in dif[:1] + dif[len(dif) // 2:][:1]: E[a] = cod[a]
    return sorted(E.items())

def direto(txt):
    """troca pt_traz/pt_leva com formato fixo por codigo direto, campo a campo (o caminho geral fica para endereco desalinhado)"""
    F = {}
    def um(m):
        k = (m[1], m[2], int(m[3])); return '%s_%d(' % (m[1], F.setdefault(k, len(F)))
    def troca(m):
        i = F.setdefault((m[1], m[4], int(m[5])), len(F)); return 'dt_%s%d(%s, %s, %s)' % (m[1], i, m[2], m[3], m[6])
    txt = re.sub(r'pt_(traz|leva)\(([^,()]+(?:\[\d+\])?), ([^,()]+(?:\[\d+\])?), "([bhw]+)", (\d+), ([^()]+?)\)', troca, txt); S = []
    for (q, f, tam), i in F.items():
        p = 0; C = []; k = 0
        while k < len(f):
            if f[k] == 'w':
                p = (p + 3) & ~3; C.append('*(uint32_t *)(o + %d) = ps1_r32(a + %d);' % (p, p) if q == 'traz' else 'ps1_w32(a + %d, *(const uint32_t *)(o + %d));' % (p, p)); p += 4; k += 1
            elif f[k] == 'h':
                p = (p + 1) & ~1
                if not p & 3 and f[k:k + 2] == 'hh': C.append('w = ps1_r32(a + %d); *(uint32_t *)(o + %d) = w << 16 | w >> 16;' % (p, p) if q == 'traz' else 'w = *(const uint32_t *)(o + %d); ps1_w32(a + %d, w << 16 | w >> 16);' % (p, p)); p += 4; k += 2
                else: C.append('*(uint16_t *)(o + %d) = ps1_r16(a + %d);' % (p, p) if q == 'traz' else 'ps1_w16(a + %d, *(const uint16_t *)(o + %d));' % (p, p)); p += 2; k += 1
            else: C.append('o[%d] = ps1_r8(a + %d);' % (p, p) if q == 'traz' else 'ps1_w8(a + %d, o[%d]);' % (p, p)); p += 1; k += 1
        cab = 'void *d, uint32_t a, int n' if q == 'traz' else 'uint32_t a, const void *d, int n'; arg = 'd, a' if q == 'traz' else 'a, d'
        S.append('static void dt_%s%d(%s) { if (__builtin_expect(a & 3 || (uintptr_t)d & 3, 0)) { pt_%s(%s, "%s", %d, n); return; } %suint8_t *o = d; uint32_t w; (void)w; for (; n > 0; n--, o += %d, a += %d) { %s } }' % (q, i, cab, q, arg, f, tam, '' if q == 'traz' else 'const ', tam, tam, ' '.join(C)))
    return '\n'.join(S), txt
def contador(d, base, nomes):
    """a libetc conta as telas numa variavel dela, e ha jogo que a le direto em vez de chamar VSync(-1). A rotina da interrupcao comeca carregando essa variavel: lui r,hi / lw r,lo(r)"""
    R = set()
    for t, n in nomes.items():
        if n in ('trapIntrVSync', 'v_wait') and base <= t < base + len(d) - 32:
            alto = {}
            for w in struct.unpack_from('<8I', d, t - base):
                if w >> 26 == 15: alto[w >> 16 & 31] = (w & 0xFFFF) << 16
                elif w >> 26 == 0x23 and w >> 21 & 31 in alto: R.add(alto[w >> 21 & 31] + ((w & 0xFFFF ^ 0x8000) - 0x8000) & 0xFFFFFFFF); break
    return R

def gera(usadas, imgs, cfg):
    """ponte_nat.c. imgs: (nome, residente, tabela [(endereco)], palavras originais)"""
    F, T = tabela(); S = ['/* gerado por translate.py (ponte) */', '#include "ponte64_nat.h"']
    for n in sorted(set(usadas)):
        t = liga(n, F, T) if n in F else None
        if t: S.append(t)
    a, b = direto('\n'.join(S[2:])); S = S[:2] + [a, b]
    M = []; sem = []      # sem: sempre presente e sem assinatura, ligada ja na partida
    for k, (nome, res, tab, orig, _) in enumerate(imgs):
        if res: S.append('extern const uint32_t ps1aot_%s[];' % nome)
        S.append('static const uint32_t o_%s[] = { %s };' % (nome, ', '.join('0x%08x' % x for x in orig))); ass = assina(k, imgs)
        S.append('static const uint32_t s_%s[] = { %s };' % (nome, ', '.join('0x%08x, 0x%08x' % x for x in ass))); M.append('{ "%s", o_%s, s_%s, %d, %d%s }' % (nome, nome, nome, len(orig), len(ass), ', ps1aot_%s, (uint8_t *)ps1aot_%s, 0, true' % (nome, nome) if res else ''))
        if res and not ass: sem.append(nome)
    S.append('PtModulo ponte_modulos[] = { %s };' % ', '.join(M + ['{ 0 }']))
    S.append('const uint32_t *const ponte_residentes[] = { %s };' % ', '.join(['ps1aot_%s' % n for n in sem] + ['0']))
    S.append('const char ponte_exe[] = "%s"; const uint32_t ponte_entrada = 0x%08x, ponte_pilha = 0x%08x;' % (cfg.get('exe', ''), cfg.get('entrada', 0), cfg.get('pilha', 0x801FFF00)))
    r = cfg.get('ritmo') or {}; S.append('const int ponte_ritmo = %d, ponte_seguidos = %d;' % (r.get('telas_por_quadro', 2) if r.get('desenho') else 0, r.get('seguidos', 4)))
    S.append('const uint32_t ponte_contador[] = { %s };' % ', '.join(['0x%08x' % x for x in sorted(cfg.get('contador', []))] + ['0']))
    return '\n'.join(S) + '\n'
