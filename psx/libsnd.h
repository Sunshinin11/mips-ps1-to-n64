#ifndef KIT_LIBSND
#define KIT_LIBSND
/* libsnd do PS1 -> som/. As funcoes SsSeq* e SsSep* precisam do modulo seq */
#include <stdint.h>
#include <stdbool.h>
int SsVabOpenHead(const uint8_t *h, int b);
int SsVabOpenHeadSticky(const uint8_t *h, int b, uint32_t e);
int SsVabFakeHead(const uint8_t *h, int b, uint32_t e);
int SsVabTransBody(const uint8_t *a, int b);
int SsVabTransBodyPartly(const uint8_t *a, unsigned n, int b);
int SsVabTransCompleted(int m);
int SsUtKeyOnV(int v, int b, int p, int t, int n, int f, int l, int r);
int SsUtKeyOn(int b, int p, int t, int n, int f, int l, int r);
int SsUtKeyOffV(int v);
int SsUtKeyOff(int v, int b, int p, int t, int n);
int SsUtSetVVol(int v, int l, int r);
int SsUtSetReverbType(int t);
int SsUtGetReverbType(void);
void SsVabClose(int b);
void SsUtAllKeyOff(int m);
void SsSetMVol(int l, int r);
void SsSetMono(void);
void SsSetStereo(void);
void SsUtSetReverbDepth(int l, int r);
void SsUtReverbOn(void);
void SsUtReverbOff(void);
void SsInit(void);
void SsSetTableSize(char *t, int a, int b);
void SsSetTickMode(int m);
void SsStart(void);
void SsStart2(void);
void SsEnd(void);
void SsQuit(void);
void SsSeqCalledTbyT(void);
int16_t SsSeqOpen(const uint32_t *d, int vab);
void SsSeqClose(int s);
void SsSeqPlay(int s, int modo, int n);
void SsSeqStop(int s);
void SsSeqPause(int s);
void SsSeqReplay(int s);
void SsSeqSetVol(int s, int l, int r);
void SsSeqSetNext(int a, int b);
void SsSeqSetCrescendo(int s, int v, int t);
void SsSeqSetDecrescendo(int s, int v, int t);
int16_t SsIsEos(int s, int parte);
void SsSetMarkCallback(int s, int p, void (*f)(int16_t, int16_t, int16_t));
int16_t SsSepOpen(const uint32_t *d, int vab, int n);
void SsSepClose(int s);
void SsSepPlay(int s, int p, int modo, int n);
void SsSepStop(int s, int p);
void SsSepPause(int s, int p);
void SsSepReplay(int s, int p);
void SsSepSetVol(int s, int p, int l, int r);
void SsSepSetCrescendo(int s, int p, int v, int t);
void SsSepSetDecrescendo(int s, int p, int v, int t);
#define SSPLAY_INFINITY 0
#define SS_PAUSE 0
#define SS_PLAY 1
#define SS_SOFF 0
#define SS_SON 1
#define SS_NOTICK 0
#define SS_TICK60 1
#define SS_TICK240 2
#define SS_TICK120 3
#define SS_TICK50 4
#define SS_TICKVSYNC 5
#define SS_SEQ_TABSIZ 176
enum { SS_REV_TYPE_OFF, SS_REV_TYPE_ROOM, SS_REV_TYPE_STUDIO_A, SS_REV_TYPE_STUDIO_B, SS_REV_TYPE_STUDIO_C, SS_REV_TYPE_HALL, SS_REV_TYPE_SPACE, SS_REV_TYPE_ECHO, SS_REV_TYPE_DELAY, SS_REV_TYPE_PIPE };
#endif
