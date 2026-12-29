#ifndef KIT_LIBETC
#define KIT_LIBETC
/* libetc do PS1 -> desenho/ (VSync) e sistema/ (controle) */
#include <stdint.h>
#include <stdbool.h>
void PadInit(int m);
uint32_t PadRead(int id);
void PadStop(void);

int VSync(int m); int VSyncCallback(void (*f)(void)); void pad64_passo(void);     /* pad64_passo: uma vez por quadro */
void PadInitMtap(uint8_t *a, uint8_t *b), PadInitGun(uint8_t *b, int n), PadEnableGun(uint8_t m), PadRemoveGun(void); unsigned PadEnableCom(unsigned m); int PadInfoComb(int p, int l, int o);
int InitTAP(char *a, long na, char *b, long nb); void StartTAP(void), StopTAP(void), EnableTAP(void), DisableTAP(void); void InitGUN(char *a, long na, char *b, long nb, char *c, char *d, long n), StopGUN(void), SelectGUN(int c, uint8_t m), RemoveGUN(void); long StartGUN(void);
int VSyncCallbacks(int c, void (*f)(void)); static inline int CheckCallback(void) { return 0; } static inline void *DMACallback(int d, void (*f)(void)) { return 0; }
#define getScratchAddr(o) ((unsigned long *)(0x1F800000 + (o) * 4))      /* precisa de ram64_init */
#define MOUSEleft (1 << 3)
#define MOUSEright (1 << 2)
static inline int ResetCallback(void) { return 0; } static inline int StopCallback(void) { return 0; } static inline int RestartCallback(void) { return 0; }
static inline long SetVideoMode(long m) { return 0; } static inline long GetVideoMode(void) { return 0; }
#define MODE_NTSC 0
#define MODE_PAL 1
#define PADL2 (1 << 0)
#define PADR2 (1 << 1)
#define PADL1 (1 << 2)
#define PADR1 (1 << 3)
#define PADRup (1 << 4)
#define PADRright (1 << 5)
#define PADRdown (1 << 6)
#define PADRleft (1 << 7)
#define PADselect (1 << 8)
#define PADi (1 << 9)
#define PADj (1 << 10)
#define PADstart (1 << 11)
#define PADLup (1 << 12)
#define PADLright (1 << 13)
#define PADLdown (1 << 14)
#define PADLleft (1 << 15)
#define _PAD(x, y) ((y) << ((x) << 4))
#endif
