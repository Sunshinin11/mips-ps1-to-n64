/* ds64: a libds do PS1 (fila de comandos e aviso a cada setor) por cima do disco64. Nao ha interrupcao: a fila anda e os avisos saem quando o jogo pergunta
 * (DsSystemStatus, DsSync, DsQueueLen, DsReady...) e em ds64_passo, uma vez por quadro. Cada pergunta entrega no maximo um setor, entao o anel de leitura
 * do jogo nunca enche antes de ele esvaziar. */
#include <libdragon.h>
#include <string.h>
#include "disco64.h"
#include "libds.h"
#define FILA 8
typedef struct { uint8_t c, p[4]; bool tem; DslCB f; int id; } Pedido;
extern void cd64_toca(int lba, int arquivo, int canal); extern int cd64_setor(void);      /* psyq64.c, ou dados/xa64.c */
__attribute__((weak)) void cd64_volume(float e, float d) {}
static Pedido s_f[FILA]; static int s_ini, s_n, s_id, s_feito; static DslCB s_cs, s_cr; static void (*s_cd)(void);
static int s_vid = -1; static int s_lba, s_arq, s_can, s_xa0; static uint32_t s_xat; static uint8_t s_modo, s_com, s_res[8], s_dado; static bool s_lendo, s_xa, s_dentro; static DslLOC s_loc;
static uint8_t s_set[12 + 2048] __attribute__((aligned(8))); static int s_pos = sizeof s_set, s_fim;
int DsPosToInt(const DslLOC *p) { return CdPosToInt(p); }
DslLOC *DsIntToPos(int i, DslLOC *p) { return CdIntToPos(i, p); }
DslFILE *DsSearchFile(DslFILE *f, const char *n) { return CdSearchFile(f, n); }
int DsStatus(void) { return DslStatStandby | (s_lendo || s_xa ? DslStatRead : 0); }
/* onde o disco estaria: a gravacao diz; se ela acabou ou nao existe, o relogio (150 setores por segundo) segue, para o jogo nunca esperar para sempre */
static int onde(void) { if (!s_xa) return s_lba; int l = cd64_setor(); return l >= 0 ? l : s_xa0 + (int)((uint32_t)(get_ticks_ms() - s_xat) * 3 / 20); }
static void para(void) { s_vid = -1; if (s_xa) { s_lba = onde(); cd64_toca(-1, 0, 0); } s_xa = s_lendo = false; }
static void faz(uint8_t c, const uint8_t *p, uint8_t *r) {
    s_com = c; memset(r, 0, 8);
    switch (c) {
    case DslSetloc: case DslSeekL: case DslSeekP: if (c != DslSetloc) para(); if (p) { memcpy(&s_loc, p, 3); s_lba = CdPosToInt(&s_loc); } break;
    case DslSetmode: if (p) s_modo = *p; break;
    case DslSetfilter: if (p) s_arq = p[0], s_can = p[1]; break;
    case DslPlay: case DslReadN: case DslReadS:
        para(); if (p) { memcpy(&s_loc, p, 3); s_lba = CdPosToInt(&s_loc); }
        if (c == DslPlay || s_modo & DslModeRT) { bool f = c != DslPlay && s_modo & DslModeSF; s_xa = true; s_vid = s_xa0 = s_lba; s_xat = get_ticks_ms(); cd64_toca(s_lba, f ? s_arq : -1, f ? s_can : c == DslPlay ? 0 : -1); }
        else s_lendo = true;
        break;
    case DslPause: case DslStop: case DslStandby: para(); break;
    }
    r[0] = DsStatus();
    if (c == DslGetlocL) CdIntToPos(onde(), (CdlLOC *)r), r[3] = 2;
    if (c == DslGetlocP) { r[0] = r[1] = 1; CdIntToPos(onde() - 150, (CdlLOC *)(r + 2)); CdlLOC l; CdIntToPos(onde(), &l); r[5] = l.minute; r[6] = l.second; r[7] = l.sector; }
}
/* o setor chega com o cabecalho (posicao, modo e subcabecalho: 12 bytes) quando o modo pede 2340 bytes */
static void le_setor(void) {
    CdlLOC l; memset(s_set, 0, 12); CdIntToPos(s_lba, &l); s_set[0] = l.minute; s_set[1] = l.second; s_set[2] = l.sector; s_set[3] = 2; s_set[6] = s_set[10] = 8;
    disco_setores(s_lba++, 1, s_set + 12); s_pos = s_modo & DslModeSize1 ? 0 : 12; s_fim = sizeof s_set;
}
/* um passo: um pedido da fila ou, com ela vazia, um setor */
static bool passo(void) {
    if (s_dentro) return false;
    s_dentro = true; bool fez = true;
    if (s_n) {
        Pedido q = s_f[s_ini]; s_ini = (s_ini + 1) % FILA; s_n--; uint8_t r[8]; faz(q.c, q.tem ? q.p : NULL, r); memcpy(s_res, r, 8); s_feito = q.id;
        if (q.f) q.f(DslComplete, r); else if (s_cs) s_cs(DslComplete, r);
    } else if (s_lendo && s_cr) { uint8_t r[8] = { DsStatus() }; le_setor(); s_cr(DslDataReady, r); } else fez = false;
    s_dentro = false; return fez;
}
void ds64_passo(int n) { while (s_n && !s_dentro) passo(); while (n-- > 0 && s_lendo && s_cr) if (!passo()) break; }
int DsInit(void) { DsReset(); s_cs = s_cr = NULL; s_cd = NULL; return 1; }
int DsReset(void) { s_n = 0; para(); s_modo = 0; s_pos = sizeof s_set; return 1; }
int DsClose(void) { return DsReset(); }
void DsFlush(void) { s_n = 0; }
int DsSetDebug(int l) { return 0; }
int DsCommand(uint8_t c, const uint8_t *p, DslCB f, int vezes) {
    if (s_n == FILA) { passo(); if (s_n == FILA) return 0; }
    Pedido *q = &s_f[(s_ini + s_n++) % FILA]; memset(q, 0, sizeof *q); q->c = c; q->f = f; if (++s_id <= 0) s_id = 1; q->id = s_id;
    if (p) { q->tem = true; memcpy(q->p, p, c == DslSetmode ? 1 : c == DslSetfilter ? 2 : 3); } return q->id;
}
int DsPacket(uint8_t m, const DslLOC *l, uint8_t c, DslCB f, int v) {       /* modo + posicao + comando: um pedido so, sem ficar pela metade */
    if (s_n + 2 > FILA) { passo(); return 0; }
    DsCommand(DslSetmode, &m, NULL, v); return DsCommand(c, (const uint8_t *)l, f, v);
}
int DsControlB(uint8_t c, const uint8_t *p, uint8_t *r) { while (s_n && !s_dentro) passo(); uint8_t t[8]; faz(c, p, t); memcpy(s_res, t, 8); if (r) memcpy(r, t, 8); return 1; }
int DsControl(uint8_t c, const uint8_t *p, uint8_t *r) { return DsControlB(c, p, r); }
int DsControlF(uint8_t c, const uint8_t *p) { return DsControlB(c, p, NULL); }
int DsSync(int id, uint8_t *r) { passo(); if (r) memcpy(r, s_res, 8); return s_n && (id == 0 || id - s_feito > 0) ? DslNoIntr : DslComplete; }
int DsQueueLen(void) { passo(); return s_n; }
int DsSystemStatus(void) { passo(); return s_n ? DslBusy : DslReady; }
int DsShellOpen(void) { return 0; }
uint8_t DsLastCom(void) { return s_com; }
int DsLastMode(void) { return s_modo; }
DslLOC *DsLastPos(DslLOC *p) { *p = s_loc; return p; }
int DsReady(uint8_t *r) { while (s_n && !s_dentro) passo(); if (!s_lendo) return DslNoIntr; le_setor(); if (r) memset(r, 0, 8), r[0] = DsStatus(); return DslDataReady; }
DslCB DsSyncCallback(DslCB f) { DslCB a = s_cs; s_cs = f; return a; }
DslCB DsReadyCallback(DslCB f) { DslCB a = s_cr; s_cr = f; return a; }
void (*DsDataCallback(void (*f)(void)))(void) { void (*a)(void) = s_cd; s_cd = f; return a; }
int DsGetSector(void *d, int pal) {
    int n = pal * 4; if (n > s_fim - s_pos) n = s_fim - s_pos; if (n <= 0) return 0;
    memcpy(d, s_set + s_pos, n); s_pos += n; if (s_cd && !s_dado) { s_dado = 1; s_cd(); s_dado = 0; } return 1;
}
int DsGetSector2(void *d, int pal) { return DsGetSector(d, pal); }
int DsDataSync(int m) { return 0; }
int DsMix(DslATV *v) { cd64_volume(v->val0 / 128.f, v->val2 / 128.f); return 1; }
int DsRead(const DslLOC *l, int n, void *d, int modo) { while (s_n && !s_dentro) passo(); para(); s_loc = *l; s_modo = modo; s_lba = CdPosToInt(l); disco_setores(s_lba, n, d); s_lba += n; return 1; }
int DsReadSync(uint8_t *r) { if (r) memcpy(r, s_res, 8); return 0; }
int DsRead2(const DslLOC *l, int modo) { uint8_t m = modo, r[8]; while (s_n && !s_dentro) passo(); faz(DslSetmode, &m, r); faz(DslReadS, (const uint8_t *)l, r); return 1; }
int ds64_video(void) { return s_vid; }
/* ---- prontidao, leitura por nome e textos */
static DslCB s_rc; typedef int (*DslRCB)(uint8_t, uint8_t *, uint32_t *); static DslRCB s_pr; static uint32_t s_buf[512];
DslCB DsReadCallback(DslCB f) { DslCB a = s_rc; s_rc = f; return a; }
void DsReadBreak(void) { s_n = 0; para(); }
int DsReadFile(char *n, unsigned long *d, int nb) { DslFILE f; if (!DsSearchFile(&f, n)) return 0; if (!nb || nb > (int)f.size) nb = f.size; DsRead(&f.pos, (nb + 2047) / 2048, d, DslModeSpeed); if (s_rc) s_rc(DslComplete, s_res); return nb; }
struct EXEC *DsReadExec(char *n) { debugf("ds64: DsReadExec(%s): codigo do PS1 nao roda aqui; compile o modulo junto com o port\n", n); return NULL; }
/* DsStartReadySystem: a biblioteca le so o cabecalho do setor (3 palavras, quando o modo o traz), sem o aviso de dado pronto; os dados quem le e a funcao do jogo */
static void pronto(uint8_t i, uint8_t *r) { if (!s_pr) return; if (s_modo & DslModeSize1) { void (*d)(void) = s_cd; s_cd = NULL; DsGetSector(s_buf, 3); s_cd = d; } s_pr(i, r, s_buf); }
int DsStartReadySystem(DslRCB f, int n) { s_pr = f; DsReadyCallback(pronto); return 1; }
void DsEndReadySystem(void) { s_pr = NULL; DsReadyCallback(NULL); }
int DsReadySystemMode(int m) { return 0; }
int DsGetToc(DslLOC *t) { return CdGetToc(t); }
int DsGetDiskType(void) { return 2; }
int DsPlay(int m, int *t, int o) { return CdPlay(m, t, o); }
char *DsComstr(uint8_t c) { return CdComstr(c); }
char *DsInstr(uint8_t i) { return CdIntstr(i); }
