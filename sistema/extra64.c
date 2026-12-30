/* extra64: aparelhos do PS1 que o N64 nao tem (cabo entre consoles, porta serial, PocketStation, pistola) e o multitap, que vira os quatro controles.
 * As funcoes existem para o jogo compilar e seguir: cada uma responde como no PS1 com nada ligado. */
#include <libdragon.h>
#include <string.h>
#include "controle64.h"
#include "cartao64.h"
#include "libcomb.h"
#include "libsio.h"
#include "libmcx.h"
#include "mcgui.h"
#include "libetc.h"
long _comb_control(unsigned long c, unsigned long a, unsigned long p) { return c == 0 && a == 0 ? 5 : 0; }      /* saida vazia; do outro lado, ninguem */
void AddCOMB(void) {} void DelCOMB(void) {} void ChangeClearSIO(long v) {}
long AddSIO(int b) { return 0; } long DelSIO(void) { return 0; } long _sio_control(unsigned long c, unsigned long a, unsigned long p) { return 0; } int Sio1Callback(void (*f)()) { return 0; }
static int s_mc; void McxStartCom(void) {} void McxStopCom(void) {}
int McxSync(int m, long *c, long *r) { if (!s_mc) return McxSyncNone; if (c) *c = s_mc; if (r) *r = McxErrNoCard; s_mc = 0; return McxSyncFin; }
int McxGetApl(int p, int *n) { s_mc = 1; return 1; }
int McxExecApl(int p, int n, long a) { s_mc = 2; return 1; }
int McxGetTime(int p, unsigned char *t) { s_mc = 3; return 1; }
int McxGetMem(int p, unsigned char *d, unsigned o, unsigned n) { s_mc = 4; return 1; }
int McxSetMem(int p, unsigned char *d, unsigned o, unsigned n) { s_mc = 5; return 1; }
int McxShowTrans(int p, int dir, int t) { s_mc = 6; return 1; }
int McxHideTrans(int p) { s_mc = 7; return 1; }
int McxCurrCtrl(int p, int s, int i, int l) { s_mc = 8; return 1; }
int McxSetLED(int p, int m) { s_mc = 9; return 1; }
int McxGetSerial(int p, unsigned long *s) { s_mc = 10; return 1; }
int McxExecFlag(int p, int b, int e) { s_mc = 11; return 1; }
int McxAllInfo(int p, unsigned char *s) { s_mc = 12; return 1; }
int McxFlashAcs(int p, int m) { s_mc = 13; return 1; }
int McxReadDev(int p, int dev, unsigned char *a, unsigned char *d) { s_mc = 14; return 1; }
int McxWriteDev(int p, int dev, unsigned char *a, unsigned char *d) { s_mc = 15; return 1; }
int McxGetUIFS(int p, unsigned char *d) { s_mc = 16; return 1; }
int McxSetUIFS(int p, unsigned char *d) { s_mc = 17; return 1; }
int McxSetTime(int p, unsigned char *t) { s_mc = 18; return 1; }
int McxCardType(int p) { s_mc = 19; return 1; }
int McGuiSave(McGuiEnv *e) { return cartao_grava(0, e->cards.file, e->cards.dataAddr, e->cards.dataBytes); }
int McGuiLoad(McGuiEnv *e) { int r = cartao_le(0, e->cards.file, e->cards.dataAddr, e->cards.dataBytes); return r < 0 ? r : 0; }
int McGuiSetExternalFont(McGuiEnv *e, int m) { return 0; }
/* multitap: com controle 3 ou 4 ligado, a porta 1 leva os quatro do N64; a 2, so o segundo */
static uint8_t *s_tap[2]; static bool s_on;
void PadInitMtap(uint8_t *a, uint8_t *b) { s_tap[0] = a; s_tap[1] = b; ctl_init(); }
int InitTAP(char *a, long na, char *b, long nb) { PadInitMtap((uint8_t *)a, (uint8_t *)b); return 1; }
void StartTAP(void) { s_on = true; } void StopTAP(void) { s_on = false; } void EnableTAP(void) { s_on = true; } void DisableTAP(void) { s_on = false; }
void tap64_liga(bool s) { s_on = s; }
void tap64_passo(void) {
    if (!s_on) return;
    uint8_t t[8]; bool tem = false; for (int i = 2; i < 4; i++) { ctl_pacote(i, t); tem |= !t[0]; }
    if (s_tap[0] && !tem) { ctl_pacote(0, t); memcpy(s_tap[0], t, 8); }      /* sem os controles 3 e 4 nao ha multitap: a mesma funcao da Sony entrega o controle comum, e ha jogo que so entende esse */
    else if (s_tap[0]) { uint8_t *o = s_tap[0]; o[0] = 0; o[1] = 0x80; for (int i = 0; i < 4; i++) { uint8_t b[8]; ctl_pacote(i, b); memcpy(o + 2 + i * 8, b, 8); } }
    if (s_tap[1]) { uint8_t b[8]; ctl_pacote(1, b); memcpy(s_tap[1], b, 8); }
}
/* pistola */
void PadInitGun(uint8_t *b, int n) {} void PadEnableGun(uint8_t m) {} void PadRemoveGun(void) {} void InitGUN(char *a, long na, char *b, long nb, char *c, char *d, long n) { if (a) a[0] = 0xFF; if (b) b[0] = 0xFF; if (c) c[0] = 0; if (d) d[0] = 0; }
long StartGUN(void) { return 1; } void StopGUN(void) {} void SelectGUN(int c, uint8_t m) {} void RemoveGUN(void) {}
unsigned PadEnableCom(unsigned m) { return 3; } int PadInfoComb(int p, int l, int o) { return 0; }
