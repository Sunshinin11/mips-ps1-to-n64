#ifndef KIT_LIBETC
#define KIT_LIBETC
/* libetc do PS1 -> desenho/ (VSync) e sistema/ (controle) */
#include <stdint.h>
#include <stdbool.h>
void PadInit(int m);
uint32_t PadRead(int id);
void PadStop(void);

int VSync(int m); int VSyncCallback(void (*f)(void)); void pad64_passo(void);     /* pad64_passo: uma vez por quadro */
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
