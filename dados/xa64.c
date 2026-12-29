#include <libdragon.h>
#include <stdio.h>
#include "xa64.h"
#include "som64.h"
typedef struct { uint32_t ini, fim, ms; uint8_t arq, can; uint16_t num; } Grav;
_Static_assert(sizeof(Grav) == 16, "a tabela do arquivo e usada no lugar");
static const Grav *s_g, *s_t; static int s_n; static char s_p[48]; static float s_v = 1, s_mix = 1; static uint64_t s_mudo;      /* gravacao fora da ROM: toca calada, no mesmo tempo, para o jogo seguir como no PS1 */
void xa64_init(const char *p) {
    char b[64]; snprintf(s_p, sizeof s_p, "%s", p); snprintf(b, sizeof b, "%s/xa.tab", p); uint32_t *t = asset_load(b, NULL);
    assertf(t[0] == 0x58415431, "xa64: %s nao foi feita por xa.py", b); s_n = t[1]; s_g = (const Grav *)(t + 2);
}
bool xa64_toca(int l, int arq, int can) {
    const Grav *m = NULL; uint32_t d = 33;                          /* o jogo pode apontar para antes do primeiro setor do canal: os canais se revezam a cada 8, 16 ou 32 */
    for (int i = 0; i < s_n; i++) {
        const Grav *g = &s_g[i]; if ((arq >= 0 && g->arq != arq) || (can >= 0 && g->can != can) || (uint32_t)l > g->fim) continue;
        uint32_t q = (uint32_t)l < g->ini ? g->ini - l : 0; if (q < d) { d = q; m = g; }
    }
    if (!m) { debugf("xa64: nada no setor %d, arquivo %d, canal %d\n", l, arq, can); xa64_para(); return false; }
    char b[64]; snprintf(b, sizeof b, "%s/%03d.wav64", s_p, m->num); s_t = m;
    float ini = (uint32_t)l > m->ini && m->fim > m->ini ? (float)(l - m->ini) / (m->fim - m->ini) * m->ms / 1000 : 0; s_mudo = 0;
    FILE *f = fopen(b, "rb"); if (f) { fclose(f); return som_musica(b, ini, s_v * s_mix); }
    debugf("xa64: %s nao esta na ROM: o trecho passa calado\n", b); som_musica_para(); s_mudo = get_ticks_ms() - (uint64_t)(ini * 1000); return true;
}
void xa64_para(void) { som_musica_para(); s_t = NULL; s_mudo = 0; }
static float tempo(void) { if (!s_mudo) return som_musica_tempo(); uint32_t d = get_ticks_ms() - s_mudo; return d < s_t->ms ? d / 1000.f : -1; }
void xa64_volume(float v) { s_v = v; som_musica_vol(v * s_mix); }
int xa64_setor(void) { float t = s_t ? tempo() : -1; if (t < 0) return -1; float p = t * 1000 / (s_t->ms ? s_t->ms : 1); return s_t->ini + (int)((s_t->fim - s_t->ini) * (p > 1 ? 1 : p)); }
/* ganchos do psyq64.c */
void cd64_toca(int l, int arq, int can) { if (l < 0) xa64_para(); else xa64_toca(l, arq, can); }
int cd64_setor(void) { return xa64_setor(); }
void cd64_volume(float e, float d) { s_mix = e > d ? e : d; if (s_mix > 1) s_mix = 1; som_musica_vol(s_v * s_mix); }      /* CdMix e DsMix */
