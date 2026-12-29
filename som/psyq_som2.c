/* psyq_som2: o resto da libspu e da libsnd. O que toca de fato continua em som64, seq64 e psyq_som.c; aqui ficam as variantes, as leituras de estado e o que
 * depende delas. As sequencias pedem -DCOM_SEQ, como em psyq_som.c. */
#include <libdragon.h>
#include <string.h>
#include "som64.h"
#include "libspu.h"
#include "libsnd.h"
extern SpuVoiceAttr psyq_spu_v[]; extern uint32_t spu64_onde(void);
static void poe(int v, uint32_t m, const SpuVoiceAttr *a) { SpuVoiceAttr b = *a; b.voice = 1u << v; b.mask = m; SpuSetVoiceAttr(&b); }
#define COM SpuCommonAttr c; SpuGetCommonAttr(&c)
#define VOZ(v) if ((v) < 0 || (v) >= SOM_VOZES) return
#define G psyq_spu_v[v]
void SpuSetVoiceNote(int v, uint16_t x) { VOZ(v); poe(v, 0x60, &(SpuVoiceAttr){ .note = x, .sample_note = G.sample_note }); }
void SpuGetVoiceNote(int v, uint16_t *x) { VOZ(v); *x = G.note; }
void SpuSetVoiceSampleNote(int v, uint16_t x) { VOZ(v); poe(v, 0x60, &(SpuVoiceAttr){ .note = G.note, .sample_note = x }); }
void SpuGetVoiceSampleNote(int v, uint16_t *x) { VOZ(v); *x = G.sample_note; }
void SpuGetVoicePitch(int v, uint16_t *x) { VOZ(v); *x = G.pitch; }
void SpuGetVoiceVolume(int v, int16_t *l, int16_t *r) { VOZ(v); *l = G.volume.left; *r = G.volume.right; }
void SpuSetVoiceVolumeAttr(int v, int16_t l, int16_t r, int16_t ml, int16_t mr) { VOZ(v); poe(v, 15, &(SpuVoiceAttr){ .volume = { l, r }, .volmode = { ml, mr } }); }
void SpuGetVoiceVolumeAttr(int v, int16_t *l, int16_t *r, int16_t *ml, int16_t *mr) { VOZ(v); *l = G.volume.left; *r = G.volume.right; *ml = G.volmode.left; *mr = G.volmode.right; }
void SpuGetVoiceVolumeX(int v, int16_t *l, int16_t *r) { SpuGetVoiceVolume(v, l, r); }
void SpuGetVoiceStartAddr(int v, uint32_t *x) { VOZ(v); *x = G.addr; }
void SpuSetVoiceLoopStartAddr(int v, uint32_t x) { VOZ(v); poe(v, 0x10000, &(SpuVoiceAttr){ .loop_addr = x }); }
void SpuGetVoiceLoopStartAddr(int v, uint32_t *x) { VOZ(v); *x = G.loop_addr; }
void SpuSetVoiceAR(int v, uint16_t x) { VOZ(v); poe(v, 0x800, &(SpuVoiceAttr){ .ar = x }); }
void SpuGetVoiceAR(int v, uint16_t *x) { VOZ(v); *x = G.ar; }
void SpuSetVoiceARAttr(int v, uint16_t x, long m) { VOZ(v); poe(v, 0x900, &(SpuVoiceAttr){ .ar = x, .a_mode = m }); }
void SpuGetVoiceARAttr(int v, uint16_t *x, long *m) { VOZ(v); *x = G.ar; *m = G.a_mode; }
void SpuSetVoiceSR(int v, uint16_t x) { VOZ(v); poe(v, 0x2000, &(SpuVoiceAttr){ .sr = x }); }
void SpuGetVoiceSR(int v, uint16_t *x) { VOZ(v); *x = G.sr; }
void SpuSetVoiceSRAttr(int v, uint16_t x, long m) { VOZ(v); poe(v, 0x2200, &(SpuVoiceAttr){ .sr = x, .s_mode = m }); }
void SpuGetVoiceSRAttr(int v, uint16_t *x, long *m) { VOZ(v); *x = G.sr; *m = G.s_mode; }
void SpuSetVoiceRR(int v, uint16_t x) { VOZ(v); poe(v, 0x4000, &(SpuVoiceAttr){ .rr = x }); }
void SpuGetVoiceRR(int v, uint16_t *x) { VOZ(v); *x = G.rr; }
void SpuSetVoiceRRAttr(int v, uint16_t x, long m) { VOZ(v); poe(v, 0x4400, &(SpuVoiceAttr){ .rr = x, .r_mode = m }); }
void SpuGetVoiceRRAttr(int v, uint16_t *x, long *m) { VOZ(v); *x = G.rr; *m = G.r_mode; }
void SpuSetVoiceDR(int v, uint16_t x) { VOZ(v); poe(v, 0x1000, &(SpuVoiceAttr){ .dr = x }); }
void SpuGetVoiceDR(int v, uint16_t *x) { VOZ(v); *x = G.dr; }
void SpuSetVoiceSL(int v, uint16_t x) { VOZ(v); poe(v, 0x8000, &(SpuVoiceAttr){ .sl = x }); }
void SpuGetVoiceSL(int v, uint16_t *x) { VOZ(v); *x = G.sl; }
void SpuSetVoiceADSR(int v, uint16_t ar, uint16_t dr, uint16_t sr, uint16_t rr, uint16_t sl) { VOZ(v); poe(v, 0xF800, &(SpuVoiceAttr){ .ar = ar, .dr = dr, .sr = sr, .rr = rr, .sl = sl }); }
void SpuGetVoiceADSR(int v, uint16_t *ar, uint16_t *dr, uint16_t *sr, uint16_t *rr, uint16_t *sl) { VOZ(v); *ar = G.ar; *dr = G.dr; *sr = G.sr; *rr = G.rr; *sl = G.sl; }
void SpuSetVoiceADSRAttr(int v, uint16_t ar, uint16_t dr, uint16_t sr, uint16_t rr, uint16_t sl, long ma, long ms, long mr) { VOZ(v); poe(v, 0xFF00, &(SpuVoiceAttr){ .ar = ar, .dr = dr, .sr = sr, .rr = rr, .sl = sl, .a_mode = ma, .s_mode = ms, .r_mode = mr }); }
void SpuGetVoiceADSRAttr(int v, uint16_t *ar, uint16_t *dr, uint16_t *sr, uint16_t *rr, uint16_t *sl, long *ma, long *ms, long *mr) { VOZ(v); SpuGetVoiceADSR(v, ar, dr, sr, rr, sl); *ma = G.a_mode; *ms = G.s_mode; *mr = G.r_mode; }
void SpuGetVoiceEnvelopeAttr(int v, long *k, int16_t *e) { VOZ(v); *k = som_estado(v); *e = som_envelope(v); }
void SpuGetVoiceAttr(SpuVoiceAttr *a) { if (!a->voice) return; int v = __builtin_ctz(a->voice); uint32_t q = a->voice; VOZ(v); *a = G; a->voice = q; a->volumex = G.volume; a->envx = som_envelope(v); }
void SpuNSetVoiceAttr(int v, SpuVoiceAttr *a) { VOZ(v); poe(v, a->mask, a); }
void SpuNGetVoiceAttr(int v, SpuVoiceAttr *a) { a->voice = 1u << v; SpuGetVoiceAttr(a); }
long SpuRSetVoiceAttr(long de, long ate, SpuVoiceAttr *a) { for (int v = de; v <= ate && v < SOM_VOZES; v++) poe(v, a->mask, a); return 0; }
void SpuLSetVoiceAttr(int n, SpuLVoiceAttr *l) { while (n-- > 0) SpuNSetVoiceAttr(l->voiceNum, &l->attr), l++; }
void SpuSetCommonMasterVolumeAttr(int16_t l, int16_t r, int16_t ml, int16_t mr) { SpuSetCommonAttr(&(SpuCommonAttr){ .mask = 15, .mvol = { l, r }, .mvolmode = { ml, mr } }); }
void SpuGetCommonMasterVolume(int16_t *l, int16_t *r) { COM; *l = c.mvol.left; *r = c.mvol.right; }
void SpuGetCommonMasterVolumeX(int16_t *l, int16_t *r) { SpuGetCommonMasterVolume(l, r); }
void SpuGetCommonMasterVolumeAttr(int16_t *l, int16_t *r, int16_t *ml, int16_t *mr) { SpuGetCommonMasterVolume(l, r); *ml = *mr = 0; }
void SpuGetCommonCDVolume(int16_t *l, int16_t *r) { COM; *l = c.cd.volume.left; *r = c.cd.volume.right; }
void SpuGetCommonCDMix(long *x) { COM; *x = c.cd.mix; }
void SpuSetCommonCDReverb(long x) { SpuSetCommonAttr(&(SpuCommonAttr){ .mask = 0x100, .cd.reverb = x }); }
void SpuGetCommonCDReverb(long *x) { COM; *x = c.cd.reverb; }
static SpuReverbAttr s_rv; static long s_rvl, s_lfo, s_mudo, s_irq, s_irqa, s_relo, s_modot; static uint32_t s_rvz, s_ruz;
void SpuSetReverbModeType(long t) { s_rv.mode = t; SpuSetReverbModeParam(&(SpuReverbAttr){ .mask = 1, .mode = t }); }
void SpuGetReverbModeType(long *t) { *t = s_rv.mode; }
void SpuSetReverbModeDepth(int16_t l, int16_t r) { s_rv.depth = (SpuVolume){ l, r }; SpuSetReverbDepth(&(SpuReverbAttr){ .mask = 6, .depth = { l, r } }); }
void SpuGetReverbModeDepth(int16_t *l, int16_t *r) { *l = s_rv.depth.left; *r = s_rv.depth.right; }
void SpuSetReverbModeDelayTime(long x) { s_rv.delay = x;      /* o eco do kit tem tempos fixos por modo */ }
void SpuGetReverbModeDelayTime(long *x) { *x = s_rv.delay; }
void SpuSetReverbModeFeedback(long x) { s_rv.feedback = x;      /* o eco do kit tem tempos fixos por modo */ }
void SpuGetReverbModeFeedback(long *x) { *x = s_rv.feedback; }
void SpuGetReverbModeParam(SpuReverbAttr *a) { uint32_t m = a->mask; *a = s_rv; a->mask = m; }
long SpuGetReverb(void) { return s_rvl; }
uint32_t SpuGetReverbVoice(void) { return s_rvz; }
long SpuIsReverbWorkAreaReserved(long x) { return 1; }
void spu64_anota(int q, uint32_t v) { if (q == 0) s_rvl = v; else if (q == 1) s_rvz = v; else if (q == 2) s_ruz = v; else s_relo = v; }
void spu64_modo(const SpuReverbAttr *a, uint32_t m) { if (m & 1) s_rv.mode = a->mode & 0xFF; if (m & 2) s_rv.depth.left = a->depth.left; if (m & 4) s_rv.depth.right = a->depth.right; }
long SpuGetNoiseClock(void) { return s_relo; }
uint32_t SpuGetNoiseVoice(void) { return s_ruz; }
uint32_t SpuSetPitchLFOVoice(long on, uint32_t m) { if (on && m) debugf("som64: modulacao entre vozes nao existe aqui\n"); return s_lfo = on == 8 ? m : on ? s_lfo | m : s_lfo & ~m; }
uint32_t SpuGetPitchLFOVoice(void) { return s_lfo; }
long SpuSetMute(long m) { s_mudo = m; som_mudo(m); return m; }
long SpuGetMute(void) { return s_mudo; }
long SpuSetIRQ(long m) { return s_irq = m == 3 ? 1 : m; }
long SpuGetIRQ(void) { return s_irq; }
uint32_t SpuSetIRQAddr(uint32_t e) { return s_irqa = e; }
uint32_t SpuGetIRQAddr(void) { return s_irqa; }
static SpuIRQCallbackProc s_ci; static SpuTransferCallbackProc s_ct;
SpuIRQCallbackProc SpuSetIRQCallback(SpuIRQCallbackProc f) { SpuIRQCallbackProc a = s_ci; s_ci = f; return a;      /* nunca chamado: nao ha memoria de som para vigiar */ }
SpuTransferCallbackProc SpuSetTransferCallback(SpuTransferCallbackProc f) { SpuTransferCallbackProc a = s_ct; s_ct = f; return a; }
void spu64_enviou(void) { if (s_ct) s_ct(); }
long SpuGetTransferMode(void) { return 0; }
uint32_t SpuGetTransferStartAddr(void) { return spu64_onde(); }
uint32_t SpuWrite0(uint32_t n) { return n; }
long SpuReadDecodedData(SpuDecodeData *d, long q) { memset(d, 0, sizeof *d); return 0; }
/* a memoria de som do PS1 (512 KB) so existe como mapa: quem esta onde */
typedef struct { uint32_t e, n; bool usa; } Peda; static Peda s_m[256]; static int s_nm; static void mapa(void) { if (!s_nm) s_nm = 1, s_m[0] = (Peda){ 0x1010, 0x80000 - 0x1010, false }; }
static void abre(int i) { memmove(&s_m[i + 1], &s_m[i], (s_nm - i) * sizeof *s_m); s_nm++; }
long SpuInitMalloc(long n, char *t) { s_nm = 0; mapa(); return n; }
long SpuMalloc(long n) { mapa(); uint32_t q = (n + 7) & ~7; for (int i = 0; i < s_nm; i++) if (!s_m[i].usa && s_m[i].n >= q && q) { if (s_m[i].n > q && s_nm < 256) { abre(i); s_m[i + 1].e += q; s_m[i + 1].n -= q; s_m[i].n = q; } s_m[i].usa = true; return s_m[i].e; } return -1; }
long SpuMallocWithStartAddr(uint32_t e, long n) { mapa(); e = (e + 7) & ~7; uint32_t q = (n + 7) & ~7; for (int i = 0; i < s_nm; i++) if (!s_m[i].usa && e >= s_m[i].e && e + q <= s_m[i].e + s_m[i].n && s_nm < 254) { if (e > s_m[i].e) { abre(i); s_m[i].n = e - s_m[i].e; s_m[i + 1].e = e; s_m[i + 1].n -= s_m[i].n; i++; } if (s_m[i].n > q) { abre(i); s_m[i + 1].e += q; s_m[i + 1].n -= q; s_m[i].n = q; } s_m[i].usa = true; return e; } return -1; }
void SpuFree(uint32_t e) { for (int i = 0; i < s_nm; i++) if (s_m[i].e == e && s_m[i].usa) { s_m[i].usa = false; if (i + 1 < s_nm && !s_m[i + 1].usa) { s_m[i].n += s_m[i + 1].n; memmove(&s_m[i + 1], &s_m[i + 2], (s_nm - i - 2) * sizeof *s_m); s_nm--; } if (i && !s_m[i - 1].usa) { s_m[i - 1].n += s_m[i].n; memmove(&s_m[i], &s_m[i + 1], (s_nm - i - 1) * sizeof *s_m); s_nm--; } return; } }
void SpuInitHot(void) { SpuInit(); }
void SpuStart(void) {  }
void SpuQuit(void) { som_solta(0xFFFFFF); }
void SpuSetEnv(SpuEnv *e) {  }
uint32_t SpuFlush(uint32_t e) { return e; }
void SpuSetESA(long e) {  }
/* som tocado enquanto o disco le (SpuSt*): a amostra teria de chegar comprimida como no PS1. Converta com xa.py ou som_musica */
SpuStEnv * SpuStInit(long m) { return NULL; }
long SpuStQuit(void) { return 0; }
long SpuStGetStatus(void) { return -1; }
uint32_t SpuStGetVoiceStatus(void) { return 0; }
long SpuStTransfer(long f, uint32_t v) { return -1; }
SpuStCallbackProc SpuStSetPreparationFinishedCallback(SpuStCallbackProc f) { return NULL; }
SpuStCallbackProc SpuStSetTransferFinishedCallback(SpuStCallbackProc f) { return NULL; }
SpuStCallbackProc SpuStSetStreamFinishedCallback(SpuStCallbackProc f) { return NULL; }

/* ---------------------------------------------------------------- libsnd */
#ifdef COM_SEQ
#include "seq64.h"
extern int snd64_parte(int s, int p);
#define Q(s, p) snd64_parte(s, p)
void SsInitHot(void) { SsInit(); }
int16_t SsVabTransfer(uint8_t *vh, uint8_t *vb, int b, int modo) { b = SsVabOpenHead(vh, b); if (b >= 0) SsVabTransBody(vb, b); return b; }
int16_t SsVabOpen(uint8_t *a, VabHdr *h) { int b = SsVabOpenHead(a, -1); if (b >= 0) SsVabTransBody(a + 0x820 + (a[18] | a[19] << 8) * 512 + 512, b); return b; }
int16_t SsVabFakeBody(int b) { return b; }
int16_t SsSeqOpenJ(const uint32_t *d, int b) { return SsSeqOpen(d, b); }
int16_t SsSepOpenJ(const uint32_t *d, int b, int n) { return SsSepOpen(d, b, n); }
void SsSeqPlayPtoP(int s, int p, uint8_t *de, uint8_t *ate, int modo, int n) { int q = Q(s, p); seq_toca(q, n); seq_vai(q, de, ate); if (!modo) seq_pausa(q, true); }
void SsPlayBack(int s, int p, int n) { int q = Q(s, p); seq_para(q); seq_toca(q, n); }
void SsSeqGetVol(int s, int p, int16_t *l, int16_t *r) { int e, d; seq_le_volume(Q(s, p), &e, &d); *l = e; *r = d; }
void SsSeqSetAccelerando(int s, long bpm, long t) { seq_andamento(Q(s, 0), bpm, t / 60.f); }
void SsSepSetAccelerando(int s, int p, long bpm, long t) { seq_andamento(Q(s, p), bpm, t / 60.f); }
void SsSeqSetRitardando(int s, long bpm, long t) { seq_andamento(Q(s, 0), bpm, t / 60.f); }
void SsSepSetRitardando(int s, int p, long bpm, long t) { seq_andamento(Q(s, p), bpm, t / 60.f); }
void SsSetTempo(int s, int p, int bpm) { seq_andamento(Q(s, p), bpm, 0); }
void SsSetLoop(int s, int p, int n) { seq_vezes(Q(s, p), n); }
void SsSetNext(int s, int p, int s2, int p2) { seq_depois(Q(s, p), Q(s2, p2)); }
uint8_t * SsGetCurrentPoint(int s, int p) { return (uint8_t *)seq_ponto(Q(s, p)); }
int SsSetCurrentPoint(int s, int p, uint8_t *q) { seq_vai(Q(s, p), q, NULL); return 0; }
void SsChannelMute(int s, int p, long m) { seq_mudos(Q(s, p), m); }
long SsGetChannelMute(int s, int p) { return seq_quais_mudos(Q(s, p)); }
int SsSeqSkip(int s, int p, int unidade, int n) { debugf("som64: SsSeqSkip nao existe\n"); return -1; }
static int s_ml = 127, s_mr = 127, s_rl = 127, s_rr2 = 127; static bool s_mu; static uint32_t s_mask, s_blo;
void SsGetMVol(SndVolume *v) { SpuCommonAttr c; SpuGetCommonAttr(&c); v->left = c.mvol.left >> 7; v->right = c.mvol.right >> 7; }
void SsSetRVol(int l, int r) { s_rl = l; s_rr2 = r; SsUtSetReverbDepth(l, r); }
void SsGetRVol(SndVolume *v) { v->left = s_rl; v->right = s_rr2; }
void SsSetMute(int m) { s_mu = m != 0; som_mudo(s_mu); }
char SsGetMute(void) { return s_mu; }
void SsSetAutoKeyOffMode(int m) {  }
static uint8_t s_sa[2][2] = { { 1 } }; static SndVolume s_sv[2] = { { 127, 127 } };
static void serie(void) { SpuSetCommonAttr(&(SpuCommonAttr){ .mask = 0x3C0, .cd = { { s_sv[0].left * 258, s_sv[0].right * 258 }, s_sa[0][1], s_sa[0][0] } }); }
void SsSetSerialAttr(int n, int a, int m) { s_sa[n & 1][a & 1] = m; if (!(n & 1)) serie(); }
char SsGetSerialAttr(int n, int a) { return s_sa[n & 1][a & 1]; }
void SsSetSerialVol(int n, int l, int r) { s_sv[n & 1] = (SndVolume){ l, r }; if (!(n & 1)) serie(); }
void SsGetSerialVol(int n, SndVolume *v) { *v = s_sv[n & 1]; }
char SsSetReservedVoice(int n) { if (n < 1 || n > 24) return -1; seq_vozes(((1u << n) - 1) & ~s_mask); return n; }
void SsSetVoiceMask(uint32_t m) { s_mask = m; seq_vozes(0xFFFFFF & ~m); }
uint32_t SsGetVoiceMask(void) { return s_mask; }
char SsBlockVoiceAllocation(void) { if (s_blo) return -1; s_blo = 1; return 1; }
char SsUnBlockVoiceAllocation(void) { s_blo = 0; return 1; }
long SsAllocateVoices(uint8_t n, uint8_t pr) { uint32_t m = 0; for (int v = 23; v >= 0 && n; v--) if (!(s_mask >> v & 1) && !som_estado(v)) m |= 1u << v, n--; return n ? -1 : (long)m; }
void SsSetVoiceSettings(long v, SndVoiceStats *a) { (void)0; }
int16_t SsVoiceCheck(long v, long b, int n) { return som_estado(v) ? 0 : -1; }
void SsQueueKeyOn(long m) { SpuSetKey(1, m); }
void SsQueueReverb(long m, long r) { som_eco_vozes(m & ~r, false); som_eco_vozes(m & r, true); }
void SsQueueRegisters(long v, SndRegisterAttr *a) { uint32_t m = 0; if (a->mask & 1) m |= 1; if (a->mask & 2) m |= 2; if (a->mask & 4) m |= 0x10; if (a->mask & 8) m |= 0x80; if (a->mask & 16) m |= 0x20000; if (a->mask & 32) m |= 0x40000; SpuNSetVoiceAttr(v, &(SpuVoiceAttr){ .mask = m, .volume = { a->volume.left, a->volume.right }, .pitch = a->pitch, .addr = (uint16_t)a->addr * 8, .adsr1 = a->adsr1, .adsr2 = a->adsr2 }); }
/* SsVoKeyOn: toca todos os tons do programa que aceitam a nota; devolve um bit por voz */
static struct { uint16_t vp, no; } s_vo[SOM_VOZES];
long SsVoKeyOn(long vp, long nota, uint16_t l, uint16_t r) { uint32_t m = 0; int b = vp >> 8, pr = vp & 127, n = nota >> 8; for (int t = 0; t < 16; t++) { int a, c; if (!som_tons(b, pr, t, &a, &c)) break; if (n < a || n > c) continue; int v = SsUtKeyOn(b, pr, t, n, nota & 127, l, r); if (v >= 0) m |= 1u << v, s_vo[v].vp = vp, s_vo[v].no = nota; } return m; }
long SsVoKeyOff(long vp, long nota) { uint32_t m = 0; for (int v = 0; v < SOM_VOZES; v++) if (som_estado(v) && s_vo[v].vp == (uint16_t)vp && s_vo[v].no == (uint16_t)nota) m |= 1u << v; som_solta(m); return m; }
void SsUtFlush(void) {  }
static int16_t s_vv[SOM_VOZES][2];
void snd64_volume(int v, int l, int r) { s_vv[v][0] = l; s_vv[v][1] = r; }
#define OK(v) if ((v) < 0 || (v) >= SOM_VOZES) return -1
int16_t SsUtGetVVol(int v, int16_t *l, int16_t *r) { OK(v); *l = s_vv[v][0]; *r = s_vv[v][1]; return 0; }
int16_t SsUtSetDetVVol(int v, int l, int r) { OK(v); snd64_volume(v, l >> 7, r >> 7); som_volume_direto(v, l, r); return 0; }
int16_t SsUtGetDetVVol(int v, int16_t *l, int16_t *r) { OK(v); *l = s_vv[v][0] << 7; *r = s_vv[v][1] << 7; return 0; }
static struct { float de, ate, passo; uint8_t q; int16_t vol; } s_au[SOM_VOZES]; static void lado(int v, int vol, int pan) { SsUtSetVVol(v, pan < 64 ? vol : vol * (127 - pan) / 63, pan < 64 ? vol * pan / 63 : vol); }
static int liga_auto(int v, int a, int b, int t, int q) { OK(v); int m = s_vv[v][0] > s_vv[v][1] ? s_vv[v][0] : s_vv[v][1]; s_au[v].de = a; s_au[v].ate = b; s_au[v].passo = (float)(b - a) / (t > 0 ? t : 1); s_au[v].vol = m ? m : 127; s_au[v].q = q; return 0; }
static SndTickCallback s_tk;
void snd64_passo(int n) { for (int v = 0; v < SOM_VOZES; v++) if (s_au[v].q) { if (!som_estado(v)) { s_au[v].q = 0; continue; } s_au[v].de += s_au[v].passo * n; bool f = s_au[v].passo >= 0 ? s_au[v].de >= s_au[v].ate : s_au[v].de <= s_au[v].ate; if (f) s_au[v].de = s_au[v].ate; if (s_au[v].q == 1) SsUtSetVVol(v, s_au[v].de, s_au[v].de); else lado(v, s_au[v].vol, s_au[v].de); if (f) s_au[v].q = 0; } if (s_tk) for (int i = 0; i < n; i++) s_tk(); }
SndTickCallback SsSetTickCallback(SndTickCallback f) { SndTickCallback a = s_tk; s_tk = f; return a; }
int16_t SsUtAutoVol(int v, int a, int b, int t) { return liga_auto(v, a, b, t, 1); }
int16_t SsUtAutoPan(int v, int a, int b, int t) { return liga_auto(v, a, b, t, 2); }
static const uint8_t *tom_de(int b, int p, int n) { for (int t = 0; t < 16; t++) { const uint8_t *d = som_tom_dados(b, p, t); if (!d) break; if (n >= d[6] && n <= d[7]) return d; } return som_tom_dados(b, p, 0); }
int16_t SsUtChangePitch(int v, int b, int p, int n0, int f0, int n1, int f1) { OK(v); som_dobra(v, n1 - n0 + (f1 - f0) / 128.f); return 0; }
int16_t SsUtPitchBend(int v, int b, int p, int n, int x) { OK(v); const uint8_t *d = tom_de(b, p, n); if (!d) return -1; x -= 64; som_dobra(v, x > 0 ? x * d[13] / 63.f : x * d[12] / 64.f); return 0; }
int16_t SsUtChangeADSR(int v, int b, int p, int n, uint16_t a1, uint16_t a2) { OK(v); som_adsr(v, a1, a2); return 0; }
uint16_t SsPitchFromNote(int n, int f, uint8_t c, uint8_t d) { float x = 4096 * __builtin_exp2f((n - c + (f + d) / 128.f) / 12); return x > 0x3FFF ? 0x3FFF : x; }
int16_t SsGetActualProgFromProg(int b, int p) { const uint8_t *h = som_banco_dados(b); if (!h || p < 0 || p > 127 || !h[32 + p * 16]) return -1; int k = 0; for (int i = 0; i < p; i++) k += h[32 + i * 16] != 0; return k; }
void SsUtSetReverbDelay(int x) { SpuSetReverbModeDelayTime(x); }
void SsUtSetReverbFeedback(int x) { SpuSetReverbModeFeedback(x); }
/* os atributos saem e entram nos numeros do N64; por dentro o banco continua como no arquivo */
static uint32_t l32(const uint8_t *p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; } static int l16(const uint8_t *p) { return (int16_t)(p[0] | p[1] << 8); } static void e16(uint8_t *p, int v) { p[0] = v; p[1] = v >> 8; }
int16_t SsUtGetVabHdr(int b, VabHdr *o) { const uint8_t *h = som_banco_dados(b); if (!h) return -1; o->form = l32(h); o->ver = l32(h + 4); o->id = l32(h + 8); o->fsize = l32(h + 12); o->reserved0 = l16(h + 16); o->ps = l16(h + 18); o->ts = l16(h + 20); o->vs = l16(h + 22); o->mvol = h[24]; o->pan = h[25]; o->attr1 = h[26]; o->attr2 = h[27]; o->reserved1 = l32(h + 28); return 0; }
int16_t SsUtSetVabHdr(int b, VabHdr *o) { uint8_t *h = som_banco_dados(b); if (!h) return -1; h[25] = o->pan; h[26] = o->attr1; h[27] = o->attr2; som_banco_volume(b, o->mvol); return 0; }
int16_t SsUtGetProgAtr(int b, int p, ProgAtr *o) { const uint8_t *h = som_banco_dados(b); if (!h || p < 0 || p > 127) return -1; h += 32 + p * 16; o->tones = h[0]; o->mvol = h[1]; o->prior = h[2]; o->mode = h[3]; o->mpan = h[4]; o->reserved0 = h[5]; o->attr = l16(h + 6); o->reserved1 = o->reserved2 = 0; return 0; }
int16_t SsUtSetProgAtr(int b, int p, ProgAtr *o) { uint8_t *h = som_banco_dados(b); if (!h || p < 0 || p > 127) return -1; h += 32 + p * 16; h[1] = o->mvol; h[2] = o->prior; h[3] = o->mode; h[4] = o->mpan; return 0; }
int16_t SsUtGetVagAtr(int b, int p, int t, VagAtr *o) { const uint8_t *d = som_tom_dados(b, p, t); if (!d) return -1; memcpy(o, d, 16); o->adsr1 = l16(d + 16); o->adsr2 = l16(d + 18); o->prog = l16(d + 20); o->vag = l16(d + 22); for (int i = 0; i < 4; i++) o->reserved[i] = 0; return 0; }
int16_t SsUtSetVagAtr(int b, int p, int t, VagAtr *o) { uint8_t *d = (uint8_t *)som_tom_dados(b, p, t); if (!d) return -1; memcpy(d, o, 16); e16(d + 16, o->adsr1); e16(d + 18, o->adsr2); e16(d + 20, o->prog); e16(d + 22, o->vag); return 0; }
long SsUtGetVagAddr(int b, int v) { return -1;      /* amostra nao tem endereco aqui */ }
uint32_t SsUtGetVagAddrFromTone(int b, int p, int t) { return 0; }
uint32_t SsUtGetVBaddrInSB(int b) { return som_banco_usado(b) ? 0x1010 : -1; }
static int s_nck;
int16_t SsGetNck(void) { return s_nck; }
void SsSetNck(int n) { s_nck = n; }
void SsSetNoiseOn(int l, int r) { som_toca_ruido(23, 0x3F00 >> 10, l << 7, r << 7, 0x80FF, 0x5FC0); }
void SsSetNoiseOff(void) { som_solta(1u << 23); }
#endif
