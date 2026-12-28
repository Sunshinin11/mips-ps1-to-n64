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
bool filme64_toca(const char *base, bool (*pula)(void)) {
    char v[80], a[80]; snprintf(v, sizeof v, "%s.h264", base); snprintf(a, sizeof a, "%s.wav64", base);
    FILE *f = fopen(v, "rb"); if (!f) return false;
    fclose(f); f = fopen(a, "rb"); bool som = f != NULL; if (f) fclose(f);
    s_pula = pula ? pula : botao; s_solto = s_fim = false; filme64_quadros = 0; rspq_wait(); som_filme(true); rdpq_init();
    static bool reg; if (!reg) { reg = true; video_register_codec(&h264_codec); }
    display_init((resolution_t){ .width = 256, .height = 240, .interlaced = INTERLACE_OFF }, DEPTH_16_BPP, 5, GAMMA_NONE, FILTERS_RESAMPLE);
    fmv_parms_t p = { .disable_display_init = true, .audio_fn = som ? a : NULL, .audio_mixer_channel = 0, .osd_callback = osd, .create_yuv_blitter = cheia, .decode_ahead_pics = 4 };
    uint64_t t = get_ticks_ms(); fmv_play(v, &p); rspq_wait(); filme64_ms = get_ticks_ms() - t; display_close(); som_filme(false); return true;
}
