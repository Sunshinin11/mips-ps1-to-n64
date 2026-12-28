#ifndef KIT_LIBSPU
#define KIT_LIBSPU
/* libspu do PS1 -> som/ */
#include <stdint.h>
#include <stdbool.h>
typedef struct { int16_t left, right; } SpuVolume;
typedef struct { uint32_t voice, mask; SpuVolume volume, volmode, volumex; uint16_t pitch, note, sample_note; int16_t envx; uint32_t addr, loop_addr; int32_t a_mode, s_mode, r_mode; uint16_t ar, dr, sr, rr, sl, adsr1, adsr2; } SpuVoiceAttr;
typedef struct { uint32_t mask; int32_t mode; SpuVolume depth; int32_t delay, feedback; } SpuReverbAttr;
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
