/* disco: imagem de um disco de PS1 -> um arquivo so para a ROM do N64 (lido por disco64.c).
 * cc -O2 -o disco disco.c
 * uso: disco IMAGEM(.cue .bin .iso) SAIDA.pak [--fora PADRAO]... [--so PADRAO]... [--pasta DIR]
 *   --fora/--so  escolhe arquivos (aceita * e ?). Videos e musicas (setores XA) ficam sempre de fora: precisam virar formato do N64
 *   --pasta      tambem grava os arquivos soltos em DIR, para os conversores */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <sys/stat.h>
#include "lz64.h"
#ifdef _WIN32
#include <direct.h>
#define mkdir(a, b) _mkdir(a)
#endif
#define BLOCO 32768
typedef struct { uint32_t lba, tam, bloco, nome; char n[128]; } Arq;
static FILE *F; static int S = 2048, O; static Arq *A; static int nA; static const char *fora[64], *so[64], *pasta; static int nf, ns, xa;
static void morre(const char *a, const char *b) { fprintf(stderr, "disco: %s %s\n", a, b); exit(1); }
static void setor(uint32_t l, uint8_t *b) { if (fseeko(F, (off_t)l * S + O, SEEK_SET) || fread(b, 1, 2048, F) != 2048) morre("a imagem acaba antes do fim:", "setor fora do arquivo"); }
static int casa(const char *p, const char *s) { for (; *p; p++, s++) { if (*p == '*') { do if (casa(p + 1, s)) return 1; while (*s++); return 0; } if (!*s || (*p != '?' && toupper((uint8_t)*p) != *s)) return 0; } return !*s; }
static int um(const char **l, int n, const char *s) { for (int i = 0; i < n; i++) if (casa(l[i], s)) return 1; return 0; }
static uint32_t le32(const uint8_t *p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }
static int eh_xa(uint32_t l, uint32_t t) {       /* setor de audio/video: bit "form 2" no subcabecalho */
    if (S != 2352) return 0;
    for (uint32_t i = 0; i < (t + 2047) / 2048 && i < 64; i++) { uint8_t c[8]; if (fseeko(F, (off_t)(l + i) * S + 16, SEEK_SET) || fread(c, 1, 8, F) != 8) break; if (O == 24 && c[2] & 0x20) return 1; }
    return 0;
}
static void anda(uint32_t l, uint32_t t, const char *pre, int fundo) {
    if (fundo > 8) return;
    uint8_t b[2048];
    for (uint32_t k = 0; k < (t + 2047) / 2048; k++) {
        setor(l + k, b);
        for (int p = 0; p < 2048 && b[p]; p += b[p]) {
            const uint8_t *r = b + p; int nn = r[32]; char n[128]; if (nn == 1 && r[33] < 2) continue;
            snprintf(n, sizeof n, "%s%.*s", pre, nn, (const char *)r + 33); char *v = strchr(n, ';'); if (v) *v = 0; for (v = n; *v; v++) *v = toupper((uint8_t)*v);
            uint32_t a = le32(r + 2), z = le32(r + 10);
            if (r[25] & 2) { strncat(n, "/", sizeof n - strlen(n) - 1); anda(a, z, n, fundo + 1); continue; }
            if ((ns && !um(so, ns, n)) || um(fora, nf, n)) continue;
            if (fseeko(F, 0, SEEK_END) || (off_t)(a + (z + 2047) / 2048) * S > ftello(F)) { printf("  faixa de audio (outra parte do disco), fica de fora: %s\n", n); xa++; continue; }
            if (eh_xa(a, z)) { printf("  XA, fica de fora: %s\n", n); xa++; continue; }
            A = realloc(A, (nA + 1) * sizeof *A); A[nA] = (Arq){ a, z, 0, 0, "" }; strcpy(A[nA++].n, n);
        }
    }
}
static int ordem(const void *a, const void *b) { const Arq *x = a, *y = b; return x->lba < y->lba ? -1 : x->lba > y->lba ? 1 : x->tam < y->tam ? -1 : x->tam > y->tam; }
static void w32(FILE *f, uint32_t v) { uint8_t b[4] = { v >> 24, v >> 16, v >> 8, v }; fwrite(b, 1, 4, f); }
int main(int c, char **v) {
    if (c < 3) { fprintf(stderr, "uso: disco IMAGEM SAIDA.pak [--fora PADRAO] [--so PADRAO] [--pasta DIR]\n"); return 1; }
    for (int i = 3; i < c - 1; i += 2) if (!strcmp(v[i], "--fora") && nf < 64) fora[nf++] = v[i + 1]; else if (!strcmp(v[i], "--so") && ns < 64) so[ns++] = v[i + 1]; else if (!strcmp(v[i], "--pasta")) pasta = v[i + 1]; else morre("opcao desconhecida:", v[i]);
    char img[1024]; snprintf(img, sizeof img, "%s", v[1]); int z = strlen(img);
    if (z > 4 && !strcasecmp(img + z - 4, ".cue")) {        /* a primeira faixa do .cue e a de dados */
        FILE *q = fopen(img, "r"); char l[1024], *a = NULL, *b; if (!q) morre("nao abri", img);
        while (fgets(l, sizeof l, q)) if ((a = strstr(l, "FILE \""))) break;
        fclose(q); if (!a || !(b = strrchr(a + 6, '"'))) morre("sem FILE no", img);
        *b = 0; char *d = strrchr(img, '/'), *e = strrchr(img, '\\'); if (e > d) d = e; d = d ? d + 1 : img; snprintf(d, sizeof img - (d - img), "%s", a + 6);
    }
    if (!(F = fopen(img, "rb"))) morre("nao abri", img);
    static const int T[][2] = { { 2048, 0 }, { 2352, 24 }, { 2352, 16 }, { 2336, 8 } }; uint8_t b[BLOCO + 2048]; int ok = 0;
    for (int i = 0; i < 4 && !ok; i++) { S = T[i][0]; O = T[i][1]; ok = !fseeko(F, (off_t)16 * S + O, SEEK_SET) && fread(b, 1, 2048, F) == 2048 && !memcmp(b + 1, "CD001", 5); }
    if (!ok) morre("nao parece um disco de dados:", img);
    anda(le32(b + 158), le32(b + 166), "", 0); if (!nA) morre("nenhum arquivo escolhido em", img);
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
            for (uint32_t s = 0; s < m; s += 2048) setor(A[i].lba + (f + s) / 2048, b + s);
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
