/* psyq_som: os nomes de som que o jogo de PS1 chama (libsnd e libspu) por cima do som64. Compile so o que o jogo usa: -DSEM_SND ou -DSEM_SPU.
 * Sequencias (SsSeq*, SsSep*): -DCOM_SEQ e seq64.c no projeto. Modulacao entre vozes e a volta em endereco trocado (loop_addr) nao existem aqui. */
#include <libdragon.h>
#include <string.h>
#include "som64.h"
static int s_modo; static float s_el, s_er; static bool s_eco;
static void eco(void) { som_eco(s_eco ? s_modo : 0, s_el, s_er); }
#ifndef SEM_SND
int  SsVabOpenHead(const uint8_t *h, int b) { if (b < 0) { for (b = 0; b < SOM_BANCOS && som_banco_usado(b); b++); if (b == SOM_BANCOS) return -1; } return som_banco_abre(b, h); }
int  SsVabOpenHeadSticky(const uint8_t *h, int b, uint32_t e) { return som_banco_abre(b, h); }
int  SsVabFakeHead(const uint8_t *h, int b, uint32_t e) { return som_banco_abre(b, h); }
int  SsVabTransBody(const uint8_t *a, int b) { som_banco_corpo(b, a, som_banco_falta(b)); return b; }
int  SsVabTransBodyPartly(const uint8_t *a, unsigned n, int b) { som_banco_corpo(b, a, n); return som_banco_falta(b) ? -2 : b; }
int  SsVabTransCompleted(int m) { return 1; }
void SsVabClose(int b) { som_banco_fecha(b); }
__attribute__((weak)) void snd64_volume(int v, int l, int r) {}
int  SsUtKeyOnV(int v, int b, int p, int t, int n, int f, int l, int r) { snd64_volume((int16_t)v, l, r); return som_toca((int16_t)v, b, p, t, n, f, l, r); }
int  SsUtKeyOn(int b, int p, int t, int n, int f, int l, int r) { static int u; int v = -1; for (int i = 0; i < SOM_VOZES; i++) { int k = (u + i) % SOM_VOZES; if (!som_estado(k)) { v = k; break; } } if (v < 0) v = u; u = (v + 1) % SOM_VOZES; snd64_volume(v, l, r); return som_toca(v, b, p, t, n, f, l, r); }
int  SsUtKeyOffV(int v) { som_solta(1u << v); return 0; }
int  SsUtKeyOff(int v, int b, int p, int t, int n) { som_solta(1u << v); return 0; }
void SsUtAllKeyOff(int m) { som_solta(0xFFFFFF); }
int  SsUtSetVVol(int v, int l, int r) { if (v >= 0 && v < SOM_VOZES) snd64_volume(v, l, r); som_volume(v, l, r); return 0; }
void SsSetMVol(int l, int r) { som_mestre((l > r ? l : r) / 127.0f); }
void SsSetMono(void) { som_mono(true); }
void SsSetStereo(void) { som_mono(false); }
int  SsUtSetReverbType(int t) { s_modo = t < 0 ? -t : t; if (s_modo > 9) return -1; if (s_eco) eco(); return t; }
int  SsUtGetReverbType(void) { return s_modo; }
void SsUtSetReverbDepth(int l, int r) { s_el = l / 127.0f; s_er = r / 127.0f; if (s_eco) eco(); }
void SsUtReverbOn(void) { s_eco = true; eco(); }
void SsUtReverbOff(void) { s_eco = false; eco(); }
#endif
#ifdef COM_SEQ
/* SS_PLAY = 1, SS_PAUSE = 0; vezes 0 = SSPLAY_INFINITY. Num SEP, cada parte e uma sequencia do seq64 */
#include "seq64.h"
#define SEP_PARTES 16
static int8_t s_sep[SEQ_MAX][SEP_PARTES]; static uint8_t s_np[SEQ_MAX]; static void (*s_mc)(int16_t, int16_t, int16_t);
#define PARTE_(s, p) ((s) < 0 || (s) >= SEQ_MAX ? -1 : !s_np[s] ? (s) : (p) >= 0 && (p) < s_np[s] ? s_sep[s][p] : -1)
static void marca(int s, int v) { if (!s_mc) return; for (int i = 0; i < SEQ_MAX; i++) for (int k = 0; k < s_np[i]; k++) if (s_sep[i][k] == s) { s_mc(i, k, v); return; } s_mc(s, 0, v); }
void SsInit(void) {} void SsSetTableSize(char *t, int a, int b) {} void SsSetTickMode(int m) {} void SsStart(void) {} void SsStart2(void) {} void SsEnd(void) {} void SsQuit(void) {}
void SsSeqCalledTbyT(void) { seq_passo(1); }                 /* o jogo chama 60 vezes por segundo; em outro ritmo, chame seq_passo direto */
int16_t SsSeqOpen(const uint32_t *d, int vab) { return seq_abre(d, vab); }
void SsSeqClose(int s) { seq_fecha(s); }
void SsSeqPlay(int s, int modo, int n) { seq_toca(s, n); if (!modo) seq_pausa(s, true); }
void SsSeqStop(int s) { seq_para(s); }
void SsSeqPause(int s) { seq_pausa(s, true); }
void SsSeqReplay(int s) { seq_pausa(s, false); }
void SsSeqSetVol(int s, int l, int r) { seq_volume(s, l, r); }
void SsSeqSetNext(int a, int b) { seq_depois(a, b); }
int snd64_parte(int s, int p) { return PARTE_(s, p); }
void SsSeqSetCrescendo(int s, int v, int t) { seq_desliza(s, v, t / 60.0f); }
void SsSeqSetDecrescendo(int s, int v, int t) { seq_desliza(s, v, t / 60.0f); }
int16_t SsIsEos(int s, int parte) { return seq_tocando(s_np[s & 15] ? s_sep[s & 15][parte & 15] : s); }
void SsSetMarkCallback(int s, int p, void (*f)(int16_t, int16_t, int16_t)) { s_mc = f; seq_marca(marca); }
int16_t SsSepOpen(const uint32_t *d, int vab, int n) { for (int i = 0; i < SEQ_MAX; i++) if (!s_np[i]) { if (n > SEP_PARTES) n = SEP_PARTES; for (int k = 0; k < n; k++) if ((s_sep[i][k] = seq_abre_sep(d, vab, k)) < 0) { while (k--) seq_fecha(s_sep[i][k]); return -1; } s_np[i] = n; return i; } return -1; }
#define PARTE(s, p) ((s) >= 0 && (s) < SEQ_MAX && (p) >= 0 && (p) < s_np[s] ? s_sep[s][p] : -1)
void SsSepClose(int s) { if (s < 0 || s >= SEQ_MAX) return; for (int k = 0; k < s_np[s]; k++) seq_fecha(s_sep[s][k]); s_np[s] = 0; }
void SsSepPlay(int s, int p, int modo, int n) { SsSeqPlay(PARTE(s, p), modo, n); }
void SsSepStop(int s, int p) { seq_para(PARTE(s, p)); }
void SsSepPause(int s, int p) { seq_pausa(PARTE(s, p), true); }
void SsSepReplay(int s, int p) { seq_pausa(PARTE(s, p), false); }
void SsSepSetVol(int s, int p, int l, int r) { seq_volume(PARTE(s, p), l, r); }
void SsSepSetCrescendo(int s, int p, int v, int t) { seq_desliza(PARTE(s, p), v, t / 60.0f); }
void SsSepSetDecrescendo(int s, int p, int v, int t) { seq_desliza(PARTE(s, p), v, t / 60.0f); }
#endif
#ifndef SEM_SPU
typedef struct { int16_t left, right; } SpuVolume;
typedef struct { uint32_t voice, mask; SpuVolume volume, volmode, volumex; uint16_t pitch, note, sample_note; int16_t envx; uint32_t addr, loop_addr; int32_t a_mode, s_mode, r_mode; uint16_t ar, dr, sr, rr, sl, adsr1, adsr2; } SpuVoiceAttr;
typedef struct { uint32_t mask; int32_t mode; SpuVolume depth; int32_t delay, feedback; } SpuReverbAttr;
static struct { uint32_t end; uint16_t pitch, a1, a2; int16_t l, r; } V[SOM_VOZES]; static uint32_t s_env, s_ecov, s_ruiv; SpuVoiceAttr psyq_spu_v[SOM_VOZES];      /* tudo que o jogo ja disse de cada voz, para os SpuGet* */ static int s_rrel;
__attribute__((weak)) void spu64_anota(int q, uint32_t v) {}
__attribute__((weak)) void spu64_modo(const SpuReverbAttr *a, uint32_t m) {}
__attribute__((weak)) void spu64_enviou(void) {}
uint32_t spu64_onde(void) { return s_env; }
void SpuInit(void) {}
uint32_t SpuSetTransferStartAddr(uint32_t e) { return s_env = e; }
int  SpuSetTransferMode(int m) { return m; }
uint32_t SpuWrite(const uint8_t *d, uint32_t n) { som_ram(s_env, d, n); s_env += n; spu64_enviou(); return n; }
uint32_t SpuWritePartly(const uint8_t *d, uint32_t n) { return SpuWrite(d, n); }
int  SpuIsTransferCompleted(int f) { return 1; }
static uint16_t de_nota(int n, int s) { float x = 4096 * __builtin_exp2f((n - s) / (12.0f * 256)); return x > 0x3FFF ? 0x3FFF : x; }       /* notas em 8.8 */
void SpuSetVoiceAttr(const SpuVoiceAttr *a) {
    uint32_t m = a->mask ? a->mask : ~0u;
    for (int v = 0; v < SOM_VOZES; v++) if (a->voice >> v & 1) {
        SpuVoiceAttr *g = &psyq_spu_v[v]; if (m & 1) g->volume.left = a->volume.left; if (m & 2) g->volume.right = a->volume.right; if (m & 4) g->volmode.left = a->volmode.left; if (m & 8) g->volmode.right = a->volmode.right; if (m & 0x20) g->note = a->note; if (m & 0x40) g->sample_note = a->sample_note;
        if (m & 0x100) g->a_mode = a->a_mode; if (m & 0x200) g->s_mode = a->s_mode; if (m & 0x400) g->r_mode = a->r_mode; if (m & 0x800) g->ar = a->ar; if (m & 0x1000) g->dr = a->dr; if (m & 0x2000) g->sr = a->sr; if (m & 0x4000) g->rr = a->rr; if (m & 0x8000) g->sl = a->sl; if (m & 0x10000) g->loop_addr = a->loop_addr;
        if (m & 1) V[v].l = a->volume.left;
        if (m & 2) V[v].r = a->volume.right;
        if (m & 3) som_volume_direto(v, V[v].l, V[v].r);
        if (m & 0x10 || (m & 0x20 && m & 0x40)) { V[v].pitch = m & 0x10 ? a->pitch : de_nota(a->note, a->sample_note); som_tom(v, V[v].pitch); }
        if (m & 0x80) V[v].end = a->addr;
        uint32_t x = V[v].a1, y = V[v].a2;
        if (m & 0x100 && a->mask) x = (x & 0x7FFF) | (a->a_mode == 5 ? 0x8000 : 0);
        if (m & 0x800 && a->mask) x = (x & 0x80FF) | (a->ar & 127) << 8;
        if (m & 0x1000 && a->mask) x = (x & 0xFF0F) | (a->dr & 15) << 4;
        if (m & 0x8000 && a->mask) x = (x & 0xFFF0) | (a->sl & 15);
        if (m & 0x200 && a->mask) y = (y & 0x3FFF) | (a->s_mode == 3 ? 0x4000 : a->s_mode == 5 ? 0x8000 : a->s_mode == 7 ? 0xC000 : 0);
        if (m & 0x2000 && a->mask) y = (y & 0xE03F) | (a->sr & 127) << 6;
        if (m & 0x400 && a->mask) y = (y & 0xFFDF) | (a->r_mode == 7 ? 0x20 : 0);
        if (m & 0x4000 && a->mask) y = (y & 0xFFE0) | (a->rr & 31);
        if (m & 0x20000) x = a->adsr1;
        if (m & 0x40000) y = a->adsr2;
        V[v].a1 = x; V[v].a2 = y; g->adsr1 = x; g->adsr2 = y; if (m & 0x20000) g->ar = x >> 8 & 127, g->dr = x >> 4 & 15, g->sl = x & 15, g->a_mode = x & 0x8000 ? 5 : 1; if (m & 0x40000) g->sr = y >> 6 & 127, g->rr = y & 31, g->r_mode = y & 0x20 ? 7 : 3, g->s_mode = (y >> 14) * 2 + 1; g->pitch = V[v].pitch; g->addr = V[v].end; if (m & 0x7FF00) som_adsr(v, x, y);
    }
}
void SpuSetKey(int on, uint32_t m) { if (!on) { som_solta(m); return; } for (int v = 0; v < SOM_VOZES; v++) if (m >> v & 1) { if (s_ruiv >> v & 1) som_toca_ruido(v, s_rrel, V[v].l, V[v].r, V[v].a1, V[v].a2); else som_toca_direto(v, som_amostra(V[v].end), V[v].pitch, V[v].l, V[v].r, V[v].a1, V[v].a2); } }
int  SpuSetNoiseClock(int r) { r = r < 0 ? 0 : r > 63 ? 63 : r; s_rrel = r; spu64_anota(3, r); som_ruido_relogio(r); return r; }
uint32_t SpuSetNoiseVoice(int on, uint32_t m) { s_ruiv = on == 8 ? m & 0xFFFFFF : on ? s_ruiv | m : s_ruiv & ~m; spu64_anota(2, s_ruiv); return s_ruiv; }      /* vale a partir da proxima nota */
void SpuSetCommonMasterVolume(int16_t l, int16_t r) { som_mestre((l > r ? l : r) / 16383.0f); }
typedef struct { SpuVolume volume; int32_t reverb, mix; } SpuExtAttr;
typedef struct { uint32_t mask; SpuVolume mvol, mvolmode, mvolx; SpuExtAttr cd, ext; } SpuCommonAttr;
static SpuCommonAttr s_com = { .mvol = { 0x3FFF, 0x3FFF }, .cd = { { 0x7FFF, 0x7FFF }, 0, 1 } }; __attribute__((weak)) void cd64_volume(float e, float d) {}
static void cdvol(void) { float m = s_com.cd.mix ? 1 / 32767.f : 0; cd64_volume(s_com.cd.volume.left * m, s_com.cd.volume.right * m); }
void SpuSetCommonAttr(const SpuCommonAttr *a) {
    uint32_t m = a->mask ? a->mask : ~0u; if (m & 1) s_com.mvol.left = a->mvol.left; if (m & 2) s_com.mvol.right = a->mvol.right; if (m & 3) SpuSetCommonMasterVolume(s_com.mvol.left, s_com.mvol.right);
    if (m & 0x40) s_com.cd.volume.left = a->cd.volume.left; if (m & 0x80) s_com.cd.volume.right = a->cd.volume.right; if (m & 0x100) s_com.cd.reverb = a->cd.reverb; if (m & 0x200) s_com.cd.mix = a->cd.mix; if (m & 0x2C0) cdvol();
}
void SpuGetCommonAttr(SpuCommonAttr *a) { *a = s_com; }
void SpuSetCommonCDMix(int m) { s_com.cd.mix = m; cdvol(); }
void SpuSetCommonCDVolume(int16_t l, int16_t r) { s_com.cd.volume = (SpuVolume){ l, r }; cdvol(); }
void SpuRGetAllKeysStatus(int de, int ate, char *o) { for (int v = de; v <= ate; v++) *o++ = som_estado(v); }
uint32_t SpuRead(uint8_t *d, uint32_t n) { memset(d, 0, n); return n; }
void SpuSetKeyOnWithAttr(const SpuVoiceAttr *a) { SpuSetVoiceAttr(a); SpuSetKey(1, a->voice); }
int  SpuGetKeyStatus(uint32_t b) { return b ? som_estado(__builtin_ctz(b)) : -1; }
void SpuGetAllKeysStatus(char *o) { for (int v = 0; v < SOM_VOZES; v++) o[v] = som_estado(v); }
void SpuGetVoiceEnvelope(int v, int16_t *e) { *e = som_envelope(v); }
void SpuSetVoicePitch(int v, uint16_t p) { if (v >= 0 && v < SOM_VOZES) { psyq_spu_v[v].pitch = V[v].pitch = p; som_tom(v, p); } }
void SpuSetVoiceVolume(int v, int16_t l, int16_t r) { if (v >= 0 && v < SOM_VOZES) { psyq_spu_v[v].volume = (SpuVolume){ l, r }; V[v].l = l; V[v].r = r; som_volume_direto(v, l, r); } }
void SpuSetVoiceStartAddr(int v, uint32_t e) { if (v >= 0 && v < SOM_VOZES) psyq_spu_v[v].addr = V[v].end = e; }
int  SpuSetReverb(int on) { s_eco = on == 1; spu64_anota(0, s_eco); eco(); return on; }
int  SpuSetReverbModeParam(const SpuReverbAttr *a) { uint32_t m = a->mask ? a->mask : ~0u; spu64_modo(a, m); if (m & 1) s_modo = a->mode & 0xFF; if (s_modo > 9) return -1; if (m & 2) s_el = a->depth.left / 32767.0f; if (m & 4) s_er = a->depth.right / 32767.0f; if (s_eco) eco(); return 0; }
int  SpuSetReverbDepth(const SpuReverbAttr *a) { uint32_t m = a->mask ? a->mask : ~0u; spu64_modo(a, m & 6); if (m & 2) s_el = a->depth.left / 32767.0f; if (m & 4) s_er = a->depth.right / 32767.0f; if (s_eco) eco(); return 0; }
uint32_t SpuSetReverbVoice(int on, uint32_t m) { s_ecov = on == 8 ? m & 0xFFFFFF : on ? s_ecov | m : s_ecov & ~m; som_eco_vozes(0xFFFFFF, false); som_eco_vozes(s_ecov, true); spu64_anota(1, s_ecov); return s_ecov; }     /* 8 = SPU_BIT */
int  SpuReserveReverbWorkArea(int on) { return 1; }
int  SpuClearReverbWorkArea(int m) { return 0; }
#endif
