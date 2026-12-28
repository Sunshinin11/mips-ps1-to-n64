/* leitura de imagem de disco de PS1 (.cue, .bin de 2352 ou 2336, .iso de 2048): usado por disco.c e por dados/xa.c */
#ifndef ISO_H
#define ISO_H
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>
#include <sys/types.h>
static FILE *iso_f; static int iso_s = 2048, iso_o;     /* tamanho do setor e onde comecam os dados */
static void morre(const char *a, const char *b) { fprintf(stderr, "%s %s\n", a, b); exit(1); }
static void iso_setor(uint32_t l, uint8_t *b) { if (fseeko(iso_f, (off_t)l * iso_s + iso_o, SEEK_SET) || fread(b, 1, 2048, iso_f) != 2048) morre("a imagem acaba antes do fim:", "setor fora do arquivo"); }
/* aceita * e ? ; compara em maiusculas */
static int iso_casa(const char *p, const char *s) { for (; *p; p++, s++) { if (*p == '*') { do if (iso_casa(p + 1, s)) return 1; while (*s++); return 0; } if (!*s || (*p != '?' && toupper((uint8_t)*p) != *s)) return 0; } return !*s; }
static uint32_t iso_le32(const uint8_t *p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }
static int iso_fora(uint32_t l, uint32_t t) { return fseeko(iso_f, 0, SEEK_END) || (off_t)(l + (t + 2047) / 2048) * iso_s > ftello(iso_f); }     /* arquivo que aponta para faixa de audio */
/* subcabecalho do setor: arquivo, canal, tipo, codificacao. 0 se a imagem nao guarda isso */
static int iso_sub(uint32_t l, uint8_t c[4]) { int p = iso_s == 2352 && iso_o == 24 ? 16 : iso_s == 2336 ? 0 : -1; return p >= 0 && !fseeko(iso_f, (off_t)l * iso_s + p, SEEK_SET) && fread(c, 1, 4, iso_f) == 4; }
static int iso_xa(uint32_t l, uint32_t t) { for (uint32_t i = 0; i < (t + 2047) / 2048 && i < 64; i++) { uint8_t c[4]; if (!iso_sub(l + i, c)) return 0; if (c[2] & 0x20) return 1; } return 0; }      /* tem setor de audio/video */
static void iso_anda(uint32_t l, uint32_t t, const char *pre, int fundo, void (*f)(const char *nome, uint32_t lba, uint32_t tam)) {
    if (fundo > 8) return;
    uint8_t b[2048];
    for (uint32_t k = 0; k < (t + 2047) / 2048; k++) {
        iso_setor(l + k, b);
        for (int p = 0; p < 2048 && b[p]; p += b[p]) {
            const uint8_t *r = b + p; int nn = r[32]; char n[128]; if (nn == 1 && r[33] < 2) continue;
            snprintf(n, sizeof n, "%s%.*s", pre, nn, (const char *)r + 33); char *v = strchr(n, ';'); if (v) *v = 0; for (v = n; *v; v++) *v = toupper((uint8_t)*v);
            uint32_t a = iso_le32(r + 2), z = iso_le32(r + 10);
            if (r[25] & 2) { strncat(n, "/", sizeof n - strlen(n) - 1); iso_anda(a, z, n, fundo + 1, f); } else f(n, a, z);
        }
    }
}
/* abre a imagem e passa por todos os arquivos */
static void iso_abre(const char *arq, void (*f)(const char *, uint32_t, uint32_t)) {
    char img[1024]; snprintf(img, sizeof img, "%s", arq); int z = strlen(img);
    if (z > 4 && !strcasecmp(img + z - 4, ".cue")) {        /* a primeira faixa do .cue e a de dados */
        FILE *q = fopen(img, "r"); char l[1024], *a = NULL, *b; if (!q) morre("nao abri", img);
        while (fgets(l, sizeof l, q)) if ((a = strstr(l, "FILE \""))) break;
        fclose(q); if (!a || !(b = strrchr(a + 6, '"'))) morre("sem FILE no", img);
        *b = 0; char *d = strrchr(img, '/'), *e = strrchr(img, '\\'); if (e > d) d = e; d = d ? d + 1 : img; snprintf(d, sizeof img - (d - img), "%s", a + 6);
    }
    if (!(iso_f = fopen(img, "rb"))) morre("nao abri", img);
    static const int T[][2] = { { 2048, 0 }, { 2352, 24 }, { 2352, 16 }, { 2336, 8 } }; uint8_t b[2048]; int ok = 0;
    for (int i = 0; i < 4 && !ok; i++) { iso_s = T[i][0]; iso_o = T[i][1]; ok = !fseeko(iso_f, (off_t)16 * iso_s + iso_o, SEEK_SET) && fread(b, 1, 2048, iso_f) == 2048 && !memcmp(b + 1, "CD001", 5); }
    if (!ok) morre("nao parece um disco de dados:", img);
    iso_anda(iso_le32(b + 158), iso_le32(b + 166), "", 0, f);
}
#endif
