#include <libdragon.h>
#include <stdio.h>
#include <string.h>
#include "filme64.h"
#include "som64.h"
int filme64_quadros, filme64_ms; static bool (*s_pula)(void); static bool s_solto, s_fim;
static bool botao(void) { joypad_poll(); joypad_buttons_t b = joypad_get_buttons(JOYPAD_PORT_1); return b.start || b.a; }
static void osd(void *x, int q, float t, fmv_control_t *c) {
    filme64_quadros = q + 1; bool a = s_pula();
    if (!a) s_solto = true; else if (s_solto && !s_fim) { s_fim = true; c->stop(c); }      /* botao que ja vinha apertado nao pula */
}
static yuv_blitter_t cheia(void *x, video_info_t *i) { return yuv_blitter_new_fmv(i->width, i->height, display_get_width(), display_get_height(), &(yuv_fmv_parms_t){ .cs = &i->colorspace, .zoom = YUV_ZOOM_NONE, .enable_dithering = true }); }
/* memoria: com pouca, menos telas de reserva em vez de parar o jogo */
static int telas(void) { heap_stats_t h; sys_get_heap_stats(&h); int l = (h.total - h.used) / 1024; debugf("filme64: %d KB livres\n", l); return l > 1700 ? 5 : l > 1200 ? 4 : 3; }
bool filme64_toca(const char *base, bool (*pula)(void)) {
    char v[80], a[80]; snprintf(v, sizeof v, "%s.h264", base); snprintf(a, sizeof a, "%s.wav64", base);
    FILE *f = fopen(v, "rb"); if (!f) return false;
    fclose(f); f = fopen(a, "rb"); bool som = f != NULL; if (f) fclose(f);
    if (som) som_formato(a);
    s_pula = pula ? pula : botao; s_solto = s_fim = false; filme64_quadros = 0; rspq_wait(); som_filme(true); rdpq_init();
    static bool reg; if (!reg) { reg = true; video_register_codec(&h264_codec); }
    int n = telas(); display_init((resolution_t){ .width = 256, .height = 240, .interlaced = INTERLACE_OFF }, DEPTH_16_BPP, n, GAMMA_NONE, FILTERS_RESAMPLE);
    fmv_parms_t p = { .disable_display_init = true, .audio_fn = som ? a : NULL, .audio_mixer_channel = 0, .osd_callback = osd, .create_yuv_blitter = cheia, .decode_ahead_pics = n > 3 ? 4 : 1 };
    uint64_t t = get_ticks_ms(); fmv_play(v, &p); rspq_wait(); filme64_ms = get_ticks_ms() - t; display_close(); som_filme(false); return true;
}
/* o jogo pede o filme pelo setor do CD, como pedia no PS1 (st64.c): se ha um convertido ali (filme.py), ele toca aqui */
__attribute__((weak)) void tela64_solta(void) {}
bool filme64_no_setor(int l) {
    static uint32_t *t; static bool viu; if (!viu) { viu = true; int h = dfs_open("/v/filmes.tab"); if (h >= 0) { dfs_close(h); t = asset_load("rom:/v/filmes.tab", NULL); } }
    if (!t || t[0] != 0x46494C31) return false;
    for (uint32_t i = 0; i < t[1]; i++) if (l >= (int)t[2 + i * 2] && l < (int)t[2 + i * 2] + 300) { char b[32]; snprintf(b, sizeof b, "rom:/v/%02lu", (unsigned long)t[3 + i * 2]); char c[40]; snprintf(c, sizeof c, "/v/%02lu.h264", (unsigned long)t[3 + i * 2]); int h = dfs_open(c); if (h < 0) return false; dfs_close(h); tela64_solta(); return filme64_toca(b, NULL); }
    return false;
}
