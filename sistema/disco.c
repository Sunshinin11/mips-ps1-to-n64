/* disco: imagem de um disco de PS1 -> um arquivo so para a ROM do N64 (lido por disco64.c).
 * cc -O2 -o disco disco.c
 * uso: disco IMAGEM(.cue .bin .iso) SAIDA.pak [--fora PADRAO]... [--so PADRAO]... [--pasta DIR]
 *   --fora/--so  escolhe arquivos (aceita * e ?). Videos e musicas (setores XA) ficam sempre de fora: precisam virar formato do N64
 *   --com        entra mesmo sendo video ou musica (o jogo abre o filme com as funcoes St*; ver st64.c)
 *   --pasta      tambem grava os arquivos soltos em DIR, para os conversores */
#include <sys/stat.h>
#include "iso.h"
#include "lz64.h"
#ifdef _WIN32
#include <direct.h>
#define mkdir(a, b) _mkdir(a)
#endif
#define BLOCO 32768
typedef struct { uint32_t lba, tam, bloco, nome; char n[128]; } Arq;
static Arq *A; static int nA; static const char *fora[64], *so[64], *com[64], *pasta; static int nf, ns, nc, xa;
static int um(const char **l, int n, const char *s) { for (int i = 0; i < n; i++) if (iso_casa(l[i], s)) return 1; return 0; }
static void arquivo(const char *n, uint32_t a, uint32_t z) {
    if ((ns && !um(so, ns, n)) || um(fora, nf, n)) return;
    if (iso_fora(a, z)) { printf("  faixa de audio (outra parte do disco), fica de fora: %s\n", n); xa++; return; }
    if (iso_xa(a, z) && !um(com, nc, n)) { printf("  XA, fica de fora: %s\n", n); xa++; return; }
    A = realloc(A, (nA + 1) * sizeof *A); A[nA] = (Arq){ a, z, 0, 0, "" }; strcpy(A[nA++].n, n);
}
static int ordem(const void *a, const void *b) { const Arq *x = a, *y = b; return x->lba < y->lba ? -1 : x->lba > y->lba ? 1 : x->tam < y->tam ? -1 : x->tam > y->tam; }
static void w32(FILE *f, uint32_t v) { uint8_t b[4] = { v >> 24, v >> 16, v >> 8, v }; fwrite(b, 1, 4, f); }
int main(int c, char **v) {
    if (c < 3) { fprintf(stderr, "uso: disco IMAGEM SAIDA.pak [--fora PADRAO] [--so PADRAO] [--com PADRAO] [--pasta DIR]\n"); return 1; }
    for (int i = 3; i < c - 1; i += 2) if (!strcmp(v[i], "--fora") && nf < 64) fora[nf++] = v[i + 1]; else if (!strcmp(v[i], "--com") && nc < 64) com[nc++] = v[i + 1]; else if (!strcmp(v[i], "--so") && ns < 64) so[ns++] = v[i + 1]; else if (!strcmp(v[i], "--pasta")) pasta = v[i + 1]; else morre("opcao desconhecida:", v[i]);
    static uint8_t b[BLOCO + 2048]; iso_abre(v[1], arquivo); if (!nA) morre("nenhum arquivo escolhido em", v[1]);
    qsort(A, nA, sizeof *A, ordem); uint32_t nb = 0, nn = 0;
    for (int i = 0; i < nA; i++) { A[i].bloco = nb; nb += (A[i].tam + BLOCO - 1) / BLOCO; A[i].nome = nn; nn += strlen(A[i].n) + 1; }
    FILE *o = fopen(v[2], "wb"); if (!o) morre("nao gravei", v[2]);
    uint32_t ini = 20 + nA * 16 + (nb + 1) * 4 + ((nn + 3) & ~3u), pos = ini, *of = malloc((nb + 1) * 4), k = 0; uint64_t cru = 0;
    fseek(o, ini, SEEK_SET); static int32_t tab[4096], ant[BLOCO]; static uint8_t t[LZ_MAX(BLOCO)];
    for (int i = 0; i < nA; i++) {
        FILE *p = NULL;
        if (pasta) { char q[1400]; snprintf(q, sizeof q, "%s/%s", pasta, A[i].n); for (char *s = q + 1; *s; s++) if (*s == '/') { *s = 0; mkdir(q, 0777); *s = '/'; } p = fopen(q, "wb"); if (!p) morre("nao gravei", q); }
        for (uint32_t f = 0; f < A[i].tam; f += BLOCO) {
            uint32_t m = A[i].tam - f; if (m > BLOCO) m = BLOCO;
            for (uint32_t s = 0; s < m; s += 2048) iso_setor(A[i].lba + (f + s) / 2048, b + s);
            if (p) fwrite(b, 1, m, p);
            int q = lz_aperta(t, b, m, tab, ant, 256), g = q >= (int)m; static uint8_t vv[BLOCO];
            if (!g && (lz_solta(vv, m, t, q) != (int)m || memcmp(vv, b, m))) morre("erro interno de compressao em", A[i].n);
            of[k++] = pos | g; fwrite(g ? b : t, 1, g ? m : q, o); pos += g ? m : q; cru += m;
            while (pos & 1) fputc(0, o), pos++;             /* comeco par: a leitura do cartucho e o bit 0, que marca bloco sem compressao */
        }
        if (p) fclose(p);
    }
    of[k] = pos; fseek(o, 0, SEEK_SET); fwrite("DPK1", 1, 4, o); w32(o, nA); w32(o, nb); w32(o, BLOCO); w32(o, (nn + 3) & ~3u);
    for (int i = 0; i < nA; i++) w32(o, A[i].lba), w32(o, A[i].tam), w32(o, A[i].bloco), w32(o, A[i].nome);
    for (uint32_t i = 0; i <= nb; i++) w32(o, of[i]);
    for (int i = 0; i < nA; i++) fwrite(A[i].n, 1, strlen(A[i].n) + 1, o);
    if (fclose(o)) morre("nao gravei", v[2]);
    printf("%d arquivos, %.1f MB -> %.1f MB%s\n", nA, cru / 1048576., pos / 1048576., xa ? " (videos e musicas nao entram aqui)" : ""); return 0;
}
