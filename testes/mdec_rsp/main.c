/* mdec_rsp: as mesmas imagens abertas pela CPU e pelo RSP (dados/rsp_mdec64.S), ponto a ponto. Cada cor de 5 bits pode sair no maximo 1 passo diferente (o RSP
 * guarda mais fracao). Sem arquivos na pasta imagens/, usa listas sorteadas. Resultado no log do emulador. */
#include <libdragon.h>
#include <string.h>
#include <stdlib.h>
#include <malloc.h>
#include "libpress.h"
extern bool mdec64_sem_rsp; void mdec64_lista_ps1(const void *, int), mdec64_tira_ps1(void *, int);
static uint32_t s_r = 1; static uint32_t sorte(void) { s_r ^= s_r << 13; s_r ^= s_r >> 17; return s_r ^= s_r << 5; }
static long pontos, iguais, errados; static int pior; static uint64_t tc, tr;
static void compara(const uint32_t *lista, int blocos, const char *nome, bool ps1, int modo) {
    int n = blocos * 512; uint16_t *a = memalign(16, n), *b = memalign(16, n + 16); 
    for (int v = 0; v < 2; v++) {
        mdec64_sem_rsp = !v; void *d = v ? b : a; if (ps1) mdec64_lista_ps1(lista, modo); else DecDCTin(lista, modo);
        uint32_t t = TICKS_READ(); for (int k = 0; k < blocos; k += 15) { int m = blocos - k < 15 ? blocos - k : 15; if (ps1) mdec64_tira_ps1((char *)d + k * 512, m * 128); else DecDCTout((char *)d + k * 512, m * 128); }
        *(v ? &tr : &tc) += TICKS_SINCE(t);
    }
    long e = 0; for (int i = 0; i < n / 2; i++) {
        uint16_t x = a[i], y = b[i]; if (!ps1) x = __builtin_bswap16(x), y = __builtin_bswap16(y); int m = (x ^ y) & 0x8000 ? 99 : 0;
        for (int k = 0; k < 15; k += 5) { int f = abs((x >> k & 31) - (y >> k & 31)); if (f > m) m = f; }
        pontos++; if (!m) iguais++; if (m > 1) { if (!e++) debugf("%s: ponto %d, cpu %04x rsp %04x\n", nome, i, x, y); } if (m > pior) pior = m;
    }
    errados += e; free(a); free(b);
}
int main(void) {
    debug_init_isviewer(); debug_init_usblog(); dfs_init(DFS_DEFAULT_LOCATION); rspq_init(); static uint32_t l[1 << 15]; uint16_t *h = (uint16_t *)l; int im = 0;
    char nm[16]; for (int i = 0; i < 100; i++) {       /* imagens/00.bs, 01.bs...: fundos de 320x240 de um jogo seu */
        char c[64]; int t; snprintf(nm, sizeof nm, "%02d.bs", i); snprintf(c, sizeof c, "/imagens/%s", nm); int h = dfs_open(c); if (h < 0) break; dfs_close(h); snprintf(c, sizeof c, "rom:/imagens/%s", nm); void *f = asset_load(c, &t); DecDCTReset(0); if (DecDCTvlc(f, l)) { debugf("%s: nao abriu\n", nm); free(f); continue; }
        compara(l, 300, nm, false, 0); for (int i = 1; i < (1 << 15); i++) l[i] = l[i] >> 16 | l[i] << 16; compara(l, 300, nm, true, im & 1 ? 2 : 0); free(f); im++;
    }
    for (int j = 0; j < 40; j++) {       /* blocos sorteados: vazios, so o primeiro coeficiente, corridas compridas, lista que acaba no meio */
        int n = 0, bl = 6 * (5 + sorte() % 30), q; uint16_t *p = h + 2; for (int i = 0; i < bl; i++) { q = 1 + sorte() % 20; p[n++] = q << 10 | (((int)(sorte() % 700) - 350) & 0x3FF); int k = 0; while (sorte() % 5 && (k += 1 + (q = sorte() % 9)) < 64) p[n++] = q << 10 | (((int)(sorte() % 31) - 15) & 0x3FF); p[n++] = 0xFE00; if (!(sorte() % 8)) p[n++] = 0xFE00; }
        if (n & 1) p[n++] = 0xFE00; h[0] = 0x3800; h[1] = n / 2; compara(l, bl / 6 + (j & 3), "sorteio", false, j & 2);
    }
    debugf("mdec_rsp: %d imagens, %ld pontos, %ld identicos, %ld errados, pior diferenca %d; CPU %ld ms, RSP %ld ms\n", im, pontos, iguais, errados, pior, (long)TICKS_TO_MS(tc), (long)TICKS_TO_MS(tr)); debugf("%s\n", errados ? "ERRADO" : "certo"); for (;;) {}
}
