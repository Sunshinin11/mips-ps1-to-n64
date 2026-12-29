/* mdec ENTRADA.bs LARGURA ALTURA SAIDA.rgb: abre um quadro como o jogo faz, tira por tira */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "libpress.h"
int main(int c, char **v) {
    static uint8_t b[1 << 20], tira[16 * 512 * 3], img[640 * 512 * 3]; static uint32_t rl[1 << 17]; int L = atoi(v[2]), A = atoi(v[3]), x, i, j; FILE *f = fopen(v[1], "rb"); fread(b, 1, sizeof b, f); fclose(f);
    DecDCTReset(0); if (DecDCTvlc(b, rl)) { printf("erro na leitura dos codigos\n"); return 1; }
    DecDCTin(rl, DECDCTMODE_24BPP); for (x = 0; x < L; x += 16) { DecDCTout(tira, 16 * A * 3 / 4); for (j = 0; j < A; j++) for (i = 0; i < 16; i++) memcpy(&img[(j * L + x + i) * 3], &tira[(j * 16 + i) * 3], 3); }
    f = fopen(v[4], "wb"); fwrite(img, 3, L * A, f); fclose(f); return 0;
}
