#include <libdragon.h>
#include "som64.h"
/* toca uma escala, com um estalo a cada quatro notas; a segunda metade com eco. O banco e lido como o jogo leria: o cabecalho VAB original */
int main(void) {
    static const uint8_t escala[] = { 60, 62, 64, 65, 67, 69, 71, 72 };
    dfs_init(DFS_DEFAULT_LOCATION); display_init(RESOLUTION_320x240, DEPTH_16_BPP, 2, GAMMA_NONE, FILTERS_RESAMPLE); console_init(); debug_init_isviewer();
    som_init(&(SomCfg){ .pasta = "rom:/s" });
    int r = som_banco_abre(0, asset_load("rom:/banco.vab", NULL)); printf("som64: banco %s\n", r < 0 ? "FALHOU" : "aberto"); console_render();
    som_eco(SOM_ECO_ESTUDIO_C, .3f, .3f); som_eco_vozes(0xFFFFFF, false);
    for (int q = 0;; q++) {
        if (q % 480 == 240 || !(q % 480)) som_eco_vozes(0xFFFFFF, q % 480 == 240);
        if (q % 30 == 0) { som_toca(0, 0, 0, 0, escala[q / 30 % 8], 0, 100, 100); if (q % 120 == 0) som_toca(1, 0, 0, 1, 60, 0, 90, 90); }
        if (q % 30 == 22) som_solta(1);
        som_passo(1); uint32_t v = get_ticks(); while (TICKS_SINCE(v) < TICKS_PER_SECOND / 60) som_enche();
    }
}
