#ifndef KIT_LIBSPU
#define KIT_LIBSPU
/* libspu do PS1 -> som/ */
#include <stdint.h>
#include <stdbool.h>
typedef struct { int16_t left, right; } SpuVolume;
typedef struct { uint32_t voice, mask; SpuVolume volume, volmode, volumex; uint16_t pitch, note, sample_note; int16_t envx; uint32_t addr, loop_addr; int32_t a_mode, s_mode, r_mode; uint16_t ar, dr, sr, rr, sl, adsr1, adsr2; } SpuVoiceAttr;
typedef struct { uint32_t mask; int32_t mode; SpuVolume depth; int32_t delay, feedback; } SpuReverbAttr;
typedef struct { SpuVolume volume; int32_t reverb, mix; } SpuExtAttr;
typedef struct { uint32_t mask; SpuVolume mvol, mvolmode, mvolx; SpuExtAttr cd, ext; } SpuCommonAttr;
void SpuSetCommonAttr(const SpuCommonAttr *a); void SpuGetCommonAttr(SpuCommonAttr *a); void SpuRGetAllKeysStatus(int de, int ate, char *o); void SpuSetCommonCDMix(int m); void SpuSetCommonCDVolume(int16_t l, int16_t r);
uint32_t SpuRead(uint8_t *d, uint32_t n);      /* a memoria de som do PS1 nao existe aqui: devolve zeros */
int SpuSetTransferMode(int m);
int SpuIsTransferCompleted(int f);
int SpuGetKeyStatus(uint32_t b);
int SpuSetReverb(int on);
int SpuSetReverbModeParam(const SpuReverbAttr *a);
int SpuSetReverbDepth(const SpuReverbAttr *a);
int SpuReserveReverbWorkArea(int on);
int SpuClearReverbWorkArea(int m);
void SpuInit(void);
int SpuSetNoiseClock(int r);
uint32_t SpuSetNoiseVoice(int on, uint32_t m);
void SpuSetCommonMasterVolume(int16_t l, int16_t r);
uint32_t SpuSetTransferStartAddr(uint32_t e);
uint32_t SpuWrite(const uint8_t *d, uint32_t n);
uint32_t SpuWritePartly(const uint8_t *d, uint32_t n);
void SpuSetVoiceAttr(const SpuVoiceAttr *a);
void SpuSetKey(int on, uint32_t m);
void SpuSetKeyOnWithAttr(const SpuVoiceAttr *a);
void SpuGetAllKeysStatus(char *o);
void SpuGetVoiceEnvelope(int v, int16_t *e);
void SpuSetVoicePitch(int v, uint16_t p);
void SpuSetVoiceVolume(int v, int16_t l, int16_t r);
void SpuSetVoiceStartAddr(int v, uint32_t e);
uint32_t SpuSetReverbVoice(int on, uint32_t m);
typedef struct { short voiceNum, pad; SpuVoiceAttr attr; } SpuLVoiceAttr; typedef struct { short cd_left[0x200], cd_right[0x200], voice1[0x200], voice3[0x200]; } SpuDecodeData; typedef struct { uint32_t mask, queueing; } SpuEnv; typedef struct { char status, pad1, pad2, pad3; long last_size; uint32_t buf_addr, data_addr; } SpuStVoiceAttr; typedef struct { long size, low_priority; SpuStVoiceAttr voice[24]; } SpuStEnv;
#define SPU_MALLOC_RECSIZ 8
typedef void (*SpuIRQCallbackProc)(void); typedef void (*SpuTransferCallbackProc)(void);
typedef void (*SpuStCallbackProc)(uint32_t, long);
void SpuSetVoiceNote(int v, uint16_t x);
void SpuGetVoiceNote(int v, uint16_t *x);
void SpuSetVoiceSampleNote(int v, uint16_t x);
void SpuGetVoiceSampleNote(int v, uint16_t *x);
void SpuGetVoicePitch(int v, uint16_t *x);
void SpuGetVoiceVolume(int v, int16_t *l, int16_t *r);
void SpuSetVoiceVolumeAttr(int v, int16_t l, int16_t r, int16_t ml, int16_t mr);
void SpuGetVoiceVolumeAttr(int v, int16_t *l, int16_t *r, int16_t *ml, int16_t *mr);
void SpuGetVoiceVolumeX(int v, int16_t *l, int16_t *r);
void SpuGetVoiceStartAddr(int v, uint32_t *x);
void SpuSetVoiceLoopStartAddr(int v, uint32_t x);
void SpuGetVoiceLoopStartAddr(int v, uint32_t *x);
void SpuSetVoiceAR(int v, uint16_t x);
void SpuGetVoiceAR(int v, uint16_t *x);
void SpuSetVoiceARAttr(int v, uint16_t x, long m);
void SpuGetVoiceARAttr(int v, uint16_t *x, long *m);
void SpuSetVoiceSR(int v, uint16_t x);
void SpuGetVoiceSR(int v, uint16_t *x);
void SpuSetVoiceSRAttr(int v, uint16_t x, long m);
void SpuGetVoiceSRAttr(int v, uint16_t *x, long *m);
void SpuSetVoiceRR(int v, uint16_t x);
void SpuGetVoiceRR(int v, uint16_t *x);
void SpuSetVoiceRRAttr(int v, uint16_t x, long m);
void SpuGetVoiceRRAttr(int v, uint16_t *x, long *m);
void SpuSetVoiceDR(int v, uint16_t x);
void SpuGetVoiceDR(int v, uint16_t *x);
void SpuSetVoiceSL(int v, uint16_t x);
void SpuGetVoiceSL(int v, uint16_t *x);
void SpuSetVoiceADSR(int v, uint16_t ar, uint16_t dr, uint16_t sr, uint16_t rr, uint16_t sl);
void SpuGetVoiceADSR(int v, uint16_t *ar, uint16_t *dr, uint16_t *sr, uint16_t *rr, uint16_t *sl);
void SpuSetVoiceADSRAttr(int v, uint16_t ar, uint16_t dr, uint16_t sr, uint16_t rr, uint16_t sl, long ma, long ms, long mr);
void SpuGetVoiceADSRAttr(int v, uint16_t *ar, uint16_t *dr, uint16_t *sr, uint16_t *rr, uint16_t *sl, long *ma, long *ms, long *mr);
void SpuGetVoiceEnvelopeAttr(int v, long *k, int16_t *e);
void SpuGetVoiceAttr(SpuVoiceAttr *a);
void SpuNSetVoiceAttr(int v, SpuVoiceAttr *a);
void SpuNGetVoiceAttr(int v, SpuVoiceAttr *a);
long SpuRSetVoiceAttr(long de, long ate, SpuVoiceAttr *a);
void SpuLSetVoiceAttr(int n, SpuLVoiceAttr *l);
void SpuSetCommonMasterVolumeAttr(int16_t l, int16_t r, int16_t ml, int16_t mr);
void SpuGetCommonMasterVolume(int16_t *l, int16_t *r);
void SpuGetCommonMasterVolumeX(int16_t *l, int16_t *r);
void SpuGetCommonMasterVolumeAttr(int16_t *l, int16_t *r, int16_t *ml, int16_t *mr);
void SpuGetCommonCDVolume(int16_t *l, int16_t *r);
void SpuGetCommonCDMix(long *x);
void SpuSetCommonCDReverb(long x);
void SpuGetCommonCDReverb(long *x);
void SpuSetReverbModeType(long t);
void SpuGetReverbModeType(long *t);
void SpuSetReverbModeDepth(int16_t l, int16_t r);
void SpuGetReverbModeDepth(int16_t *l, int16_t *r);
void SpuSetReverbModeDelayTime(long x);
void SpuGetReverbModeDelayTime(long *x);
void SpuSetReverbModeFeedback(long x);
void SpuGetReverbModeFeedback(long *x);
void SpuGetReverbModeParam(SpuReverbAttr *a);
long SpuGetReverb(void);
uint32_t SpuGetReverbVoice(void);
long SpuIsReverbWorkAreaReserved(long x);
long SpuGetNoiseClock(void);
uint32_t SpuGetNoiseVoice(void);
uint32_t SpuSetPitchLFOVoice(long on, uint32_t m);
uint32_t SpuGetPitchLFOVoice(void);
long SpuSetMute(long m);
long SpuGetMute(void);
long SpuSetIRQ(long m);
long SpuGetIRQ(void);
uint32_t SpuSetIRQAddr(uint32_t e);
uint32_t SpuGetIRQAddr(void);
SpuIRQCallbackProc SpuSetIRQCallback(SpuIRQCallbackProc f);
SpuTransferCallbackProc SpuSetTransferCallback(SpuTransferCallbackProc f);
long SpuGetTransferMode(void);
uint32_t SpuGetTransferStartAddr(void);
uint32_t SpuWrite0(uint32_t n);
long SpuReadDecodedData(SpuDecodeData *d, long q);
long SpuInitMalloc(long n, char *t);
long SpuMalloc(long n);
long SpuMallocWithStartAddr(uint32_t e, long n);
void SpuFree(uint32_t e);
void SpuInitHot(void);
void SpuStart(void);
void SpuQuit(void);
void SpuSetEnv(SpuEnv *e);
uint32_t SpuFlush(uint32_t e);
void SpuSetESA(long e);
SpuStEnv * SpuStInit(long m);
long SpuStQuit(void);
long SpuStGetStatus(void);
uint32_t SpuStGetVoiceStatus(void);
long SpuStTransfer(long f, uint32_t v);
SpuStCallbackProc SpuStSetPreparationFinishedCallback(SpuStCallbackProc f);
SpuStCallbackProc SpuStSetTransferFinishedCallback(SpuStCallbackProc f);
SpuStCallbackProc SpuStSetStreamFinishedCallback(SpuStCallbackProc f);
#define SPU_VOICE_VOLL (1 << 0)
#define SPU_VOICE_VOLR (1 << 1)
#define SPU_VOICE_VOLMODEL (1 << 2)
#define SPU_VOICE_VOLMODER (1 << 3)
#define SPU_VOICE_PITCH (1 << 4)
#define SPU_VOICE_NOTE (1 << 5)
#define SPU_VOICE_SAMPLE_NOTE (1 << 6)
#define SPU_VOICE_WDSA (1 << 7)
#define SPU_VOICE_ADSR_AMODE (1 << 8)
#define SPU_VOICE_ADSR_SMODE (1 << 9)
#define SPU_VOICE_ADSR_RMODE (1 << 10)
#define SPU_VOICE_ADSR_AR (1 << 11)
#define SPU_VOICE_ADSR_DR (1 << 12)
#define SPU_VOICE_ADSR_SR (1 << 13)
#define SPU_VOICE_ADSR_RR (1 << 14)
#define SPU_VOICE_ADSR_SL (1 << 15)
#define SPU_VOICE_LSAX (1 << 16)
#define SPU_VOICE_ADSR_ADSR1 (1 << 17)
#define SPU_VOICE_ADSR_ADSR2 (1 << 18)
#define SPU_COMMON_MVOLL 1
#define SPU_COMMON_MVOLR 2
#define SPU_COMMON_MVOLMODEL 4
#define SPU_COMMON_MVOLMODER 8
#define SPU_COMMON_RVOLL 16
#define SPU_COMMON_RVOLR 32
#define SPU_COMMON_CDVOLL 64
#define SPU_COMMON_CDVOLR 128
#define SPU_COMMON_CDREV 256
#define SPU_COMMON_CDMIX 512
#define SPU_VOICECH(n) (1 << (n))
#define SPU_KEYCH(n) (1 << (n))
#define SPU_ALLCH 0xFFFFFF
#define SPU_OFF 0
#define SPU_ON 1
#define SPU_BIT 8
#define SPU_REV_MODE 1
#define SPU_REV_DEPTHL 2
#define SPU_REV_DEPTHR 4
#define SPU_REV_DELAYTIME 8
#define SPU_REV_FEEDBACK 16
enum { SPU_REV_MODE_OFF, SPU_REV_MODE_ROOM, SPU_REV_MODE_STUDIO_A, SPU_REV_MODE_STUDIO_B, SPU_REV_MODE_STUDIO_C, SPU_REV_MODE_HALL, SPU_REV_MODE_SPACE, SPU_REV_MODE_ECHO, SPU_REV_MODE_DELAY, SPU_REV_MODE_PIPE };
#define SPU_REV_MODE_CLEAR_WA 0x100
#define SPU_TRANSFER_BY_DMA 0
#define SPU_TRANSFER_WAIT 1
#define SPU_TRANSFER_PEEK 0
#endif
