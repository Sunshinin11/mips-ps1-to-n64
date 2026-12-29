#ifndef KIT_LIBSND
#define KIT_LIBSND
/* libsnd do PS1 -> som/. As funcoes SsSeq* e SsSep* precisam do modulo seq */
#include <stdint.h>
#include <stdbool.h>
/* o cabecalho VAB como esta no arquivo. Numeros de 16 e 32 bits vem little-endian: leia com VAB16 e VAB32 */
typedef struct { int32_t form, ver, id; uint32_t fsize; uint16_t reserved0, ps, ts, vs; uint8_t mvol, pan, attr1, attr2; uint32_t reserved1; } VabHdr;
typedef struct { uint8_t tones, mvol, prior, mode, mpan; int8_t reserved0; int16_t attr; uint32_t reserved1, reserved2; } ProgAtr;
typedef struct { uint8_t prior, mode, vol, pan, center, shift, min, max, vibW, vibT, porW, porT, pbmin, pbmax, reserved1, reserved2; uint16_t adsr1, adsr2; int16_t prog, vag, reserved[4]; } VagAtr;
#define VAB16(x) __builtin_bswap16(x)
#define VAB32(x) __builtin_bswap32(x)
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
typedef struct { uint16_t left, right; } SndVolume; typedef struct { int16_t left, right; } SndVolume2; typedef struct { SndVolume2 volume; int16_t pitch, mask, addr, adsr1, adsr2; } SndRegisterAttr; typedef struct { int16_t vagId, vabId; uint16_t pitch; int16_t vol; char pan; int16_t note, tone, prog_num, prog_actual; } SndVoiceStats; typedef void (*SndTickCallback)(void);
#define SS_SERIAL_A 0
#define SS_SERIAL_B 1
#define SS_MIX 0
#define SS_REV 1
#define SS_MUTE_OFF 0
#define SS_MUTE_ON 1
void SsInitHot(void);
int16_t SsVabTransfer(uint8_t *vh, uint8_t *vb, int b, int modo);
int16_t SsVabOpen(uint8_t *a, VabHdr *h);
int16_t SsVabFakeBody(int b);
int16_t SsSeqOpenJ(const uint32_t *d, int b);
int16_t SsSepOpenJ(const uint32_t *d, int b, int n);
void SsSeqPlayPtoP(int s, int p, uint8_t *de, uint8_t *ate, int modo, int n);
void SsPlayBack(int s, int p, int n);
void SsSeqGetVol(int s, int p, int16_t *l, int16_t *r);
void SsSeqSetAccelerando(int s, long bpm, long t);
void SsSepSetAccelerando(int s, int p, long bpm, long t);
void SsSeqSetRitardando(int s, long bpm, long t);
void SsSepSetRitardando(int s, int p, long bpm, long t);
void SsSetTempo(int s, int p, int bpm);
void SsSetLoop(int s, int p, int n);
void SsSetNext(int s, int p, int s2, int p2);
uint8_t * SsGetCurrentPoint(int s, int p);
int SsSetCurrentPoint(int s, int p, uint8_t *q);
void SsChannelMute(int s, int p, long m);
long SsGetChannelMute(int s, int p);
int SsSeqSkip(int s, int p, int unidade, int n);
void SsGetMVol(SndVolume *v);
void SsSetRVol(int l, int r);
void SsGetRVol(SndVolume *v);
void SsSetMute(int m);
char SsGetMute(void);
void SsSetAutoKeyOffMode(int m);
void SsSetSerialAttr(int n, int a, int m);
char SsGetSerialAttr(int n, int a);
void SsSetSerialVol(int n, int l, int r);
void SsGetSerialVol(int n, SndVolume *v);
char SsSetReservedVoice(int n);
void SsSetVoiceMask(uint32_t m);
uint32_t SsGetVoiceMask(void);
char SsBlockVoiceAllocation(void);
char SsUnBlockVoiceAllocation(void);
long SsAllocateVoices(uint8_t n, uint8_t pr);
void SsSetVoiceSettings(long v, SndVoiceStats *a);
int16_t SsVoiceCheck(long v, long b, int n);
void SsQueueKeyOn(long m);
void SsQueueReverb(long m, long r);
void SsQueueRegisters(long v, SndRegisterAttr *a);
long SsVoKeyOn(long vp, long nota, uint16_t l, uint16_t r);
long SsVoKeyOff(long vp, long nota);
void SsUtFlush(void);
int16_t SsUtGetVVol(int v, int16_t *l, int16_t *r);
int16_t SsUtSetDetVVol(int v, int l, int r);
int16_t SsUtGetDetVVol(int v, int16_t *l, int16_t *r);
SndTickCallback SsSetTickCallback(SndTickCallback f);
int16_t SsUtAutoVol(int v, int a, int b, int t);
int16_t SsUtAutoPan(int v, int a, int b, int t);
int16_t SsUtChangePitch(int v, int b, int p, int n0, int f0, int n1, int f1);
int16_t SsUtPitchBend(int v, int b, int p, int n, int x);
int16_t SsUtChangeADSR(int v, int b, int p, int n, uint16_t a1, uint16_t a2);
uint16_t SsPitchFromNote(int n, int f, uint8_t c, uint8_t d);
int16_t SsGetActualProgFromProg(int b, int p);
void SsUtSetReverbDelay(int x);
void SsUtSetReverbFeedback(int x);
int16_t SsUtGetVabHdr(int b, VabHdr *o);
int16_t SsUtSetVabHdr(int b, VabHdr *o);
int16_t SsUtGetProgAtr(int b, int p, ProgAtr *o);
int16_t SsUtSetProgAtr(int b, int p, ProgAtr *o);
int16_t SsUtGetVagAtr(int b, int p, int t, VagAtr *o);
int16_t SsUtSetVagAtr(int b, int p, int t, VagAtr *o);
long SsUtGetVagAddr(int b, int v);
uint32_t SsUtGetVagAddrFromTone(int b, int p, int t);
uint32_t SsUtGetVBaddrInSB(int b);
int16_t SsGetNck(void);
void SsSetNck(int n);
void SsSetNoiseOn(int l, int r);
void SsSetNoiseOff(void);
#define SSPLAY_INFINITY 0
#define SSPLAY_PAUSE 0
#define SSPLAY_PLAY 1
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
