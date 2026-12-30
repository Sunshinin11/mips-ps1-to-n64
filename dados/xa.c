/* xa: musicas, falas e videos do disco de PS1 (CD-ROM XA). Precisa da imagem de 2352 ou 2336 bytes por setor (.bin/.cue).
 * cc -O2 -o xa xa.c
 * uso: xa lista IMAGEM [PADRAO]             o que ha em cada arquivo
 *      xa som   IMAGEM PASTA [PADRAO]       cada musica/fala vira um WAV em PASTA, e PASTA/lista.txt diz de onde veio
 *      xa cru   IMAGEM ARQUIVO SAIDA        os setores como estao no disco (para videos .STR, que o ffmpeg le) */
#include "../sistema/iso.h"
static const int P[4] = { 0, 60, 115, 98 }, N[4] = { 0, 0, -52, -55 };
static int corta(int v) { return v < -32768 ? -32768 : v > 32767 ? 32767 : v; }
typedef struct { uint32_t ini, fim, set, vis; int arq, can, st, hz; long n, cap; int16_t *o; int h[2][2]; } Trecho;
static const char *modo, *pasta, *padrao = "*", *saida; static int total; static FILE *L;
/* um setor de audio: 18 grupos de 8 blocos de 28 amostras */
static void abre(Trecho *t, const uint8_t *s) {
    if (t->n + 4032 > t->cap) { t->cap = t->cap ? t->cap * 2 : 1 << 18; t->o = realloc(t->o, t->cap * 4); if (!t->o) morre("sem memoria", ""); }
    for (int g = 0; g < 18; g++) {
        const uint8_t *q = s + g * 128;
        for (int k = 0; k < 8; k++) {
            int c = t->st ? k & 1 : 0, sh = q[4 + k] & 15, fl = q[4 + k] >> 4 & 3; if (sh > 12) sh = 9;
            for (int j = 0; j < 28; j++) {
                int x = q[16 + j * 4 + k / 2] >> (k & 1) * 4 & 15; if (x > 7) x -= 16;
                int y = corta(((x * 4096) >> sh) + ((t->h[c][0] * P[fl] + t->h[c][1] * N[fl] + 32) >> 6)); t->h[c][1] = t->h[c][0]; t->h[c][0] = y;
                if (t->st) t->o[(t->n + (k / 2) * 28 + j) * 2 + c] = y; else t->o[t->n + k * 28 + j] = y;
            }
        }
        t->n += t->st ? 112 : 224;
    }
}
static void fecha(Trecho *t, const char *nome) {
    if (!t->set) return;
    double seg = (double)t->set * (t->st ? 2016 : 4032) / t->hz;
    if (*modo == 'l') { if (seg >= .05) printf("  arquivo %d canal %-2d  setor %6u a %6u  %6.1f s  %s %d Hz\n", t->arq, t->can, t->ini, t->fim, seg, t->st ? "estereo" : "mono", t->hz); }
    else {
        int nc = t->st ? 2 : 1; double d = 0, e = 0;
        if (nc == 2) { for (long i = 0; i < t->n; i++) { double a = t->o[i * 2] - t->o[i * 2 + 1]; d += a * a; e += (double)t->o[i * 2] * t->o[i * 2] + 1; } if (d < e * .0005) { nc = 1; for (long i = 0; i < t->n; i++) t->o[i] = (t->o[i * 2] + t->o[i * 2 + 1]) / 2; } }     /* estereo com os dois lados iguais */
        long n = t->n; int mudo = 1; for (long i = 0; i < n * nc && mudo; i++) if (abs(t->o[i]) > 8) mudo = 0;
        if (!mudo) {
            char c[1200]; snprintf(c, sizeof c, "%s/%03d.wav", pasta, total); FILE *w = fopen(c, "wb"); if (!w) morre("nao gravei", c);
            uint32_t B = n * 2 * nc, H[11] = { 0x46464952, 36 + B, 0x45564157, 0x20746d66, 16, 1 | nc << 16, t->hz, t->hz * 2 * nc, 2 * nc | 16 << 16, 0x61746164, B };
            fwrite(H, 1, 44, w); fwrite(t->o, 2 * nc, n, w); fclose(w); fprintf(L, "%03d %u %u %d %d %ld %d %d %s\n", total++, t->ini, t->fim, t->arq, t->can, n, t->hz, nc, nome);
        }
    }
    free(t->o); memset(t, 0, sizeof *t);
}
static void arquivo(const char *nome, uint32_t lba, uint32_t tam) {
    uint32_t ns = (tam + 2047) / 2048;
    if (*modo == 'c') {
        if (strcmp(nome, padrao)) return;
        FILE *w = fopen(saida, "wb"); uint8_t s[2352]; if (!w) morre("nao gravei", saida);
        static const uint8_t sinc[12] = { 0, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 0 };
        for (uint32_t i = 0; i < ns; i++) { memset(s, 0, 2352); memcpy(s, sinc, 12); s[15] = 2; if (fseeko(iso_f, (off_t)(lba + i) * iso_s, SEEK_SET) || fread(s + 2352 - iso_s, 1, iso_s, iso_f) != (size_t)iso_s) break; fwrite(s, 1, 2352, w); }
        fclose(w); total++; return;
    }
    if (!iso_casa(padrao, nome) || iso_fora(lba, tam) || !iso_xa(lba, tam)) return;
    if (*modo == 's' && !strcmp(padrao, "*")) { int v = 0; uint8_t c[4]; for (uint32_t i = 0; i < 64 && i < ns; i++) if (iso_sub(lba + i, c) && !(c[2] & 4) && (c[2] & 8 || c[2] & 2)) v++; if (v > 16) { printf("  video, fica para o filme.py: %s\n", nome); return; } }
    static Trecho T[128]; int nt = 0, video = 0; memset(T, 0, sizeof T); if (*modo == 'l') printf("%s (setor %u)\n", nome, lba);
    for (uint32_t i = 0; i < ns; i++) {
        uint8_t c[4], s[2352]; if (!iso_sub(lba + i, c)) break;
        if (!(c[2] & 4)) { if (c[2] & 8 || c[2] & 2) video++; continue; }
        int k = 0; while (k < nt && (T[k].arq != c[0] || T[k].can != (c[1] & 31) || !T[k].set)) k++;
        int st = c[3] & 1, hz = c[3] & 4 ? 18900 : 37800; if (c[3] & 0x10) { static int dito; if (!dito++) fprintf(stderr, "aviso: setores XA de 8 bits nao sao lidos\n"); continue; }
        /* silencio longo do canal, ou mudanca de formato: e outra gravacao */
        for (int j = 0; j < nt; j++) if (T[j].set && lba + i - T[j].vis > 96) fecha(&T[j], nome);
        if (k < nt && T[k].set && (T[k].st != st || T[k].hz != hz)) fecha(&T[k], nome);
        if (k == nt) { for (k = 0; k < nt && T[k].set; k++); if (k == nt) { if (nt == 128) morre("canais demais ao mesmo tempo em", nome); nt++; } }
        Trecho *t = &T[k]; if (!t->set) { t->ini = lba + i; t->arq = c[0]; t->can = c[1] & 31; t->st = st; t->hz = hz; }
        t->set++; t->fim = t->vis = lba + i;
        if (*modo == 's') { if (fseeko(iso_f, (off_t)(lba + i) * iso_s + iso_o, SEEK_SET) || fread(s, 1, 2304, iso_f) != 2304) break; abre(t, s); }
        if (c[2] & 0x80) fecha(t, nome);                                    /* marca de fim da gravacao */
    }
    for (int k = 0; k < nt; k++) fecha(&T[k], nome);
    if (*modo == 'l' && video > (int)ns / 4) printf("  video: use  xa cru  e  filme.py\n");
}
int main(int c, char **v) {
    if (c < 3 || !strchr("lsc", v[1][0]) || (*v[1] == 's' && c < 4) || (*v[1] == 'c' && c < 5)) { fprintf(stderr, "uso: xa lista IMAGEM [PADRAO] | xa som IMAGEM PASTA [PADRAO] | xa cru IMAGEM ARQUIVO SAIDA\n"); return 1; }
    modo = v[1]; if (*modo == 's') { char b[1100]; pasta = v[3]; if (c > 4) padrao = v[4]; snprintf(b, sizeof b, "%s/lista.txt", pasta); if (!(L = fopen(b, "w"))) morre("nao gravei", b); } else if (*modo == 'c') { padrao = v[3]; saida = v[4]; } else if (c > 3) padrao = v[3];
    iso_abre(v[2], arquivo); if (iso_s == 2048) morre("esta imagem (2048 bytes por setor) perdeu o som e o video do disco;", "use .bin/.cue");
    /* faixas de audio do CD: ja sao som puro. Arquivo 254 na tabela: nao e XA */
    for (int i = 0; i < iso_nfx && *modo != 'c'; i++) {
        Faixa *f = &iso_fx[i]; if (*modo == 'l') { printf("faixa de audio %d  setor %u a %u  %.1f s\n", f->num, f->lba, f->lba + f->n - 1, f->n / 75.); continue; }
        FILE *q = fopen(f->arq, "rb"); if (!q || !f->n) { if (q) fclose(q); continue; }
        char c[1200]; snprintf(c, sizeof c, "%s/%03d.wav", pasta, total); FILE *w = fopen(c, "wb"); if (!w) morre("nao gravei", c);
        uint32_t B = f->n * 2352, H[11] = { 0x46464952, 36 + B, 0x45564157, 0x20746d66, 16, 1 | 2 << 16, 44100, 176400, 4 | 16 << 16, 0x61746164, B }; static uint8_t b[2352 * 64]; int mudo = 1;
        fwrite(H, 1, 44, w); fseeko(q, f->pos, SEEK_SET); for (uint32_t k = B; k;) { size_t m = fread(b, 1, k < sizeof b ? k : sizeof b, q); if (!m) break; for (size_t j = 0; j < m && mudo; j += 2) if (abs((int16_t)(b[j] | b[j + 1] << 8)) > 8) mudo = 0; fwrite(b, 1, m, w); k -= m; }
        fclose(q); fclose(w); if (mudo) { remove(c); printf("  faixa %d: so silencio, fica de fora\n", f->num); continue; }
        fprintf(L, "%03d %u %u 254 %d %u 44100 2 faixa de audio %d do CD\n", total++, f->lba, f->lba + f->n - 1, f->num, f->n * 588, f->num);
    }
    if (*modo == 's') { fclose(L); printf("%d gravacoes\n", total); } else if (*modo == 'c' && !total) morre("nao achei no disco:", padrao);
    return 0;
}
