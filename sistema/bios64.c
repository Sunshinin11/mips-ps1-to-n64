/* bios64: eventos, contadores e avisos do memory card da BIOS do PS1. Nada interrompe o jogo: os contadores andam e as funcoes deles sao chamadas em
 * bios64_passo (uma vez por quadro; VSync do modulo desenho tambem chama) e quando o jogo consulta um evento. */
#include <libdragon.h>
#include <string.h>
#include "libapi.h"
#include "cartao64.h"
#define NEV 32
typedef struct { uint32_t cl; int32_t esp, modo; long (*f)(void); uint8_t st; } Ev;       /* st: 0 livre, 1 desligado, 2 ligado, 3 aconteceu */
static Ev E[NEV]; static struct { uint64_t resto; uint32_t alvo, antes; bool on; } R[4]; static bool s_dentro;
#define SWCARD 0xF4000001u
#define HWCARD 0xF0000011u
long OpenEvent(unsigned long cl, long esp, long modo, long (*f)(void)) { for (int i = 0; i < NEV; i++) if (!E[i].st) { E[i] = (Ev){ cl, esp, modo, f, 1 }; return 0xF1000000 | i; } return -1; }
static Ev *ev(long d) { uint32_t i = (uint32_t)d & 0xFFFF; return ((uint32_t)d >> 16) == 0xF100 && i < NEV && E[i].st ? &E[i] : NULL; }
long CloseEvent(long d) { Ev *e = ev(d); if (!e) return 0; e->st = 0; return 1; }
long EnableEvent(long d) { Ev *e = ev(d); if (!e) return 0; e->st = 2; return 1; }
long DisableEvent(long d) { Ev *e = ev(d); if (!e) return 0; e->st = 1; return 1; }
void DeliverEvent(unsigned long cl, long esp) { for (int i = 0; i < NEV; i++) if (E[i].st == 2 && E[i].cl == (uint32_t)cl && E[i].esp == esp) { if (E[i].modo == EvMdINTR) { if (E[i].f) E[i].f(); } else E[i].st = 3; } }
void UnDeliverEvent(unsigned long cl, long esp) { for (int i = 0; i < NEV; i++) if (E[i].st == 3 && E[i].cl == (uint32_t)cl && E[i].esp == esp) E[i].st = 2; }
long TestEvent(long d) { bios64_passo(); Ev *e = ev(d); if (!e || e->st != 3) return 0; e->st = 2; return 1; }
long WaitEvent(long d) { Ev *e = ev(d); if (!e || e->st == 1) return 0; uint32_t t = get_ticks_ms(); while (!TestEvent(d)) if (get_ticks_ms() - t > 5000) { debugf("bios64: WaitEvent(%08lx) desistiu depois de 5 s\n", (unsigned long)d); return 0; } return 1; }
/* contadores: 0 = pontos, 1 = linhas, 2 = relogio / 8, 3 = quadro */
long SetRCnt(unsigned long c, unsigned long alvo, long modo) { c &= 3; if (c == 3) return 0; R[c].alvo = alvo & 0xFFFF ? alvo & 0xFFFF : 0x10000; R[c].resto = 0; return 1; }
long StartRCnt(unsigned long c) { c &= 3; R[c].on = true; R[c].antes = TICKS_READ(); return 1; }
long StopRCnt(unsigned long c) { R[c & 3].on = false; return 1; }
long ResetRCnt(unsigned long c) { R[c & 3].resto = 0; R[c & 3].antes = TICKS_READ(); return 1; }
static const uint32_t HZ[4] = { 5322240, 15734, 4233600, 60 };
long GetRCnt(unsigned long c) { bios64_passo(); return R[c & 3].resto / TICKS_PER_SECOND; }
void bios64_passo(void) {
    if (s_dentro) return;
    s_dentro = true;
    for (int c = 0; c < 4; c++) if (R[c].on) {
        uint32_t t = TICKS_READ(); uint64_t v = (uint64_t)(uint32_t)(t - R[c].antes) * HZ[c] + R[c].resto, a = (uint64_t)(c == 3 ? 1 : R[c].alvo ? R[c].alvo : 0x10000) * TICKS_PER_SECOND; R[c].antes = t; int n = 0;
        while (v >= a && n < 32) v -= a, n++, DeliverEvent(0xF2000000u | c, 2);
        if (v >= a) v %= a;                                                 /* ficou parado tempo demais: nao tenta recuperar tudo */
        R[c].resto = v;
    }
    s_dentro = false;
}
/* memory card: a resposta ja esta pronta na volta. 4 = certo, 0x100 = sem cartao, 0x2000 = cartao novo (sem formato), 0x8000 = defeito */
static void avisa(uint32_t cl, int r) { long e = r >= 0 ? 4 : r == CARTAO_SEM ? 0x100 : r == CARTAO_SEM_FORMATO ? 0x2000 : 0x8000; for (int i = 0; i < NEV; i++) if (E[i].st == 3 && E[i].cl == cl) E[i].st = 2; DeliverEvent(cl, e); }
long _card_info(long c) { avisa(SWCARD, cartao_estado(c >> 4 & 1)); return 1; }
long _card_load(long c) { return _card_info(c); }
long _card_clear(long c) { int r = cartao_estado(c >> 4 & 1); avisa(HWCARD, r == CARTAO_SEM_FORMATO ? 0 : r); return 1; }
long _card_auto(long v) { return 1; }
long _card_format(long c) { int r = cartao_formata(c >> 4 & 1); avisa(SWCARD, r); return r >= 0; }
/* o cartao do PS1 em blocos de 128 bytes nao existe no Controller Pak. O bloco 0 diz se ha formato, o 63 e o teste de escrita da BIOS; o resto responde defeito, para o jogo usar os arquivos */
long _card_write(long c, long b, unsigned char *d) { int r = cartao_estado(c >> 4 & 1); avisa(HWCARD, b == 63 && r != CARTAO_SEM ? 0 : r == CARTAO_SEM ? r : CARTAO_DEFEITO); return 1; }
long _card_read(long c, long b, unsigned char *d) {
    int r = cartao_estado(c >> 4 & 1); if (b || r == CARTAO_SEM) { avisa(HWCARD, r == CARTAO_SEM ? r : CARTAO_DEFEITO); return 1; }
    memset(d, 0, 128); if (r >= 0) { d[0] = 'M'; d[1] = 'C'; d[127] = 'M' ^ 'C'; } avisa(HWCARD, 0); return 1;      /* bloco 0: ha jogo que o le para saber se o cartao esta formatado */
}
/* EXE do PS1: le o cabecalho e os dados, mas o codigo dele nao roda */
__attribute__((weak)) int CdReadFile(char *n, uint32_t *d, int nb) { return 0; }
long LoadTest(char *n, struct EXEC *e) { static uint32_t b[512]; if (!CdReadFile(n, b, 2048)) return 0; const uint8_t *p = (const uint8_t *)b; if (memcmp(p, "PS-X EXE", 8)) return 0; unsigned long *o = (unsigned long *)e; for (int i = 0; i < 10; i++) { const uint8_t *q = p + 16 + i * 4; o[i] = q[0] | q[1] << 8 | q[2] << 16 | (uint32_t)q[3] << 24; } return 1; }
long Load(char *n, struct EXEC *e) { if (!LoadTest(n, e)) return 0; debugf("bios64: Load(%s): o codigo do PS1 nao roda aqui\n", n); return 0; }
long Exec(struct EXEC *e, long c, char **v) { debugf("bios64: Exec: o codigo do PS1 nao roda aqui; chame a entrada do modulo compilado\n"); return 0; }
void LoadExec(char *n, unsigned long s, unsigned long t) { debugf("bios64: LoadExec(%s): troque pela chamada do modulo compilado\n", n); }
void SystemError(char c, long n) { debugf("SystemError %c %ld\n", c, n); }
void _boot(void) {}
__attribute__((weak)) uint32_t PadRead(int id) { return 0; }
int PAD_init(int t, void *b) { return 1; }
int PAD_dr(void) { return ~PadRead(0); }
unsigned long Krom2RawAdd(unsigned short s) { return 0xFFFFFFFF; }      /* a fonte japonesa fica na BIOS do PS1, que nao esta aqui */
unsigned long Krom2RawAdd2(unsigned short s) { return 0xFFFFFFFF; }
long _card_status(long d) { return 1; }
long _card_wait(long d) { return 1; }
long _card_chan(void) { return 0; }
void _new_card(void) {}
