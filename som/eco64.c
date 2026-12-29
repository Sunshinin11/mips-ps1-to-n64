/* eco64: liga o eco do RSP (rsp_eco64.S) ao mixer do SDK. So existe custo enquanto ha voz com eco ou eco morrendo. */
#include <libdragon.h>
#include <malloc.h>
#include <string.h>
#include "som64.h"
#include "eco64_plano.h"
DEFINE_RSP_UCODE(rsp_eco64);
/* so existe no SDK corrigido por sdk/aplica.sh. Sem ele o som toca igual, so que sem eco */
extern void mixer_set_send(uint32_t mask, void (*fn)(void *ctx, int nsamples), void *ctx) __attribute__((weak));
static uint32_t s_id, s_mask, s_resta; static EcoPlano *s_p; static void *s_mem; static int s_modo; static bool s_ligado; static float s_e, s_d;
static void manda(void *x, int ns) { rspq_write(s_id, 0, ns, PhysicalAddr(s_p)); }
static void liga(bool sim) { if (sim) mixer_set_send(s_mask, manda, NULL); else if (s_ligado) mixer_set_send(0, NULL, NULL); s_ligado = sim; }
void eco64_canal(int c, bool sim) { uint32_t m = sim ? s_mask | 1u << c : s_mask & ~(1u << c); if (m != s_mask) { s_mask = m; if (s_ligado) liga(true); } }
bool som_eco(int modo, float e, float d) {
    if (modo < 0 || modo > 9) return false;
    if (!mixer_set_send) { static bool foi; if (modo && !foi) { foi = true; debugf("som64: sem eco: rode som/sdk/aplica.sh no SDK\n"); } return !modo; }
    if (modo != s_modo) {
        liga(false); rspq_highpri_sync();
        if (s_mem) { free_uncached(s_mem); s_mem = NULL; }
        s_modo = 0; if (!modo) return true;
        if (!s_id) s_id = rspq_overlay_register(&rsp_eco64);
        if (!s_p) s_p = memalign(16, sizeof *s_p);
        EcoPlano t; uint32_t n = eco_plano(&t, modo, audio_get_frequency() / 2); s_mem = malloc_uncached_aligned(16, n);
        if (!s_mem) { debugf("som64: sem memoria para o eco (%lu bytes)\n", (unsigned long)n); return false; }
        memset(s_mem, 0, n); t.mem = PhysicalAddr(s_mem); data_cache_hit_writeback_invalidate(s_p, sizeof *s_p); *(EcoPlano *)UncachedAddr(s_p) = t; s_modo = modo;
    }
    if (!modo) return true;
    s_e = e; s_d = d; volatile int16_t *v = ((EcoPlano *)UncachedAddr(s_p))->vol; v[0] = (e > 1 ? 1 : e) * 32767; v[1] = (d > 1 ? 1 : d) * 32767; return true;
}
void som_eco_forca(float e, float d) { if (s_modo) som_eco(s_modo, e, d); }
/* o eco segue tocando depois da ultima voz; quatro segundos bastam para o modo mais longo */
void eco64_passo(uint32_t us) {
    if (!s_modo) return;
    bool voz = false; for (int c = 0; c < 32 && !voz; c++) voz = s_mask >> c & 1 && mixer_ch_playing(c);
    if (s_e == 0 && s_d == 0) voz = false, s_resta = 0;
    if (voz) s_resta = 4000000; else s_resta = s_resta > us ? s_resta - us : 0;
    if (!!s_resta != s_ligado) liga(s_resta != 0);
}
