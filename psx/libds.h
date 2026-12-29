#ifndef KIT_LIBDS
#define KIT_LIBDS
/* libds do PS1 (fila de comandos de CD) -> sistema/ds64.c, por cima do disco64. Musica e fala: cd64_toca, como na libcd */
#include <stdint.h>
#include <stdbool.h>
#include "libcd.h"
typedef CdlLOC DslLOC; typedef CdlFILE DslFILE; typedef CdlFILTER DslFILTER; typedef CdlATV DslATV; typedef CdlCB DslCB;
int DsInit(void); int DsReset(void); int DsClose(void); void DsFlush(void); int DsSetDebug(int l);
int DsCommand(uint8_t c, const uint8_t *p, DslCB f, int vezes);          /* devolve o numero do pedido; 0 = fila cheia */
int DsPacket(uint8_t modo, const DslLOC *pos, uint8_t c, DslCB f, int vezes);
int DsControl(uint8_t c, const uint8_t *p, uint8_t *r), DsControlB(uint8_t c, const uint8_t *p, uint8_t *r), DsControlF(uint8_t c, const uint8_t *p);
int DsSync(int id, uint8_t *r), DsReady(uint8_t *r), DsQueueLen(void), DsSystemStatus(void), DsStatus(void), DsShellOpen(void);
uint8_t DsLastCom(void); int DsLastMode(void); DslLOC *DsLastPos(DslLOC *p);
DslCB DsSyncCallback(DslCB f), DsReadyCallback(DslCB f); void (*DsDataCallback(void (*f)(void)))(void);
int DsGetSector(void *d, int palavras), DsGetSector2(void *d, int palavras), DsDataSync(int m), DsMix(DslATV *v);
int DsRead(const DslLOC *pos, int n, void *d, int modo), DsReadSync(uint8_t *r), DsRead2(const DslLOC *pos, int modo);
DslFILE *DsSearchFile(DslFILE *f, const char *nome); DslLOC *DsIntToPos(int i, DslLOC *p); int DsPosToInt(const DslLOC *p);
typedef int (*DslRCB)(uint8_t, uint8_t *, uint32_t *); struct EXEC; DslCB DsReadCallback(DslCB f); void DsReadBreak(void), DsEndReadySystem(void); int DsReadFile(char *n, unsigned long *d, int nb), DsStartReadySystem(DslRCB f, int n), DsReadySystemMode(int m), DsGetToc(DslLOC *t), DsGetDiskType(void), DsPlay(int m, int *t, int o);
struct EXEC *DsReadExec(char *n); char *DsComstr(uint8_t c), *DsInstr(uint8_t i);
void ds64_passo(int n);                                                  /* uma vez por quadro: anda a fila e entrega ate n setores */
enum { DslNop = 1, DslSetloc, DslPlay, DslForward, DslBackward, DslReadN, DslStandby, DslStop, DslPause, DslMute = 11, DslDemute, DslSetfilter, DslSetmode, DslGetparam, DslGetlocL, DslGetlocP, DslGetTN = 19, DslGetTD, DslSeekL, DslSeekP, DslReadS = 27 };
enum { DslNoIntr, DslDataReady, DslComplete, DslAcknowledge, DslDataEnd, DslDiskError };
enum { DslReady = 1, DslBusy, DslNoCD };
#define DslNoResult 0x40
#define DslModeStream 0x100
#define DslModeStream2 0x120
#define DslModeSpeed 0x80
#define DslModeRT 0x40
#define DslModeSize1 0x20
#define DslModeSize0 0x10
#define DslModeSF 8
#define DslModeRept 4
#define DslModeAP 2
#define DslModeDA 1
#define DslStatPlay 0x80
#define DslStatSeek 0x40
#define DslStatRead 0x20
#define DslStatShellOpen 0x10
#define DslStatIdError 8
#define DslStatSeekError 4
#define DslStatStandby 2
#define DslStatError 1
#define DslMAXRESULTS 8
#define DslMAXCOMMANDS 8
#endif
