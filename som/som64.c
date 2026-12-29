#include <libdragon.h>
#include <malloc.h>
#include <string.h>
#include <stdio.h>
#include <math.h>
#include "som64.h"
#define NIVEIS 4                        /* a amostra e ate tres copias de meia taxa */
#define FMAX 32000.0f                   /* acima disso, troca pela copia de meia taxa */
#define FLIM 96000.0f                   /* o mais depressa que uma amostra sem copia e lida; dai em diante o tom trava */
typedef struct { uint8_t *vh; int ps, nid; const uint8_t *ids; uint8_t vol; uint8_t *vb; int vbn, vbp; } Banco;       /* sem ids: banco que nao foi convertido, tocado de vb */
typedef struct { int id, ch, fase, env, ac, niv; uint16_t a1, a2; float l, r, hz; uint32_t t; bool eco; } Voz;       /* fase: 0 parada, 1 ataque, 2 queda, 3 sustenta, 4 solta */
static SomCfg C; static bool s_on, s_mo; static uint32_t s_nk; static float s_mvol = 1;
static uint8_t *s_tab; static const uint8_t *s_niv; static int s_nb, s_ns; static wav64_t **s_wav;
static uint32_t s_ecof, s_ecoq;     /* vozes com eco fixado pelo jogo: quais, e com que valor */
__attribute__((weak)) void eco64_canal(int ch, bool sim) {}      /* eco64.c */
__attribute__((weak)) void snd64_passo(int n) {}      /* psyq_som2.c */
__attribute__((weak)) void eco64_passo(uint32_t us) {}
__attribute__((weak)) bool som_eco(int m, float e, float d) { return false; }
__attribute__((weak)) void som_eco_forca(float e, float d) {}
static Banco s_bk[SOM_BANCOS]; static Voz s_v[SOM_VOZES]; static int8_t s_cv[32];
static wav64_t *s_mus; static float s_musv;
static inline uint32_t rd32(const uint8_t *p) { return (uint32_t)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3]; }
static inline int rd16(const uint8_t *p) { return p[0] << 8 | p[1]; }
static inline float ate1(float x) { return x > 1 ? 1 : x; }

/* amostra tocada depressa demais usa uma copia de meia taxa: *hz desce junto e o tom fica igual */
static wav64_t *amostra(int id, float *hz, int *niv) {
    if (id < 0 || id >= s_ns) return NULL;
    int k = 0; while (*hz > FMAX && k < s_niv[id]) { *hz *= .5f; k++; }
    *niv = k;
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
static void volume(int v) { Voz *p = &s_v[v]; float e = p->env * (C.geral / 32767.0f) * s_mvol, l = p->l * e, r = p->r * e; mixer_ch_set_vol(p->ch, l < -1 ? -1 : ate1(l), r < -1 ? -1 : ate1(r)); }

/* amostra que o vab.py nao converteu: a memoria de som fica guardada como o jogo a mandou e o processador a abre enquanto toca (perto de 0,5% por voz).
 * Assim todo jogo tem som sem conversao previa; converter continua valendo a pena, porque ai quem abre e o RSP */
#define VIVA 0x10000
static void sai_cache(void *p, int n) { uintptr_t a = (uintptr_t)p & ~15; data_cache_hit_writeback((void *)a, (((uintptr_t)p + n + 15) & ~15) - a); }
static uint8_t *s_viva; static struct { waveform_t w; const uint8_t *ini, *a, *volta, *lim; int h1, h2, tem; bool fim; int16_t b[28]; } s_vi[SOM_VOZES];
static void viva_le(void *ctx, samplebuffer_t *sb, int pos, int n, bool pula) {
    static const int8_t F1[5] = { 0, 60, 115, 98, 122 }, F2[5] = { 0, 0, -52, -55, -60 }; typeof(&s_vi[0]) p = ctx; int16_t *o = samplebuffer_append(sb, n);
    if (pula || !pos) { p->a = p->volta = p->ini; p->h1 = p->h2 = p->tem = 0; p->fim = false; }
    while (n > 0) {
        if (!p->tem) {
            if (p->fim) { memset(o, 0, n * 2); return; }
            const uint8_t *q = p->a; if (q + 16 > p->lim) { p->fim = true; continue; } int sh = q[0] & 15, f = q[0] >> 4, a = p->h1, b = p->h2; if (sh > 12) sh = 9; if (f > 4) f = 4; if (q[1] & 4) p->volta = p->a; int x = F1[f], y = F2[f];
            for (int k = 0; k < 28; k++) { int s = (int16_t)((q[2 + k / 2] >> (k & 1) * 4) << 12) >> sh; s += (a * x + b * y + 32) >> 6; s = s < -32768 ? -32768 : s > 32767 ? 32767 : s; b = a; a = s; p->b[k] = s; }
            p->h1 = a; p->h2 = b; p->tem = 28; p->a += 16; if (q[1] & 1) { if (q[1] & 2) p->a = p->volta; else p->fim = true; }
        }
        int k = p->tem < n ? p->tem : n; memcpy(o, p->b + 28 - p->tem, k * 2); o += k; n -= k; p->tem -= k;
    }
}
/* o mesmo, no RSP (rsp_viva64.S): a CPU so segue os avisos de volta e de fim de cada bloco. Resultado identico (testes/viva) */
DEFINE_RSP_UCODE(rsp_viva64);
#define VIVA_N 4                        /* blocos por entrega */
static uint32_t s_vid; static uint8_t s_ve[SOM_VOZES][16] __attribute__((aligned(16))), s_vz[16] __attribute__((aligned(16)));
static void viva_rsp(void *ctx, samplebuffer_t *sb, int pos, int n, bool pula) {
    typeof(&s_vi[0]) p = ctx; uint32_t est = PhysicalAddr(s_ve[p - s_vi]);
    if (pula || !pos) { p->a = p->volta = p->ini; p->fim = false; p->h1 = 0x100; }
    rspq_highpri_begin();
    for (; n > 0; n -= VIVA_N * 28) {
        uint32_t o = PhysicalAddr(samplebuffer_append(sb, VIVA_N * 28));
        for (int k = 0; k < VIVA_N;) {                                          /* blocos seguidos vao numa ordem so */
            const uint8_t *de = p->a; int m = 0;
            while (k + m < VIVA_N && !p->fim) {
                const uint8_t *q = p->a; if (q + 16 > p->lim) { p->fim = true; break; }
                int f = q[1]; if (f & 4) p->volta = q; p->a += 16; m++;
                if (f & 1) { if (f & 2) p->a = p->volta; else p->fim = true; break; }
            }
            if (m) rspq_write(s_vid, 0, m | p->h1, PhysicalAddr(de), o + k * 56, est);
            else { m = VIVA_N - k; for (int i = 0; i < m; i++) rspq_write(s_vid, 0, 0x101, PhysicalAddr(s_vz), o + (k + i) * 56, est); }      /* acabou: silencio */
            p->h1 = 0; k += m;
        }
    }
    rspq_highpri_end();
}
static void viva(int v, int c, const uint8_t *ini, const uint8_t *lim, float hz) {
    typeof(&s_vi[0]) p = &s_vi[v]; bool rsp = s_vid && !((uintptr_t)ini & 7); p->ini = p->a = p->volta = ini; p->lim = lim; p->h1 = p->h2 = p->tem = 0; p->fim = false;
    p->w = (waveform_t){ .name = "viva", .bits = 16, .channels = 1, .frequency = hz, .len = WAVEFORM_UNKNOWN_LEN, .read = rsp ? viva_rsp : viva_le, .rsp_written = rsp, .append_units = rsp ? VIVA_N * 28 : 0, .ctx = p }; mixer_ch_play(c, &p->w);
}
void som_banco_fecha(int b) { if (b >= 0 && b < SOM_BANCOS && s_bk[b].vh) { for (int v = 0; s_bk[b].vb && v < SOM_VOZES; v++) if (s_v[v].id >= VIVA && s_vi[v].ini >= s_bk[b].vb && s_vi[v].ini < s_bk[b].vb + s_bk[b].vbn) som_corta(v); free(s_bk[b].vh); free(s_bk[b].vb); s_bk[b].vh = s_bk[b].vb = NULL; } }
/* banco que nao passou pelo vab.py: quantos bytes de amostras ainda faltam, e a entrega deles (SsVabTransBody) */
int som_banco_falta(int b) { return b >= 0 && b < SOM_BANCOS && s_bk[b].vb ? s_bk[b].vbn - s_bk[b].vbp : 0; }
void som_banco_corpo(int b, const void *d, int n) { int f = som_banco_falta(b); if (n > f) n = f; if (n > 0) { memcpy(s_bk[b].vb + s_bk[b].vbp, d, n); sai_cache(s_bk[b].vb + s_bk[b].vbp, n); s_bk[b].vbp += n; } }
static int vag_pos(const Banco *k, int g) { const uint8_t *t = k->vh + 0x820 + k->ps * 512; int o = 0; for (int i = 1; i < g; i++) o += (t[i * 2] | t[i * 2 + 1] << 8) * 8; return o; }
bool som_banco_usado(int b) { return b >= 0 && b < SOM_BANCOS && s_bk[b].vh; }
/* o banco e reconhecido pelo proprio cabecalho: a mesma conta que o vab.py fez */
int som_banco_abre(int b, const void *vh) {
    const uint8_t *h = vh, *ids = NULL; int nid = 0;
    if (!s_on || b < 0 || b >= SOM_BANCOS || memcmp(h, "pBAV", 4)) return -1;
    som_banco_fecha(b);
    int ps = h[18] | h[19] << 8, hs = 0x820 + ps * 512 + 512; uint32_t key = 0x811C9DC5;
    for (int i = 0; i < 32; i++) key = (key ^ h[i]) * 0x01000193;
    for (int i = 0x820; i < hs; i++) key = (key ^ h[i]) * 0x01000193;
    const uint8_t *p = s_tab ? s_tab + 8 : NULL;
    for (int i = 0; i < s_nb; i++) { int c = rd16(p + 4); if (rd32(p) == key) { ids = p + 6; nid = c; } p += 6 + c * 2; }
    Banco *k = &s_bk[b]; k->vh = malloc(hs); memcpy(k->vh, h, hs); k->ps = ps; k->ids = ids; k->nid = nid; k->vol = h[24]; k->vb = NULL; if (!ids) { k->nid = 256; k->vbn = vag_pos(k, 256); k->vbp = 0; k->vb = calloc(1, k->vbn + 16); if (k->vb) sai_cache(k->vb, k->vbn + 16); if (!k->vb) { debugf("som64: sem memoria para o banco %d (%d KB)\n", b, k->vbn / 1024); k->vbn = 0; } }
    /* so ficam abertas as amostras dos bancos em uso */
    uint8_t *use = calloc(1, s_ns + 1);
    for (int j = 0; j < SOM_BANCOS; j++) if (s_bk[j].vh && s_bk[j].ids) for (int q = 0; q < s_bk[j].nid; q++) { int i = rd16(s_bk[j].ids + q * 2); if (i < s_ns) use[i] = 1; }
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
/* volume e posicao: o da nota, do tom, do programa e do banco, com as contas da libsnd */
static void lados(const Banco *k, const uint8_t *t, int mv, int mp, float vol, int pan, int pt, float e, float d, float *l, float *r) {
    vol = vol * k->vol * mv * t[2] / (127.0f * 127 * 127 * 127); float L = vol * e, R = vol * d; int pp[3] = { pt, mp, pan };
    for (int i = 0; i < 3; i++) if (pp[i] < 64) R = R * pp[i] / 63; else L = L * (127 - pp[i]) / 63;
    if (s_mo) L = R = L > R ? L : R;
    *l = L; *r = R;
}
const uint8_t *som_tom_dados(int b, int prog, int tn) { int a, c; return tom(b, prog, tn, &a, &c); }
void som_volume_programa(int b, int prog, int v) { if (b >= 0 && b < SOM_BANCOS && s_bk[b].vh && prog >= 0 && prog < 128) s_bk[b].vh[33 + prog * 16] = v; }
void som_ajusta(int v, int b, int prog, int tn, float vol, int pan, float e, float d) {
    int mv, mp; const uint8_t *t; if (!s_on || v < 0 || v >= SOM_VOZES || !toca(v) || !(t = tom(b, prog, tn, &mv, &mp))) return;
    float L, R; lados(&s_bk[b], t, mv, mp, vol, pan, s_bk[b].vh[0x820 + tn * 32 + 3], e, d, &L, &R); s_v[v].l = L * L; s_v[v].r = R * R; volume(v);
}
void som_dobra(int v, float st) { if (!s_on || v < 0 || v >= SOM_VOZES || !toca(v)) return; float hz = s_v[v].hz * exp2f(st / 12), m = 176400.0f / (1 << s_v[v].niv); if (hz > m) hz = m;
    mixer_ch_set_freq(s_v[v].ch, hz > FLIM ? FLIM : hz); }
int som_toca_nota(int v, int b, int prog, int tn, int note, int fine, float vol, int pan) {
    int mv, mp; const uint8_t *t;
    if (!s_on || v < 0 || v >= SOM_VOZES || !(t = tom(b, prog, tn, &mv, &mp))) return -1;
    Banco *k = &s_bk[b]; int vag = t[22] | t[23] << 8;
    if (vag <= 0 || vag >= k->nid) return -1;
    int id = k->ids ? rd16(k->ids + vag * 2) : VIVA, fi = (fine + t[5]) / 8, st = note + 60 - t[4];
    if (fi >= 16) { st++; fi -= 16; }
    float hz = 44100.0f * exp2f((st * 16 + fi) / 192.0f - 5); if (hz > 176400) hz = 176400;        /* o chip trava em 4 vezes */
    int nv = 0; wav64_t *w = id == VIVA ? NULL : amostra(id, &hz, &nv);
    if (!w && (id != VIVA || !k->vb)) return -1;
    if (hz > FLIM) hz = FLIM;
    float L, R; lados(k, t, mv, mp, vol, pan, t[3], 1, 1, &L, &R);
    int c = canal(v); Voz *p = &s_v[v];
    p->id = id; p->niv = nv; p->eco = s_ecof >> v & 1 ? s_ecoq >> v & 1 : t[1] >> 2 & 1; eco64_canal(c, p->eco); p->hz = hz; p->l = L * L; p->r = R * R; p->a1 = t[16] | t[17] << 8; p->a2 = t[18] | t[19] << 8; p->env = p->ac = 0; p->fase = 1;
    envelope(p, 400); volume(v); if (id == VIVA) viva(v, c, k->vb + vag_pos(k, vag), k->vb + k->vbn, hz); else { w->wave.frequency = hz; wav64_play(w, c); }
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
static float s_mdito = 1; static bool s_mudo; static void mestre(void) { s_mvol = s_mudo ? 0 : s_mdito; som_musica_vol(s_musv); }
void som_mestre(float v) { s_mdito = v; mestre(); }
void som_mudo(bool m) { s_mudo = m; mestre(); }
uint8_t *som_banco_dados(int b) { return som_banco_usado(b) ? s_bk[b].vh : NULL; }
void som_banco_volume(int b, int v) { if (som_banco_usado(b)) s_bk[b].vol = s_bk[b].vh[24] = v; }

void som_eco_vozes(uint32_t m, bool sim) {
    s_ecof |= m; s_ecoq = sim ? s_ecoq | m : s_ecoq & ~m;
    for (int v = 0; v < SOM_VOZES; v++) if (m >> v & 1 && s_v[v].fase) { s_v[v].eco = sim; if (s_v[v].ch >= 0) eco64_canal(s_v[v].ch, sim); }
}

/* ---- voz por tom direto. A memoria de som do PS1 nao existe aqui: de cada envio do jogo fica so a lista "neste endereco comeca a amostra N" */
typedef struct { uint32_t h, bytes; uint16_t id, nada; } Solta;
_Static_assert(sizeof(Solta) == 12, "a tabela do arquivo e usada no lugar");
#define RAM_MAX 512
static const Solta *s_so; static int s_nso; static struct { uint32_t end; int16_t id; } s_r[RAM_MAX]; static int s_nr;
static struct { uint32_t end, ini, h, n; int pre, ultima; uint8_t resto[16]; int nresto; } s_x;     /* leitura em andamento: a amostra pode chegar em pedacos */
int som_sem_conversao(void);
static int s_novas; int som_sem_conversao(void) { return s_novas; }
static void ram_poe(uint32_t e, int id) { int i = 0; while (i < s_nr && s_r[i].end != e) i++; if (i == s_nr) { if (s_nr == RAM_MAX) { debugf("som64: amostras demais na memoria de som\n"); return; } s_nr++; } s_r[i].end = e; s_r[i].id = id; }
static void ram_bloco(uint32_t e, const uint8_t *b) {
    uint32_t w[4]; memcpy(w, b, 16);
    if (!s_x.n && !(w[0] | w[1] | w[2] | w[3])) { s_x.pre++; return; }          /* silencio antes da amostra: o jogo pode apontar para ele ou para depois */
    if (!s_x.n) { s_x.ini = e; s_x.h = 0x811C9DC5; }
    for (int i = 0; i < 4; i++) s_x.h = (s_x.h ^ w[i]) * 0x01000193;
    s_x.n += 16; if (!(b[1] & 1)) return;
    int a = 0, z = s_nso - 1, id = -1; while (a <= z) { int m = (a + z) / 2; if (s_so[m].h == s_x.h) { if (s_so[m].bytes == s_x.n) id = s_so[m].id; break; } if (s_so[m].h < s_x.h) a = m + 1; else z = m - 1; }
    if (id < 0 && s_x.n > 16) s_novas++;
    for (int i = 0; id >= 0 && i <= s_x.pre && i < 4; i++) ram_poe(s_x.ini - i * 16, id);
    s_x.n = 0; s_x.pre = 0;
}
void som_ram_pega(void) {
    static bool avisou; if (s_viva) return;
    s_viva = memalign(16, 0x80000); if (s_viva) { memset(s_viva, 0, 0x80000); sai_cache(s_viva, 0x80000); } else if (!avisou) { avisou = true; debugf("som64: sem os 512 KB da memoria de som: as vozes que tocam direto dela ficam mudas\n"); }
}
void som_ram(uint32_t e, const void *d, int n) {
    const uint8_t *b = d; if (!s_on || n <= 0) return;
    som_ram_pega(); if (s_viva && e < 0x80000) { int m = e + n > 0x80000 ? 0x80000 - e : n; memcpy(s_viva + e, d, m); sai_cache(s_viva + e, m); }
    int j = 0; for (int i = 0; i < s_nr; i++) if (s_r[i].end < e || s_r[i].end >= e + n) s_r[j++] = s_r[i];
    s_nr = j; if (e != s_x.end) memset(&s_x, 0, sizeof s_x);
    s_x.end = e + n; uint32_t p = e - s_x.nresto;
    while (n > 0) {
        if (!s_x.nresto && n >= 16) { ram_bloco(p, b); b += 16; n -= 16; p += 16; continue; }
        s_x.resto[s_x.nresto++] = *b++; n--; if (s_x.nresto == 16) { ram_bloco(p, s_x.resto); s_x.nresto = 0; p += 16; }
    }
}
int som_amostra(uint32_t e) { for (int i = 0; i < s_nr; i++) if (s_r[i].end == e) return s_r[i].id; return s_viva && e < 0x80000 ? VIVA | e >> 3 : -1; }
int som_toca_direto(int v, int id, int pitch, int l, int r, uint16_t a1, uint16_t a2) {
    if (!s_on || v < 0 || v >= SOM_VOZES) return -1;
    float hz = (pitch > 0x3FFF ? 0x3FFF : pitch) * (44100.0f / 4096); int nv = 0; wav64_t *w = id >= VIVA ? NULL : amostra(id, &hz, &nv); if (!w && id < VIVA) { som_corta(v); return -1; }
    if (hz > FLIM) hz = FLIM;
    int c = canal(v); Voz *p = &s_v[v]; p->id = id; p->niv = nv; p->eco = s_ecoq >> v & 1; eco64_canal(c, p->eco); p->l = l / 16383.0f; p->r = r / 16383.0f; p->a1 = a1; p->a2 = a2; p->env = p->ac = 0; p->fase = 1;
    envelope(p, 400); volume(v); if (id >= VIVA) viva(v, c, s_viva + (id - VIVA) * 8, s_viva + 0x80000, hz); else { w->wave.frequency = hz; wav64_play(w, c); } mixer_ch_set_freq(c, hz); return v;
}
/* ---- ruido: o mesmo sorteio do chip (registrador de 16 bits), no ritmo do relogio dele */
static uint16_t s_sorte = 1; static int s_rel = -1;
static void ruido_le(void *x, samplebuffer_t *b, int pos, int n, bool pula) { int16_t *p = samplebuffer_append(b, n); uint32_t s = s_sorte; while (n--) { s = (s << 1 | (((s >> 15 ^ s >> 12 ^ s >> 11 ^ s >> 10) & 1) ^ 1)) & 0xFFFF; *p++ = s; } s_sorte = s; }
static waveform_t s_ruido = { .name = "ruido", .bits = 16, .channels = 1, .frequency = 44100, .len = WAVEFORM_UNKNOWN_LEN, .read = ruido_le };
static float ruido_hz(int r) { float h = 44100.0f * (4 + (r & 3)) / (0x20000 >> (r >> 2 & 15)); return h > 44100 ? 44100 : h < 16 ? 16 : h; }
void som_ruido_relogio(int r) { if (r == s_rel) return; s_rel = r; for (int v = 0; v < SOM_VOZES; v++) if (s_v[v].id == -2 && s_on && toca(v)) mixer_ch_set_freq(s_v[v].ch, ruido_hz(r)); }
int som_toca_ruido(int v, int r, int l, int d, uint16_t a1, uint16_t a2) {
    if (!s_on || v < 0 || v >= SOM_VOZES) return -1;
    som_ruido_relogio(r); int c = canal(v); Voz *p = &s_v[v]; p->id = -2; p->niv = 0; p->eco = s_ecoq >> v & 1; eco64_canal(c, p->eco); p->hz = ruido_hz(r); p->l = l / 16383.0f; p->r = d / 16383.0f; p->a1 = a1; p->a2 = a2; p->env = p->ac = 0; p->fase = 1;
    envelope(p, 400); volume(v); mixer_ch_play(c, &s_ruido); mixer_ch_set_freq(c, p->hz); return v;
}
void som_tom(int v, int pitch) { if (v < 0 || v >= SOM_VOZES || !s_on || !toca(v) || s_v[v].id == -2) return;        /* o tom nao mexe no ruido */
    float hz = (pitch > 0x3FFF ? 0x3FFF : pitch) * (44100.0f / 4096) / (1 << s_v[v].niv); mixer_ch_set_freq(s_v[v].ch, hz > FLIM ? FLIM : hz); }
void som_volume_direto(int v, int l, int r) { if (v < 0 || v >= SOM_VOZES) return; s_v[v].l = l / 16383.0f; s_v[v].r = r / 16383.0f; if (s_on && toca(v)) volume(v); }
void som_adsr(int v, uint16_t a1, uint16_t a2) { if (v >= 0 && v < SOM_VOZES) { s_v[v].a1 = a1; s_v[v].a2 = a2; } }
int som_envelope(int v) { return v < 0 || v >= SOM_VOZES || !s_v[v].fase ? 0 : s_v[v].env; }

/* o conversor arredonda o arquivo para um numero par de amostras; com sobra depois do ponto de volta o decodificador lia alem do fim */
/* cada formato comprimido ocupa microcodigo no RSP: so entra quando aparece um arquivo que o usa. Sem compressao e VADPCM nao precisam de nada */
void som_formato(const char *arq) {
    static uint8_t foi; char c[6]; FILE *f = fopen(arq, "rb"); if (!f) return;
    int n = fread(c, 1, 6, f); fclose(f); if (n == 6 && !memcmp(c, "WV64", 4) && c[5] >= 2 && c[5] <= 3 && !(foi >> c[5] & 1)) { foi |= 1 << c[5]; wav64_init_compression(c[5]); }
}
bool som_musica(const char *arq, float ini, float vol) {
    som_musica_para(); if (!s_on) return false;
    som_formato(arq);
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
    audio_init(C.taxa, 4); mixer_init(C.canais + 2);
#ifndef SOM64_SEM_RSP
    if (!s_vid) { s_vid = rspq_overlay_register(&rsp_viva64); data_cache_hit_writeback_invalidate(s_ve, sizeof s_ve); data_cache_hit_writeback(s_vz, 16); }
#endif
    for (int i = 0; i < C.canais; i++) { mixer_ch_set_limits(i, 16, FLIM, 0); s_cv[i] = -1; }
    for (int i = 0; i < 2; i++) mixer_ch_set_limits(C.canais + i, 16, 48000, 0);
    for (int i = 0; i < SOM_VOZES; i++) s_v[i].id = s_v[i].ch = -1;
    char f[64]; int n; snprintf(f, sizeof f, "%s/bancos.tab", C.pasta ? C.pasta : ""); FILE *t = C.pasta ? fopen(f, "rb") : NULL; if (!t) { s_on = true; return; } fclose(t); s_tab = asset_load(f, &n);       /* sem amostras convertidas, tudo toca na hora */
    s_nb = rd32(s_tab); s_ns = rd32(s_tab + 4); s_niv = s_tab + n - s_ns; s_wav = calloc(s_ns * NIVEIS, sizeof *s_wav); s_on = true;
    snprintf(f, sizeof f, "%s/soltas.tab", C.pasta); FILE *q = fopen(f, "rb"); if (q) { fclose(q); s_so = asset_load(f, &n); s_nso = n / sizeof *s_so; }
}
void som_enche(void) { if (s_on) mixer_try_play(); }
void som_passo(int n) {
    static uint32_t antes; uint32_t agora = TICKS_READ(); int t = n > 0 ? n * 735 : TICKS_DISTANCE(antes, agora) / (TICKS_PER_SECOND / 44100);
    antes = agora; if (!s_on) return;
    if (t > 6 * 735) t = 6 * 735;
    for (int v = 0; v < SOM_VOZES; v++) {
        Voz *p = &s_v[v]; if (!p->fase) continue;
        if (!toca(v) || (p->id >= VIVA && s_vi[v].fim && !s_vi[v].tem)) { som_corta(v); continue; }
        envelope(p, t); if (p->fase == 4 && !p->env) som_corta(v); else volume(v);
    }
    snd64_passo(t / 735); eco64_passo((uint32_t)((uint64_t)t * 1000000 / 44100)); som_enche();
}
