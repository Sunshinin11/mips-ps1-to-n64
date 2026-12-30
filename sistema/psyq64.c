/* psyq64: os nomes que o jogo de PS1 chama (libcd, libpad/libetc e memory card) por cima de disco64, controle64 e cartao64.
 * Compile so o que o seu jogo usa: -DSEM_CD, -DSEM_PAD, -DSEM_BU tiram cada parte. Os tipos sao os do PS1, sem depender do cabecalho do jogo. */
#include <libdragon.h>
#include <string.h>
#include <stdlib.h>
#include "disco64.h"
#include "controle64.h"
#include "cartao64.h"

#ifndef SEM_CD
/* ---- libcd: so dados. Tudo termina na hora; musica e video tocam pelos arquivos convertidos (CdControl com CdlPlay cai em cd64_toca) */
typedef struct { uint8_t minute, second, sector, track; } CdlLOC;
typedef struct { CdlLOC pos; uint32_t size; char name[16]; } CdlFILE;
typedef void (*CdlCB)(uint8_t, uint8_t *);
enum { Setloc = 2, Play = 3, ReadN = 6, Stop = 8, Pause = 9, Setfilter = 13, Setmode = 14, GetlocL = 16, GetlocP = 17, ReadS = 27 };
__attribute__((weak)) void cd64_toca(int lba, int arquivo, int canal) {}        /* o jogo pediu musica/fala deste setor; -1 = pare */
__attribute__((weak)) int cd64_setor(void) { return -1; }                         /* em que setor a musica esta; -1 = nao toca */
static int s_vid = -1, s_com; static int s_lba, s_arq, s_can; static bool s_lendo, s_partiu; static uint32_t s_prox; static uint8_t s_modo; static CdlCB s_cs, s_cr, s_cl;
static int bcd(int v) { return (v >> 4) * 10 + (v & 15); }
static int pbcd(int v) { return (v / 10) << 4 | v % 10; }
int CdPosToInt(const CdlLOC *p) { return (bcd(p->minute) * 60 + bcd(p->second)) * 75 + bcd(p->sector) - 150; }
CdlLOC *CdIntToPos(int i, CdlLOC *p) { i += 150; p->minute = pbcd(i / 4500); p->second = pbcd(i / 75 % 60); p->sector = pbcd(i % 75); return p; }
int CdInit(void) { return 1; }
int CdReset(int m) { s_lendo = false; return 1; }
int CdSetDebug(int l) { return 0; }
int CdMode(void) { return s_modo; }
int CdStatus(void) { return s_lendo ? 0x22 : 2; }
int CdDiskReady(int m) { return 2; }
int CdFlush(void) { return 1; }
CdlFILE *CdSearchFile(CdlFILE *f, const char *nome) {
    const DiscoArq *a = disco_acha(nome); if (!a) return NULL;
    CdIntToPos(a->lba, &f->pos); f->size = a->tam; const char *n = strrchr(a->nome, '/'); snprintf(f->name, sizeof f->name, "%.13s;1", n ? n + 1 : a->nome); return f;
}
int CdControl(uint8_t c, const uint8_t *p, uint8_t *r) {
    s_com = c; if (c == Play || c == ReadN || c == ReadS || c == Stop || c == Pause) s_vid = -1;
    if (p && (c == Play || c == 0x15 || c == 0x16)) s_lba = CdPosToInt((const CdlLOC *)p);      /* CdlPlay, CdlSeekL e CdlSeekP com posicao: a libcd manda o CdlSetloc antes */
    switch (c) {
    case Setloc: if (p) s_lba = CdPosToInt((const CdlLOC *)p); break;
    case Setmode: if (p) s_modo = *p; break;
    case Setfilter: if (p) { s_arq = p[0]; s_can = p[1]; } break;
    case Play: cd64_toca(s_lba, -1, 0); break;
    case ReadN: case ReadS: if (p) s_lba = CdPosToInt((const CdlLOC *)p); if (s_modo & 0x40) { s_lendo = false; s_vid = s_lba; cd64_toca(s_lba, s_modo & 8 ? s_arq : -1, s_modo & 8 ? s_can : -1); } else { s_lendo = s_partiu = true; } break;
    case Stop: case Pause: if (!s_lendo) cd64_toca(-1, 0, 0); s_lendo = false; break;
    case GetlocL: case GetlocP: if (r) { int l = cd64_setor(); memset(r, 0, 8); CdIntToPos(l >= 0 ? l : s_lba, (CdlLOC *)(r + (c == GetlocP ? 5 : 0))); } break;
    }
    if (r && c != GetlocL && c != GetlocP) r[0] = CdStatus();
    if (s_cs) s_cs(2, r);
    return 1;
}
int CdControlB(uint8_t c, const uint8_t *p, uint8_t *r) { return CdControl(c, p, r); }
int CdControlF(uint8_t c, const uint8_t *p) { return CdControl(c, p, NULL); }
int CdSync(int m, uint8_t *r) { if (r) r[0] = CdStatus(); return 2; }           /* CdlComplete */
int CdRead(int n, void *d, int modo) { disco_setores(s_lba, n, d); s_lba += n; if (s_cl) s_cl(2, NULL); return 1; }
int CdReadSync(int m, uint8_t *r) { if (r) r[0] = 2; return 0; }
int CdRead2(int modo) { s_modo = modo; return CdControl(ReadS, NULL, NULL); }
/* leitura setor a setor: cada CdReady entrega o setor seguinte */
static uint8_t s_set[12 + 2048] __attribute__((aligned(16))); static int s_pos = sizeof s_set;
int CdReady(int m, uint8_t *r) { if (!s_lendo) return 0; CdlLOC l; memset(s_set, 0, 12); CdIntToPos(s_lba, &l); memcpy(s_set, &l, 3); s_set[3] = 2; s_set[6] = s_set[10] = 8; disco_setores(s_lba++, 1, s_set + 12); s_pos = s_modo & 0x20 ? 0 : 12;      /* modo de 2340 bytes: o cabecalho vem antes */ if (r) r[0] = CdStatus(); return 1; }     /* CdlDataReady */
/* aviso de que a transferencia do setor acabou (o do canal 3 do DMA): chega depois que o aviso de setor pronto volta, como no PS1 */
static void (*s_cd)(void); static bool s_chegou; static void dado(void) { if (s_chegou) { s_chegou = false; if (s_cd) s_cd(); } }
int CdGetSector(void *d, int pal) { int n = pal * 4; if (n > (int)sizeof s_set - s_pos) n = sizeof s_set - s_pos; memcpy(d, s_set + s_pos, n); s_pos += n; s_chegou = s_cd != NULL; return 1; }
int CdDataSync(int m) { return 0; }
CdlCB CdSyncCallback(CdlCB f) { CdlCB a = s_cs; s_cs = f; return a; }
CdlCB CdReadyCallback(CdlCB f) { CdlCB a = s_cr; s_cr = f; return a; }
CdlCB CdReadCallback(CdlCB f) { CdlCB a = s_cl; s_cl = f; return a; }
int cd64_video(void) { return s_vid; }
__attribute__((weak)) void cd64_volume(float e, float d) {}
int CdMix(const uint8_t *v) { cd64_volume(v[0] / 128.f, v[2] / 128.f); return 1; }
int CdLastCom(void) { return s_com; }
CdlLOC *CdLastPos(void) { static CdlLOC l; return CdIntToPos(s_lba, &l); }
int CdGetToc(CdlLOC *t) { CdIntToPos(0, &t[1]); CdIntToPos(74 * 60 * 75, &t[0]); return 1; }      /* so a faixa de dados: faixas de audio viram arquivos */
int CdGetDiskType(void) { return 2; }
int CdPlay(int m, int *t, int o) { static int s_f; if (m == 3) return s_f; if (m == 0) { cd64_toca(-1, 0, 0); return s_f = -1; } s_f = o; debugf("psyq64: CdPlay: faixa de audio %d; converta-a e toque com som_musica\n", t ? t[o] : -1); return 0; }
int CdReadFile(char *n, uint32_t *d, int nb) { CdlFILE f; if (!CdSearchFile(&f, n)) return 0; if (!nb || nb > (int)f.size) nb = f.size; CdControl(Setloc, (uint8_t *)&f.pos, NULL); CdRead((nb + 2047) / 2048, d, 0x80); return nb; }
struct EXEC *CdReadExec(char *n) { debugf("psyq64: CdReadExec(%s): codigo do PS1 nao roda aqui; compile o modulo junto com o port\n", n); return NULL; }
void CdReadBreak(void) { s_lendo = false; }
int CdGetSector2(void *d, int pal) { return CdGetSector(d, pal); }
void *CdDataCallback(void (*f)(void)) { s_cd = f; if (!f) s_chegou = false; return NULL; }
void def_cbsync(uint8_t i, uint8_t *r) {}
void def_cbready(uint8_t i, uint8_t *r) {}
void def_cbread(uint8_t i, uint8_t *r) {}
char *CdComstr(uint8_t c) { static char *n[] = { "CdlSync", "CdlNop", "CdlSetloc", "CdlPlay", "CdlForward", "CdlBackward", "CdlReadN", "CdlStandby", "CdlStop", "CdlPause", "CdlReset", "CdlMute", "CdlDemute", "CdlSetfilter", "CdlSetmode", "CdlGetparam", "CdlGetlocL", "CdlGetlocP", "?", "CdlGetTN", "CdlGetTD", "CdlSeekL", "CdlSeekP", "?", "?", "?", "?", "CdlReadS" }; return c < 28 ? n[c] : "none"; }
char *CdIntstr(uint8_t i) { static char *n[] = { "NoIntr", "DataReady", "Complete", "Acknowledge", "DataEnd", "DiskError" }; return n[i < 6 ? i : 0]; }
/* para jogos que leem dentro do CdReadyCallback: entrega ate n setores. Chame uma vez por quadro (150 setores/s no PS1 = 2 ou 3 por quadro; aqui pode ser mais) */
/* n setores de uma vez; n = 0: na velocidade do leitor do PS1, pelo relogio (75 por segundo, ou 150 com CdlModeSpeed). Ha jogo que conta com isso: se o filme chega antes da hora, o fim dele passa da conta */
void cd64_passo(int n) {
    uint8_t r[8]; dado(); if (n > 0) { while (n-- > 0 && s_lendo && s_cr) { CdReady(0, r); s_cr(1, r); dado(); } return; }
    for (int k = 0; k < 32 && s_lendo && s_cr; k++) {
        uint32_t t = TICKS_READ(), passo = TICKS_PER_SECOND / (s_modo & 0x80 ? 150 : 75); if (s_partiu) { s_partiu = false; s_prox = t + passo; }
        int32_t falta = TICKS_DISTANCE(t, s_prox); if (falta > 0) return; if (falta < -(int32_t)passo * 32) s_prox = t; s_prox += passo; CdReady(0, r); s_cr(1, r); dado();
    }
}
#endif

#ifndef SEM_PAD
/* ---- libetc e libpad */
static uint8_t *s_pb[2]; static const uint8_t *s_act[2]; static int s_an[2]; static uint8_t s_al[2][6] = { { 0, 1, 255, 255, 255, 255 }, { 0, 1, 255, 255, 255, 255 } }; static bool s_pon;
void PadInit(int m) { ctl_init(); }
uint32_t PadRead(int id) { return ctl_botoes(0) | (uint32_t)ctl_botoes(1) << 16; }
void PadStop(void) {}
void PadInitDirect(uint8_t *a, uint8_t *b) { s_pb[0] = a; s_pb[1] = b; ctl_init(); }
void InitPAD(uint8_t *a, int na, uint8_t *b, int nb) { PadInitDirect(a, b); }
__attribute__((weak)) void tap64_passo(void) {}
__attribute__((weak)) void tap64_liga(bool s) {}
void PadStartCom(void) { s_pon = true; tap64_liga(true); }
void PadStopCom(void) { s_pon = false; tap64_liga(false); }
int StartPAD(void) { s_pon = true; return 1; }
void StopPAD(void) { s_pon = false; }
int PadChkVsync(void) { return 1; }
void PadSetAct(int p, const uint8_t *d, int n) { p = p >> 4 & 1; s_act[p] = d; s_an[p] = n; }
int PadSetActAlign(int p, const uint8_t *d) { memcpy(s_al[p >> 4 & 1], d, 6); return 1; }
int PadSetMainMode(int p, int m, int trava) { return 1; }
int PadGetState(int p) { return s_pon && ctl_ligado(p >> 4 & 1) ? 6 : 0; }       /* PadStateStable */
int PadInfoMode(int p, int t, int i) { extern int psyq64_tipo(int); int k = psyq64_tipo(p >> 4 & 1); return t == 1 || t == 2 ? k : t == 4 ? i < 0 ? 1 : i ? 0 : k : 0; }
int PadInfoAct(int p, int a, int t) { return a < 0 ? 2 : t == 1 ? 1 : t == 4 ? 10 : a + 1; }
int psyq64_tipo(int p) { uint8_t b[8]; ctl_pacote(p, b); return b[0] ? 0 : b[1] >> 4; }
/* uma vez por quadro (o PS1 fazia isto na interrupcao da tela) */
void pad64_passo(void) {
    ctl_passo(); tap64_passo(); if (!s_pon) return;
    for (int i = 0; i < 2; i++) {
        uint8_t b[8]; int n = ctl_pacote(i, b); if (s_pb[i]) memcpy(s_pb[i], b, b[0] ? 2 : n);
        if (!s_act[i]) continue;
        int f = 0; for (int k = 0; k < s_an[i] && k < 6; k++) if (s_al[i][k] == 0) f |= s_act[i][k] & 1; else if (s_al[i][k] == 1) f |= s_act[i][k] > 96;
        ctl_vibra(i, f ? 100 : 0);                          /* o Rumble Pak so liga e desliga: motor pequeno, ou o grande acima de 3/8 */
    }
}
#endif

#ifndef SEM_BU
/* ---- memory card pelo caminho da BIOS: open("bu00:BASLUS-00067ABC", ...). Troque no jogo open por bu_open, read por bu_read e assim por diante.
 * O arquivo fica na memoria enquanto aberto e vai para o Controller Pak no fechamento. bu00 e o controle 1, bu10 o controle 2 */
#ifndef KIT_LIBAPI
typedef struct { char name[20]; int32_t attr, size; void *next; int32_t head; char system[4]; } DIRENTRY;
#endif
static struct { char nome[24]; uint8_t *d; int porta, tam, pos; bool usa, mudou; } B[4]; static CartaoSave s_ls[32]; static int s_ln, s_li;
int bu64_erro;                                              /* CARTAO_* da ultima operacao */
static int bu(const char *n, int *p) { if (strncmp(n, "bu", 2) || !n[2] || !n[3] || n[4] != ':') return -1; *p = n[2] == '1'; return 5; }
int bu_open(const char *n, int modo) {
    int p, k = bu(n, &p), i = 0; if (k < 0) return -1;
    while (i < 4 && B[i].usa) i++;
    if (i == 4) return -1;
    memset(&B[i], 0, sizeof B[i]); snprintf(B[i].nome, sizeof B[i].nome, "%.20s", n + k); B[i].porta = p;
    if (modo & 0x200) {                                     /* O_CREAT: os 16 bits de cima dizem quantos blocos de 8 KB */
        int e = cartao_estado(p); if (e) { bu64_erro = e; return -1; }
        B[i].tam = (modo >> 16 & 15) * 8192; if (!B[i].tam) B[i].tam = 8192;
        if (!(B[i].d = calloc(1, B[i].tam))) return -1;
        B[i].mudou = true;
    } else {
        int t = 15 * 8192; uint8_t *q = malloc(t); if (!q) return -1;
        t = cartao_le(p, B[i].nome, q, t); if (t < 0) { bu64_erro = t; free(q); return -1; }
        B[i].d = realloc(q, t); B[i].tam = t;
    }
    bu64_erro = 0; B[i].usa = true; return i + 64;
}
int bu_lseek(int f, int o, int m) { f -= 64; if (f < 0 || f > 3 || !B[f].usa) return -1; o += m == 1 ? B[f].pos : m == 2 ? B[f].tam : 0; return B[f].pos = o < 0 ? 0 : o > B[f].tam ? B[f].tam : o; }
int bu_read(int f, void *d, int n) { f -= 64; if (f < 0 || f > 3 || !B[f].usa) return -1; if (n > B[f].tam - B[f].pos) n = B[f].tam - B[f].pos; memcpy(d, B[f].d + B[f].pos, n); B[f].pos += n; return n; }
int bu_write(int f, const void *d, int n) { f -= 64; if (f < 0 || f > 3 || !B[f].usa) return -1; if (n > B[f].tam - B[f].pos) n = B[f].tam - B[f].pos; memcpy(B[f].d + B[f].pos, d, n); B[f].pos += n; B[f].mudou = true; return n; }
/* -1 se a gravacao falhou (bu64_erro diz por que): no PS1 o erro vinha no write; confira aqui */
int bu_close(int f) {
    int i = f - 64, r = 0; if (i < 0 || i > 3 || !B[i].usa) return -1;
    if (B[i].mudou) bu64_erro = r = cartao_grava(B[i].porta, B[i].nome, B[i].d, B[i].tam);
    free(B[i].d); B[i].usa = false; return r ? -1 : f;
}
int bu_erase(const char *n) { int p, k = bu(n, &p); return k >= 0 && !(bu64_erro = cartao_apaga(p, n + k)); }
int bu_format(const char *n) { int p; return bu(n, &p) >= 0 && !(bu64_erro = cartao_formata(p)); }
int bu_ioctl(int f, int c, int a) { return -1; }
int bu_rename(const char *a, const char *b) {      /* le, grava com o nome novo e so entao apaga o antigo */
    int p, q, k = bu(a, &p), l = bu(b, &q); if (k < 0 || l < 0) return 0; int t = 15 * 8192; uint8_t *d = malloc(t); if (!d) return 0;
    t = cartao_le(p, a + k, d, t); int r = t < 0 ? t : cartao_grava(q, b + l, d, t); free(d); if (!r) r = cartao_apaga(p, a + k); bu64_erro = r; return !r;
}
static bool combina(const char *p, const char *s) { for (; *p; p++, s++) { if (*p == '*') return true; if (!*s || (*p != '?' && *p != *s)) return false; } return !*s; }
static char s_pd[24];
DIRENTRY *bu_nextfile(DIRENTRY *d) {
    for (; s_li < s_ln; s_li++) if (combina(s_pd, s_ls[s_li].nome)) { memset(d, 0, sizeof *d); memcpy(d->name, s_ls[s_li].nome, 20); /* attr fica 0: nome de 20 letras nao tem fim proprio, e o jogo le ate achar o zero */ d->size = s_ls[s_li++].bytes; return d; }
    return NULL;
}
DIRENTRY *bu_firstfile(const char *n, DIRENTRY *d) {
    int p, k = bu(n, &p); if (k < 0) return NULL;
    snprintf(s_pd, sizeof s_pd, "%s", n + k); s_li = 0; s_ln = cartao_lista(p, s_ls, 32); if (s_ln < 0) { bu64_erro = s_ln; s_ln = 0; } return bu_nextfile(d);
}
#endif
