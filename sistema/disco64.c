#include <libdragon.h>
#include <malloc.h>
#include <string.h>
#include <stdlib.h>
#include "disco64.h"
#include "lz64.h"
static int s_fd = -1; static uint32_t s_na, s_nb, s_tb, *s_of; static DiscoArq *s_a;
static uint8_t *s_blk, *s_cru; static int64_t s_tem = -1;      /* ultimo bloco aberto: leituras de um setor por vez nao abrem de novo */
void (*disco_espera)(void);

void disco_init(const char *pak) {
    if (s_fd >= 0) return;
    if (!strncmp(pak, "rom:", 4)) pak += 4;
    s_fd = dfs_open(pak); assertf(s_fd >= 0, "disco64: nao achei %s na ROM", pak);
    uint32_t c[5]; dfs_read(c, 1, 20, s_fd); assertf(c[0] == 0x44504B31, "disco64: %s nao foi feito pela ferramenta disco", pak);
    s_na = c[1]; s_nb = c[2]; s_tb = c[3]; int t = s_na * 16 + (s_nb + 1) * 4 + c[4]; uint32_t *m = memalign(16, t);
    dfs_read(m, 1, t, s_fd); s_a = (DiscoArq *)m; s_of = m + s_na * 4; const char *nomes = (const char *)(s_of + s_nb + 1);
    for (uint32_t i = 0; i < s_na; i++) s_a[i].nome = nomes + (uintptr_t)s_a[i].nome;
    s_blk = memalign(16, s_tb); s_cru = memalign(16, s_tb + 16);
}
_Static_assert(sizeof(DiscoArq) == 16, "a tabela do arquivo e usada no lugar");
/* abre o bloco b (n bytes) em d */
static void bloco(uint32_t b, uint8_t *d, int n) {
    uint32_t o = s_of[b] & ~1u, t = (s_of[b + 1] & ~1u) - o; if (disco_espera) disco_espera();
    dfs_seek(s_fd, o, SEEK_SET);
    if (s_of[b] & 1) { dfs_read(d, 1, n, s_fd); return; }
    dfs_read(s_cru, 1, t, s_fd); int r = lz_solta(d, n, s_cru, t); assertf(r == n, "disco64: bloco %lu estragado (%d de %d)", (unsigned long)b, r, n);
}
int disco_le(const DiscoArq *a, void *dst, uint32_t pos, uint32_t n) {
    if (!a || pos >= a->tam) return 0;
    if (n > a->tam - pos) n = a->tam - pos;
    uint8_t *d = dst; uint32_t f = n;
    while (f) {
        uint32_t b = a->bloco + pos / s_tb, i = pos % s_tb, m = a->tam - pos + i, k; if (m > s_tb) m = s_tb;
        k = m - i; if (k > f) k = f;
        if (!i && k == m && !((uintptr_t)d & 7) && s_tem != b) bloco(b, d, m);         /* bloco inteiro: direto no destino */
        else { if (s_tem != b) { bloco(b, s_blk, m); s_tem = b; } memcpy(d, s_blk + i, k); }
        d += k; pos += k; f -= k;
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
        const DiscoArq *a = disco_no_setor(l); int k = 1;
        if (!a) memset(d, 0, 2048);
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
    const DiscoArq *a = disco_acha(nome); if (!a) { if (tam) *tam = 0; return NULL; }
    void *p = memalign(16, (a->tam + 15) & ~15u); if (p) disco_le(a, p, 0, a->tam);
    if (tam) *tam = p ? a->tam : 0;
    return p;
}
