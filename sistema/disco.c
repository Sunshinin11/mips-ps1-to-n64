/* disco: imagem de um disco de PS1 -> os arquivos dele, soltos e iguais aos do disco, mais a tabela disco.tab (lidos na ROM por disco64.c).
 * cc -O2 -o disco disco.c
 * uso: disco IMAGEM(.cue .bin .iso) PASTA [--fora PADRAO]... [--so PADRAO]... [--com PADRAO]...
 *   --fora/--so  escolhe arquivos (aceita * e ?). Videos e musicas (setores XA) ficam sempre de fora: so o nome e o setor vao na tabela
 * O indice do disco e as pastas, que ficam entre os arquivos, vao para a pasta INDICE: ha jogo que os le por conta propria.
 *   --com        entra mesmo sendo video ou musica (o jogo abre o filme com as funcoes St*; ver st64.c)
 * Nada e comprimido, juntado ou cortado. Para tirar um arquivo da ROM, apague-o da PASTA: a tabela pode ficar como esta. */
#include <sys/stat.h>
#include "iso.h"
#ifdef _WIN32
#include <direct.h>
#define mkdir(a, b) _mkdir(a)
#endif
typedef struct { uint32_t lba, tam; char n[128]; int so_nome; } Arq;       /* so_nome: musica ou video. Os dados nao entram, mas o jogo acha o arquivo pelo nome para saber em que setor mandar tocar */
static Arq *A; static int nA; static const char *fora[64], *so[64], *com[64]; static int nf, ns, nc, xa;
static int um(const char **l, int n, const char *s) { for (int i = 0; i < n; i++) if (iso_casa(l[i], s)) return 1; return 0; }
static void so_nome(const char *n, uint32_t a, uint32_t z) { A = realloc(A, (nA + 1) * sizeof *A); A[nA] = (Arq){ a, z, "", 1 }; strcpy(A[nA++].n, n); }
static void arquivo(const char *n, uint32_t a, uint32_t z) {
    if ((ns && !um(so, ns, n)) || um(fora, nf, n)) return;
    if (iso_fora(a, z)) { printf("  faixa de audio (outra parte do disco), fica de fora: %s\n", n); xa++; so_nome(n, a, z); return; }
    if (iso_xa(a, z) && !um(com, nc, n)) { printf("  XA, so o nome entra: %s\n", n); xa++; so_nome(n, a, z); return; }
    A = realloc(A, (nA + 1) * sizeof *A); A[nA] = (Arq){ a, z, "", 0 }; strcpy(A[nA++].n, n);
}
static int ordem(const void *a, const void *b) { const Arq *x = a, *y = b; return x->lba < y->lba ? -1 : x->lba > y->lba ? 1 : x->tam < y->tam ? -1 : x->tam > y->tam; }
static void w32(FILE *f, uint32_t v) { uint8_t b[4] = { v >> 24, v >> 16, v >> 8, v }; fwrite(b, 1, 4, f); }
static FILE *cria(const char *pasta, const char *n) {
    static char r[1400]; snprintf(r, sizeof r, "%s/%s", pasta, n); for (char *s = r + 1; *s; s++) if (*s == '/') { *s = 0; mkdir(r, 0777); *s = '/'; }
    FILE *p = fopen(r, "wb"); if (!p) morre("nao gravei", r); return p;
}
int main(int c, char **v) {
    if (c < 3 || !(c & 1)) { fprintf(stderr, "uso: disco IMAGEM PASTA [--fora PADRAO] [--so PADRAO] [--com PADRAO]\n"); return 1; }
    for (int i = 3; i < c - 1; i += 2) if (!strcmp(v[i], "--fora") && nf < 64) fora[nf++] = v[i + 1]; else if (!strcmp(v[i], "--com") && nc < 64) com[nc++] = v[i + 1]; else if (!strcmp(v[i], "--so") && ns < 64) so[ns++] = v[i + 1]; else morre("opcao desconhecida:", v[i]);
    iso_abre(v[1], arquivo); if (!nA) morre("nenhum arquivo escolhido em", v[1]);
    qsort(A, nA, sizeof *A, ordem); uint64_t t = 0; int n = 0; uint8_t b[2048];
    /* o que esta entre os arquivos: o indice do disco e as pastas. Ha jogo que le o indice por conta propria, sem a biblioteca da Sony. Cada trecho com algum dado vira um arquivo em INDICE */
    if (!ns) {
        int k = nA; uint32_t s = 16; for (int i = 0; i < k; i++) {
            uint32_t q = 0, l = s, m = iso_fim(), z = A[i].lba < m ? A[i].lba : m; for (; l < z; l++) { int cheio = 0; iso_setor(l, b); for (int j = 0; j < 2048; j++) cheio |= b[j]; if (cheio && !q) q = l; if (q && (!cheio || l + 1 == z)) { char m[32]; snprintf(m, sizeof m, "INDICE/%06u.BIN", q); A = realloc(A, (nA + 1) * sizeof *A); A[nA] = (Arq){ q, (l + !!cheio - q) * 2048, "", 0 }; strcpy(A[nA++].n, m); q = 0; } }
            uint32_t f = A[i].lba + (A[i].tam + 2047) / 2048; if (f > s) s = f;
        }
        qsort(A, nA, sizeof *A, ordem);
    }
    for (int i = 0; i < nA; i++) if (!A[i].so_nome) {
        FILE *p = cria(v[2], A[i].n); n++; t += A[i].tam;
        for (uint32_t f = 0; f < A[i].tam; f += 2048) { iso_setor(A[i].lba + f / 2048, b); uint32_t m = A[i].tam - f < 2048 ? A[i].tam - f : 2048; if (fwrite(b, 1, m, p) != m) morre("disco cheio?", A[i].n); }
        if (fclose(p)) morre("nao gravei", A[i].n);
    }
    FILE *o = cria(v[2], "disco.tab"); uint32_t nn = 0; fwrite("DTB3", 1, 4, o); w32(o, nA); for (int i = 0; i < nA; i++) nn += strlen(A[i].n) + 1;
    w32(o, nn); w32(o, 0); nn = 0; for (int i = 0; i < nA; i++) w32(o, A[i].lba), w32(o, A[i].tam), w32(o, A[i].so_nome), w32(o, nn), nn += strlen(A[i].n) + 1;
    for (int i = 0; i < nA; i++) fwrite(A[i].n, 1, strlen(A[i].n) + 1, o);
    if (fclose(o)) morre("nao gravei", "disco.tab");
    printf("%d arquivos, %.1f MB%s\n", n, t / 1048576., xa ? " (videos e musicas nao entram aqui)" : ""); return 0;
}
