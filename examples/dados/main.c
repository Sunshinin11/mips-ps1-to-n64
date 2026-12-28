/* mostra as texturas convertidas no computador (tim.py) e confere se a conversao na hora de carregar (cor64.h) da o mesmo resultado */
#include <libdragon.h>
#include <string.h>
#include "cor64.h"
int main(void) {
    debug_init_isviewer(); debug_init_usblog(); dfs_init(DFS_DEFAULT_LOCATION); display_init(RESOLUTION_320x240, DEPTH_16_BPP, 3, GAMMA_NONE, FILTERS_RESAMPLE); rdpq_init();
    sprite_t *bola = sprite_load("rom:/bola.sprite"), *cores = sprite_load("rom:/cores.sprite"); uint16_t *pal = asset_load("rom:/bola.pal", NULL);
    int n; uint8_t *t = asset_load("rom:/bola.tim", &n); uint16_t p[32]; static uint8_t px[2048];
    cor64_paleta(p, t + 20, 32); cor64_ci4(px, t + 8 + 12 + 64 + 12, 2048); surface_t s = sprite_get_pixels(bola);
    debugf("RESULTADO paletas %s, imagem %s\n", memcmp(p, pal, 64) ? "DIFERENTES" : "iguais", memcmp(px, s.buffer, 2048) ? "DIFERENTE" : "igual"); data_cache_hit_writeback(pal, 64);
    for (;;) {
        rdpq_attach_clear(display_get(), NULL); rdpq_set_mode_standard(); rdpq_mode_alphacompare(1); rdpq_sprite_blit(cores, 40, 40, &(rdpq_blitparms_t){ .scale_x = 2, .scale_y = 2 });
        rdpq_sprite_blit(bola, 130, 40, NULL);
        rdpq_set_mode_standard(); rdpq_mode_alphacompare(1); rdpq_mode_tlut(TLUT_RGBA16); rdpq_tex_upload_tlut(pal + 16, 0, 16); surface_t q = s; rdpq_tex_upload(TILE0, &q, NULL); rdpq_texture_rectangle(TILE0, 210, 40, 274, 104, 0, 0);     /* a mesma imagem com a segunda paleta */
        rdpq_detach_show();
    }
}
