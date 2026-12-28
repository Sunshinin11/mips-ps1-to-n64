#ifndef KIT_LIBPAD
#define KIT_LIBPAD
/* libpad do PS1 -> sistema/controle64 */
#include <stdint.h>
#include <stdbool.h>
void PadInitDirect(uint8_t *a, uint8_t *b);
void InitPAD(uint8_t *a, int na, uint8_t *b, int nb);
void PadStartCom(void);
void PadStopCom(void);
int StartPAD(void);
void StopPAD(void);
int PadChkVsync(void);
void PadSetAct(int p, const uint8_t *d, int n);
int PadSetActAlign(int p, const uint8_t *d);
int PadSetMainMode(int p, int m, int trava);
int PadGetState(int p);
int PadInfoMode(int p, int t, int i);
int PadInfoAct(int p, int a, int t);
void pad64_passo(void);
#define PadStateDiscon 0
#define PadStateFindPad 1
#define PadStateFindCTP1 2
#define PadStateFindCTP2 3
#define PadStateReqInfo 4
#define PadStateExecCmd 5
#define PadStateStable 6
#define InfoModeCurID 1
#define InfoModeCurExID 2
#define InfoModeCurExOffs 3
#define InfoModeIdTable 4
#endif
