#include <libdragon.h>
#include "som64.h"
#include "seq64.h"
/* toca musica.seq (um trecho que repete duas vezes e uma nota que sobe de tom) e, no fim de cada volta, uma vinheta do SEP */
int main(void) {
    dfs_init(DFS_DEFAULT_LOCATION); display_init(RESOLUTION_320x240, DEPTH_16_BPP, 2, GAMMA_NONE, FILTERS_RESAMPLE); console_init(); debug_init_isviewer();
    som_init(&(SomCfg){ .pasta = "rom:/s" }); som_banco_abre(0, asset_load("rom:/banco.vab", NULL));
    int musica = seq_abre(asset_load("rom:/musica.seq", NULL), 0), vinheta[2]; void *sep = asset_load("rom:/vinhetas.sep", NULL); for (int i = 0; i < 2; i++) vinheta[i] = seq_abre_sep(sep, 0, i);
    printf("seq64: musica %d, vinhetas %d e %d\n", musica, vinheta[0], vinheta[1]); console_render(); seq_toca(musica, 1);
    for (int q = 0, v = 0; ; q++) {
        if (!seq_tocando(musica) && !seq_tocando(vinheta[0]) && !seq_tocando(vinheta[1])) { if (v & 1) seq_toca(musica, 1); else seq_toca(vinheta[v / 2 % 2], 1); debugf("quadro %d: %s\n", q, v & 1 ? "musica" : "vinheta"); v++; }
        seq_passo(1); som_passo(1); uint32_t t = get_ticks(); while (TICKS_SINCE(t) < TICKS_PER_SECOND / 60) som_enche();
    }
}
