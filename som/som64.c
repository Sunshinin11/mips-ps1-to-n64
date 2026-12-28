#include <libdragon.h>
#include <string.h>
#include <stdio.h>
#include <math.h>
#include "som64.h"
#define NIVEIS 4                        /* a amostra e ate tres copias de meia taxa */
#define FMAX 32000.0f                   /* acima disso, troca pela copia de meia taxa */
#define FLIM 64000.0f                   /* o mais depressa que uma amostra sem copia e lida; dai em diante o tom trava */
typedef struct { uint8_t *vh; int ps, nid; const uint8_t *ids; uint8_t vol; } Banco;
typedef struct { int id, ch, fase, env, ac; uint16_t a1, a2; float l, r; uint32_t t; } Voz;       /* fase: 0 parada, 1 ataque, 2 queda, 3 sustenta, 4 solta */
static SomCfg C; static bool s_on, s_mo; static uint32_t s_nk; static float s_mvol = 1;
static uint8_t *s_tab; static const uint8_t *s_niv; static int s_nb, s_ns; static wav64_t **s_wav;
static Banco s_bk[SOM_BANCOS]; static Voz s_v[SOM_VOZES]; static int8_t s_cv[32];
static wav64_t *s_mus; static float s_musv;
static inline uint32_t rd32(const uint8_t *p) { return (uint32_t)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3]; }
static inline int rd16(const uint8_t *p) { return p[0] << 8 | p[1]; }
static inline float ate1(float x) { return x > 1 ? 1 : x; }

/* amostra tocada depressa demais usa uma copia de meia taxa: *hz desce junto e o tom fica igual */
static wav64_t *amostra(int id, float *hz) {
    if (id < 0 || id >= s_ns) return NULL;
    int k = 0; while (*hz > FMAX && k < s_niv[id]) { *hz *= .5f; k++; }
    wav64_t **w = &s_wav[id * NIVEIS + k];
    if (!*w) { char f[64]; if (k) snprintf(f, sizeof f, "%s/%03d%c.wav64", C.pasta, id, 96 + k); else snprintf(f, sizeof f, "%s/%03d.wav64", C.pasta, id); *w = wav64_load(f, NULL); }
    return *w;
}
static bool toca(int v) { return s_v[v].ch >= 0 && s_cv[s_v[v].ch] == v && mixer_ch_playing(s_v[v].ch); }
void som_corta(int v) {
    if (!s_on || v < 0 || v >= SOM_VOZES) return;
    if (s_v[v].ch >= 0 && s_cv[s_v[v].ch] == v) { mixer_ch_stop(s_v[v].ch); s_cv[s_v[v].ch] = -1; }
    s_v[v].ch = -1; s_v[v].fase = 0; s_v[v].id = -1;
}
static int canal(int v) {
    int c = 0; uint32_t m = -1; som_corta(v);
    for (int i = 0; i < C.canais; i++) {
        if (s_cv[i] < 0 || !mixer_ch_playing(i)) { c = i; break; }
        if (s_v[s_cv[i]].t < m) { m = s_v[s_cv[i]].t; c = i; }
    }
    if (s_cv[c] >= 0) som_corta(s_cv[c]);
    s_cv[c] = v; s_v[v].ch = c; s_v[v].t = ++s_nk; return c;
}
/* subida, queda, sustentacao e fim da nota (n amostras a 44100 Hz) */
static void envelope(Voz *p, int n) {
    for (int k = 0; k < 64 && n > 0; k++) {
        int sh, st, ex, dec;
        if (p->fase == 1) { ex = p->a1 >> 15; sh = p->a1 >> 10 & 31; st = 7 - (p->a1 >> 8 & 3); dec = 0; }
        else if (p->fase == 2) { ex = 1; sh = p->a1 >> 4 & 15; st = -8; dec = 1; }
        else if (p->fase == 3) { ex = p->a2 >> 15; dec = p->a2 >> 14 & 1; sh = p->a2 >> 8 & 31; st = dec ? -8 + (p->a2 >> 6 & 3) : 7 - (p->a2 >> 6 & 3); }
        else { ex = p->a2 >> 5 & 1; sh = p->a2 & 31; st = -8; dec = 1; }
        int cy = sh > 11 ? 1 << (sh - 11) : 1;
        if (sh < 11) st *= 1 << (11 - sh);
        if (ex && !dec && p->env > 0x6000) cy <<= 2;
        if (ex && dec) { st = st * p->env >> 15; if (!st && p->env) st = -1; }
        if (p->ac + n < cy) { p->ac += n; return; }
        int m = (p->ac + n) / cy, x = ex && dec ? 1 + 2048 / (-st + 1) : 512;
        if (m > x) m = x;
        n = p->ac + n - m * cy; p->ac = 0;
        if (n < 0) n = 0;
        p->env += st * m;
        if (p->env > 0x7FFF) p->env = 0x7FFF;
        if (p->env < 0) p->env = 0;
        if (p->fase == 1 && p->env == 0x7FFF) p->fase = 2;
        else if (p->fase == 2 && p->env <= ((p->a1 & 15) + 1) * 0x800) p->fase = 3;
        else if (p->fase == 4 && !p->env) return;
    }
}
static void volume(int v) { Voz *p = &s_v[v]; float e = p->env * (C.geral / 32767.0f) * s_mvol; mixer_ch_set_vol(p->ch, ate1(p->l * e), ate1(p->r * e)); }

void som_banco_fecha(int b) { if (b >= 0 && b < SOM_BANCOS && s_bk[b].vh) { free(s_bk[b].vh); s_bk[b].vh = NULL; } }
/* o banco e reconhecido pelo proprio cabecalho: a mesma conta que o vab.py fez */
int som_banco_abre(int b, const void *vh) {
    const uint8_t *h = vh, *ids = NULL; int nid = 0;
    if (!s_on || b < 0 || b >= SOM_BANCOS || memcmp(h, "pBAV", 4)) return -1;
    som_banco_fecha(b);
    int ps = h[18] | h[19] << 8, hs = 0x820 + ps * 512 + 512; uint32_t key = 0x811C9DC5;
    for (int i = 0; i < 32; i++) key = (key ^ h[i]) * 0x01000193;
    for (int i = 0x820; i < hs; i++) key = (key ^ h[i]) * 0x01000193;
    const uint8_t *p = s_tab + 8;
    for (int i = 0; i < s_nb; i++) { int c = rd16(p + 4); if (rd32(p) == key) { ids = p + 6; nid = c; } p += 6 + c * 2; }
    if (!ids) { debugf("som64: banco %d nao foi convertido (chave %08lx)\n", b, (unsigned long)key); return -1; }
    Banco *k = &s_bk[b]; k->vh = malloc(hs); memcpy(k->vh, h, hs); k->ps = ps; k->ids = ids; k->nid = nid; k->vol = h[24];
    /* so ficam abertas as amostras dos bancos em uso */
    uint8_t *use = calloc(1, s_ns + 1);
    for (int j = 0; j < SOM_BANCOS; j++) if (s_bk[j].vh) for (int q = 0; q < s_bk[j].nid; q++) { int i = rd16(s_bk[j].ids + q * 2); if (i < s_ns) use[i] = 1; }
    for (int i = 0; i < s_ns * NIVEIS; i++) if (s_wav[i] && !use[i / NIVEIS]) {
        for (int v = 0; v < SOM_VOZES; v++) if (s_v[v].id == i / NIVEIS) som_corta(v);
        wav64_close(s_wav[i]); s_wav[i] = NULL;
    }
    free(use); return b;
}
static const uint8_t *tom(int b, int prog, int tone, int *mv, int *mp) {
    if (b < 0 || b >= SOM_BANCOS || !s_bk[b].vh || prog < 0 || prog > 127 || tone < 0 || tone > 15) return NULL;
    Banco *k = &s_bk[b]; int pi = 0; const uint8_t *pr = k->vh + 32 + prog * 16;
    if (tone >= pr[0]) return NULL;
    for (int i = 0; i < prog; i++) if (k->vh[32 + i * 16]) pi++;
    if (pi >= k->ps) return NULL;
    *mv = pr[1]; *mp = pr[4]; return k->vh + 0x820 + pi * 512 + tone * 32;
}
int som_tons(int b, int prog, int t, int *lo, int *hi) { int a, c; const uint8_t *q = tom(b, prog, t, &a, &c); if (!q) return 0; *lo = q[6]; *hi = q[7]; return 1; }
int som_toca_nota(int v, int b, int prog, int tn, int note, int fine, float vol, int pan) {
    int mv, mp; const uint8_t *t;
    if (!s_on || v < 0 || v >= SOM_VOZES || !(t = tom(b, prog, tn, &mv, &mp))) return -1;
    Banco *k = &s_bk[b]; int vag = t[22] | t[23] << 8;
    if (vag <= 0 || vag >= k->nid) return -1;
    int id = rd16(k->ids + vag * 2), fi = (fine + t[5]) / 8, st = note + 60 - t[4];
    if (fi >= 16) { st++; fi -= 16; }
    float hz = 44100.0f * exp2f((st * 16 + fi) / 192.0f - 5); wav64_t *w = amostra(id, &hz);
    if (!w) return -1;
    if (hz > FLIM) hz = FLIM;
    vol = vol * k->vol * mv * t[2] / (127.0f * 127 * 127 * 127); float L = vol, R = vol; int pp[3] = { t[3], mp, pan };
    for (int i = 0; i < 3; i++) if (pp[i] < 64) R = R * pp[i] / 63; else L = L * (127 - pp[i]) / 63;
    if (s_mo) L = R = L > R ? L : R;
    int c = canal(v); Voz *p = &s_v[v];
    p->id = id; p->l = L * L; p->r = R * R; p->a1 = t[16] | t[17] << 8; p->a2 = t[18] | t[19] << 8; p->env = p->ac = 0; p->fase = 1;
    envelope(p, 400); w->wave.frequency = hz; volume(v); wav64_play(w, c);
    mixer_ch_set_freq(c, hz); return v;                 /* a mesma amostra no mesmo canal ficaria com o tom da vez anterior */
}
int som_toca(int v, int b, int prog, int tn, int note, int fine, int l, int r) {
    if (l < 0) l = 0;
    if (r < 0) r = 0;
    return som_toca_nota(v, b, prog, tn, note, fine, l > r ? l : r, l == r ? 64 : r > l ? 127 - (l << 6) / r : (r << 6) / l);
}
void som_volume(int v, int l, int r) { if (v < 0 || v >= SOM_VOZES) return; s_v[v].l = l * 129 / 16383.0f; s_v[v].r = r * 129 / 16383.0f; if (s_on && toca(v)) volume(v); }
void som_solta(uint32_t m) { for (int v = 0; v < SOM_VOZES; v++) if (m >> v & 1 && s_v[v].fase) s_v[v].fase = 4; }
int som_estado(int v) { return v < 0 || v >= SOM_VOZES || !s_v[v].fase ? 0 : s_v[v].fase == 4 ? 3 : 1; }
void som_queda(uint32_t m, int t) { for (int v = 0; v < SOM_VOZES; v++) if (m >> v & 1) s_v[v].a2 = (s_v[v].a2 & ~31) | (t & 31); }
void som_mono(bool m) { s_mo = m; }
void som_mestre(float v) { s_mvol = v; som_musica_vol(s_musv); }

/* o conversor arredonda o arquivo para um numero par de amostras; com sobra depois do ponto de volta o decodificador lia alem do fim */
bool som_musica(const char *arq, float ini, float vol) {
    som_musica_para(); if (!s_on) return false;
    wav64_t *w = wav64_load(arq, NULL);
    if (w->wave.loop_len && w->wave.loop_end && w->wave.loop_end < w->wave.len) { w->wave.len = w->wave.loop_end & ~1; w->wave.loop_len &= ~1; w->wave.loop_end = 0; }
    s_mus = w; mixer_ch_set_force_mono(C.canais, s_mo); wav64_play(w, C.canais); if (ini > .16f) wav64_seek(w, C.canais, ini);
    som_musica_vol(vol); return true;
}
void som_musica_vol(float v) { s_musv = v; v = ate1(v * C.geral * s_mvol); if (s_mus) mixer_ch_set_vol(C.canais, v, v); }
void som_musica_para(void) { if (s_mus) { mixer_ch_stop(C.canais); wav64_close(s_mus); s_mus = NULL; } }
bool som_musica_repete(void) { return s_mus && s_mus->wave.loop_len && mixer_ch_playing(C.canais); }
float som_musica_tempo(void) {
    if (!s_mus || !mixer_ch_playing(C.canais)) return -1;
    float f = s_mus->wave.frequency, t = mixer_ch_get_pos(C.canais) / f, fim = s_mus->wave.len / f, volta = s_mus->wave.loop_len / f;
    if (volta > 0) while (t >= fim) t -= volta;
    return t;
}
void som_filme(bool sim) {
    if (!s_on) return;
    if (!sim) { mixer_ch_stop(0); return; }
    som_musica_para(); for (int v = 0; v < SOM_VOZES; v++) som_corta(v);
    mixer_ch_set_vol(0, C.geral, C.geral);
}

void som_init(const SomCfg *c) {
    C = *c; if (!C.taxa) C.taxa = 32000; if (!C.canais) C.canais = 16; if (!C.geral) C.geral = .7f;
    assertf(C.canais <= 30, "som64: no maximo 30 canais");
    audio_init(C.taxa, 4); mixer_init(C.canais + 2); wav64_init_compression(2);
    for (int i = 0; i < C.canais; i++) { mixer_ch_set_limits(i, 16, FLIM, 0); s_cv[i] = -1; }
    for (int i = 0; i < 2; i++) mixer_ch_set_limits(C.canais + i, 16, 48000, 0);
    for (int i = 0; i < SOM_VOZES; i++) s_v[i].id = s_v[i].ch = -1;
    char f[64]; int n; snprintf(f, sizeof f, "%s/bancos.tab", C.pasta); s_tab = asset_load(f, &n);
    s_nb = rd32(s_tab); s_ns = rd32(s_tab + 4); s_niv = s_tab + n - s_ns; s_wav = calloc(s_ns * NIVEIS, sizeof *s_wav); s_on = true;
}
void som_enche(void) { if (s_on) mixer_try_play(); }
void som_passo(int n) {
    static uint32_t antes; uint32_t agora = TICKS_READ(); int t = n > 0 ? n * 735 : TICKS_DISTANCE(antes, agora) / (TICKS_PER_SECOND / 44100);
    antes = agora; if (!s_on) return;
    if (t > 6 * 735) t = 6 * 735;
    for (int v = 0; v < SOM_VOZES; v++) {
        Voz *p = &s_v[v]; if (!p->fase) continue;
        if (!toca(v)) { som_corta(v); continue; }
        envelope(p, t); if (p->fase == 4 && !p->env) som_corta(v); else volume(v);
    }
    som_enche();
}
