#ifndef KIT_LIBCD
#define KIT_LIBCD
/* libcd do PS1 -> sistema/disco64. Musica e video: arquivos convertidos (dados/); ponha cd64_toca no seu port */
#include <stdint.h>
#include <stdbool.h>
typedef struct { uint8_t minute, second, sector, track; } CdlLOC;
typedef struct { CdlLOC pos; uint32_t size; char name[16]; } CdlFILE;
typedef struct { uint8_t file, chan; uint16_t pad; } CdlFILTER;
typedef struct { uint8_t val0, val1, val2, val3; } CdlATV;
typedef void (*CdlCB)(uint8_t, uint8_t *);
static inline int CdMix(CdlATV *v) { return 1; }
int CdPosToInt(const CdlLOC *p);
CdlLOC *CdIntToPos(int i, CdlLOC *p);
int CdInit(void);
int CdReset(int m);
int CdSetDebug(int l);
int CdMode(void);
int CdStatus(void);
int CdDiskReady(int m);
int CdFlush(void);
CdlFILE *CdSearchFile(CdlFILE *f, const char *nome);
int CdControl(uint8_t c, const uint8_t *p, uint8_t *r);
int CdControlB(uint8_t c, const uint8_t *p, uint8_t *r);
int CdControlF(uint8_t c, const uint8_t *p);
int CdSync(int m, uint8_t *r);
int CdRead(int n, void *d, int modo);
int CdReadSync(int m, uint8_t *r);
int CdRead2(int modo);
int CdReady(int m, uint8_t *r);
int CdGetSector(void *d, int pal);
int CdDataSync(int m);
CdlCB CdSyncCallback(CdlCB f);
CdlCB CdReadyCallback(CdlCB f);
CdlCB CdReadCallback(CdlCB f);
void cd64_passo(int n);
enum { CdlNop = 1, CdlSetloc, CdlPlay, CdlForward, CdlBackward, CdlReadN, CdlStandby, CdlStop, CdlPause, CdlMute = 11, CdlDemute, CdlSetfilter, CdlSetmode, CdlGetlocL = 16, CdlGetlocP, CdlGetTN = 19, CdlGetTD, CdlSeekL, CdlSeekP, CdlReadS = 27 };
enum { CdlNoIntr, CdlDataReady, CdlComplete, CdlAcknowledge, CdlDataEnd, CdlDiskError };
enum { CdlModeDA = 1, CdlModeAP = 2, CdlModeRept = 4, CdlModeSF = 8, CdlModeSize0 = 16, CdlModeSize1 = 32, CdlModeRT = 64, CdlModeSpeed = 128 };
#define btoi(b) ((b) / 16 * 10 + (b) % 16)
#define itob(i) ((i) / 10 * 16 + (i) % 10)
#endif
