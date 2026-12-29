/* Ordem das funcoes na memoria: o cache de instrucoes do N64 tem 16 KB e cada endereco so cabe num lugar dele. Duas funcoes usadas juntas e longe uma da
 * outra por um multiplo de 16 KB se expulsam a cada chamada. Aqui um traco do que rodou de verdade passa por um cache de mentira, e a busca troca as
 * funcoes de lugar ate cair o numero de recargas. Usado por ordem.py.
 * uso: simula BASE SEGUNDOS SEMENTE     BASE.sec: n, depois (tamanho, alinhamento, trechos executados) ; BASE.tra: n, depois (secao, de, ate). -1 = endereco fixo */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
#include <math.h>
static uint32_t N, M, *sz, *al, *uso, *base; static int32_t *rs; static uint32_t *r0, *r1; static uint32_t T0 = 0x80200000;
static void *le(const char *b, const char *x) { char p[600]; snprintf(p, sizeof p, "%s.%s", b, x); FILE *f = fopen(p, "rb"); if (!f) { perror(p); exit(1); } fseek(f, 0, SEEK_END); long n = ftell(f); rewind(f); void *v = malloc(n); if (fread(v, 1, n, f) != (size_t)n) exit(1); fclose(f); return v; }
static void poe(const int *H, int n) { uint32_t c = T0; for (int k = 0; k < n; k++) { int s = H[k]; c = (c + al[s] - 1) & ~(al[s] - 1); base[s] = c; c += sz[s]; } }
static uint32_t tag[512];
static uint64_t roda(uint64_t teto) {
    memset(tag, 255, sizeof tag); uint64_t m = 0;
    for (uint32_t i = 0; i < M; i++) {
        uint32_t b = rs[i] < 0 ? 0 : base[rs[i]], a = (b + r0[i]) >> 5, z = (b + r1[i] - 1) >> 5;
        for (; a <= z; a++) if (tag[a & 511] != a) { tag[a & 511] = a; m++; }
        if (m > teto) return m;
    }
    return m;
}
int main(int c, char **v) {
    uint32_t *q = le(v[1], "sec"); N = *q++; sz = malloc(N * 4); al = malloc(N * 4); uso = malloc(N * 4); base = calloc(N, 4); int *H = malloc(N * sizeof *H), *B = malloc(N * sizeof *B), *X = malloc(N * sizeof *X), n = N;
    for (uint32_t i = 0; i < N; i++) { sz[i] = *q++; al[i] = *q++; uso[i] = *q++; H[i] = i; }
    int32_t *t = le(v[1], "tra"); M = *t++; rs = malloc(M * 4); r0 = malloc(M * 4); r1 = malloc(M * 4); for (uint32_t i = 0; i < M; i++) { rs[i] = *t++; r0[i] = *t++; r1[i] = *t++; }
    double lim = atof(v[2]); srand(atoi(v[3])); FILE *f; char p[600]; snprintf(p, sizeof p, "%s.ini", v[1]);
    if ((f = fopen(p, "r"))) { int x, k = 0; char *foi = calloc(N, 1); while (fscanf(f, "%d", &x) == 1) if (!foi[x]) H[k++] = x, foi[x] = 1; for (uint32_t i = 0; i < N; i++) if (!foi[i]) H[k++] = i; fclose(f); free(foi); }
    poe(H, n); uint64_t m0 = roda(~0ull), mc = m0, mb = m0; memcpy(B, H, n * sizeof *B); clock_t ini = clock(); long it = 0; double K = m0 * 0.004;
    for (;;) {
        double e = (double)(clock() - ini) / CLOCKS_PER_SEC; if (e > lim) break;
        double T = K * pow(0.001, e / lim); memcpy(X, H, n * sizeof *X); int mv = rand() % 4, a = rand() % n, b = rand() % n, l = mv == 3 ? 1 + rand() % 8 : 1; if (a + l > n) l = n - a;
        if (mv == 0) { int x = H[a]; H[a] = H[b]; H[b] = x; }                                 /* troca duas; ou tira um grupo e poe noutro lugar */
        else { int g[8]; memcpy(g, H + a, l * sizeof *g); memmove(H + a, H + a + l, (n - a - l) * sizeof *H); if (b > n - l) b = n - l; memmove(H + b + l, H + b, (n - l - b) * sizeof *H); memcpy(H + b, g, l * sizeof *g); }
        double folga = -T * log((rand() + 1.0) / (RAND_MAX + 1.0)); poe(H, n); uint64_t m = roda((uint64_t)(mc + folga)); it++;
        if (m <= mc + folga) { mc = m; if (m < mb) { mb = m; memcpy(B, H, n * sizeof *B); } } else memcpy(H, X, n * sizeof *H);
    }
    snprintf(p, sizeof p, "%s.fim", v[1]); f = fopen(p, "w"); fprintf(f, "%llu %llu %ld\n", (unsigned long long)m0, (unsigned long long)mb, it); for (int i = 0; i < n; i++) fprintf(f, "%d ", B[i]); fclose(f); return 0;
}
