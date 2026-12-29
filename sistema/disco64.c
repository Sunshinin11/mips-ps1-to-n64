#include <libdragon.h>
#include <malloc.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "disco64.h"
static char s_p[32]; static uint32_t s_na; static DiscoArq *s_a;
static int s_fd = -1; static const DiscoArq *s_ab;             /* o arquivo aberto: os jogos leem um setor atras do outro */
static uint8_t *s_int; static uint32_t s_tint;                   /* arquivo que voce comprimiu a mao com mkasset: fica inteiro na memoria enquanto o jogo le dele */
void (*disco_espera)(void);

void disco_init(const char *pasta) {
    if (s_a) return;
    char b[48]; if (!strncmp(pasta, "rom:", 4)) pasta += 4; snprintf(s_p, sizeof s_p, "%s", pasta); snprintf(b, sizeof b, "%s/disco.tab", s_p);
    int h = dfs_open(b); assertf(h >= 0, "disco64: nao achei %s na ROM", b);
    uint32_t c[4]; dfs_read(c, 1, 16, h); assertf(c[0] == 0x44544233, "disco64: %s nao foi feito pela ferramenta disco", b);
    s_na = c[1]; int t = s_na * 16 + c[2]; char *m = memalign(16, t); dfs_read(m, 1, t, h); dfs_close(h); DiscoArq *a = (DiscoArq *)m;
    for (uint32_t i = 0; i < s_na; i++) a[i].nome = m + s_na * 16 + (uintptr_t)a[i].nome;
    s_a = a;
}
_Static_assert(sizeof(DiscoArq) == 16, "a tabela do arquivo e usada no lugar");
/* abre o arquivo a; false = nao esta na ROM (musica, video, ou apagado da pasta) */
static bool tem(const DiscoArq *a) {
    if (a->so_nome) return false;
    if (a == s_ab) return true;
    char b[176]; snprintf(b, sizeof b, "%s/%s", s_p, a->nome); int h = dfs_open(b); if (h < 0) return false;
    if (s_fd >= 0) dfs_close(s_fd);
    free(s_int); s_int = NULL; s_fd = h; s_ab = a; char g[4] __attribute__((aligned(8))) = { 0 }; dfs_read(g, 1, 4, h);
    if (!memcmp(g, "DCA", 3)) { char r[184]; int t; snprintf(r, sizeof r, "rom:%s", b); s_int = asset_load(r, &t); s_tint = t; }
    return true;
}
int disco_le(const DiscoArq *a, void *dst, uint32_t pos, uint32_t n) {
    if (!a || pos >= a->tam || !tem(a)) return 0;
    if (n > a->tam - pos) n = a->tam - pos;
    if (s_int) { uint32_t k = pos >= s_tint ? 0 : s_tint - pos < n ? s_tint - pos : n; memcpy(dst, s_int + pos, k); memset((char *)dst + k, 0, n - k); return n; }
    dfs_seek(s_fd, pos, SEEK_SET); uint8_t *d = dst; static uint8_t v[2048] __attribute__((aligned(16)));
    for (uint32_t f = n; f;) {                                   /* aos pedacos, para o som nao esperar uma leitura grande acabar */
        bool reto = !((uintptr_t)d & 7) && (uintptr_t)d >= 0x80000000u; uint32_t k = reto ? 32768 : sizeof v; if (k > f) k = f;
        if (disco_espera) disco_espera();
        dfs_read(reto ? d : v, 1, k, s_fd); if (!reto) memcpy(d, v, k);
        d += k; f -= k;
    }
    return n;
}
static void limpa(char *d, const char *s, int max) {
    const char *p = strchr(s, ':'); if (p) s = p + 1;
    while (*s == '\\' || *s == '/') s++;
    int i = 0; for (; s[i] && s[i] != ';' && i < max - 1; i++) d[i] = s[i] == '\\' ? '/' : s[i] >= 'a' && s[i] <= 'z' ? s[i] - 32 : s[i];
    d[i] = 0;
}
const DiscoArq *disco_acha(const char *nome) { char b[128]; limpa(b, nome, sizeof b); for (uint32_t i = 0; i < s_na; i++) if (!strcmp(s_a[i].nome, b)) return &s_a[i]; return NULL; }
const DiscoArq *disco_no_setor(uint32_t l) {
    int a = 0, b = (int)s_na - 1;
    while (a <= b) { int m = (a + b) / 2; uint32_t n = (s_a[m].tam + 2047) / 2048; if (l < s_a[m].lba) b = m - 1; else if (l >= s_a[m].lba + n) a = m + 1; else return &s_a[m]; }
    return NULL;
}
int disco_setores(uint32_t l, int n, void *dst) {
    uint8_t *d = dst; int ok = 0;
    while (n > 0) {
        const DiscoArq *a = disco_no_setor(l); int k = 1; if (a && !tem(a)) a = NULL;
        if (!a) {                                                   /* o jogo pediu o que nao esta na ROM: vem zerado, e o aviso diz onde (uma vez por lugar) */
            static uint32_t dito[16]; static int nd; bool ja = false; for (int i = 0; i < 16; i++) ja |= dito[i] && l - dito[i] < 64;
            if (!ja) { dito[nd++ & 15] = l ? l : 1; const DiscoArq *v = disco_no_setor(l); debugf("disco64: o setor %lu%s%s nao esta na ROM: o jogo recebe zeros\n", (unsigned long)l, v ? ", de " : "", v ? v->nome : ""); }
            memset(d, 0, 2048);
        }
        else {
            uint32_t p = (l - a->lba) * 2048; k = (a->tam - p + 2047) / 2048; if (k > n) k = n;
            int g = disco_le(a, d, p, k * 2048); if (g < k * 2048) memset(d + g, 0, k * 2048 - g);
            ok += k;
        }
        l += k; d += k * 2048; n -= k;
    }
    return ok;
}
void *disco_carrega(const char *nome, int *tam) {
    const DiscoArq *a = disco_acha(nome); if (!a || !tem(a)) { if (tam) *tam = 0; return NULL; }
    void *p = memalign(16, (a->tam + 15) & ~15u); if (p) disco_le(a, p, 0, a->tam);
    if (tam) *tam = p ? a->tam : 0;
    return p;
}
