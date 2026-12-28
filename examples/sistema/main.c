/* confere sozinho o modulo: disco (por nome, por setor, em pedacos), memory card e controle. Precisa de um Controller Pak no controle 1.
 * As notas de teste sao criadas e apagadas; nada de outro jogo e tocado. */
#include <libdragon.h>
#include <malloc.h>
#include <string.h>
#include "disco64.h"
#include "controle64.h"
#include "cartao64.h"
typedef struct { uint8_t minute, second, sector, track; } CdlLOC; typedef struct { CdlLOC pos; uint32_t size; char name[16]; } CdlFILE;
CdlFILE *CdSearchFile(CdlFILE *f, const char *n); int CdControl(uint8_t c, const uint8_t *p, uint8_t *r), CdRead(int n, void *d, int m), CdReadSync(int m, uint8_t *r), CdReady(int m, uint8_t *r), CdGetSector(void *d, int n), CdPosToInt(const CdlLOC *p);
int bu_open(const char *n, int m), bu_write(int f, const void *d, int n), bu_read(int f, void *d, int n), bu_close(int f), bu_erase(const char *n); uint32_t PadRead(int id);
static const struct { const char *n; uint32_t lba, tam, soma; } L[] = {
#include "lista.inc"
};
#define NL (sizeof L / sizeof *L)
static int bons, ruins;
static void ve(bool ok, const char *o) { if (ok) bons++; else { ruins++; printf("FALHOU: %s\n", o); debugf("FALHOU: %s\n", o); } }
static uint32_t soma(const uint8_t *b, int n) { uint32_t h = 0x811C9DC5; while (n--) h = (h ^ *b++) * 0x01000193; return h; }
static void disco(void) {
    disco_init("rom:/disco.pak"); uint8_t *m = memalign(16, 256 * 1024);
    for (int i = 0; i < NL; i++) {
        const DiscoArq *a = disco_acha(L[i].n); ve(a && a->tam == L[i].tam && a->lba == L[i].lba, L[i].n); if (!a) continue;
        ve(disco_le(a, m, 0, 1 << 30) == L[i].tam && soma(m, L[i].tam) == L[i].soma, "arquivo inteiro");
        uint32_t p = 0, k = 1; memset(m, 0, L[i].tam); while (p < L[i].tam) { p += disco_le(a, m + p, p, k); k = k * 7 % 9001 + 1; } ve(soma(m, L[i].tam) == L[i].soma, "em pedacos");
        if (L[i].tam) { int n = (L[i].tam + 2047) / 2048; memset(m, 0xAA, n * 2048); ve(disco_setores(L[i].lba, n, m) == n && soma(m, L[i].tam) == L[i].soma, "por setor"); int z = 0; for (int q = L[i].tam; q < n * 2048; q++) z |= m[q]; ve(!z, "fim do ultimo setor zerado"); }
    }
    ve(!disco_acha("NADA.BIN") && !disco_no_setor(99999), "arquivo que nao existe");
    CdlFILE f; ve(CdSearchFile(&f, "\\dados\\fase1.bin;1") && f.size == 98304, "CdSearchFile"); CdControl(2, (uint8_t *)&f.pos, NULL); CdRead(48, m, 0x80); ve(!CdReadSync(0, NULL) && soma(m, 98304) == L[5].soma, "CdRead");
    CdControl(6, (uint8_t *)&f.pos, NULL); for (int i = 0; i < 48; i++) { CdReady(0, NULL); CdGetSector(m + i * 2048, 3); CdGetSector(m + i * 2048 + 12, 509); } CdControl(9, NULL, NULL); ve(soma(m, 98304) == L[5].soma, "CdReady + CdGetSector"); free(m);
}
static void cartao(void) {
    cartao_init("KTST"); int e = cartao_estado(0); if (e) { printf("cartao: sem teste (%d)\n", e); debugf("cartao: sem teste (%d)\n", e); if (e != CARTAO_SEM_FORMATO) return; debugf("formatando o cartao virgem: %d\n", cartao_formata(0)); }
    static uint8_t a[8192], b[8192]; for (int i = 0; i < 8192; i++) a[i] = i < 600 ? i * 37 >> 2 : i % 512 < 40 ? i >> 5 : 0;
    int l0 = cartao_livre(0); ve(l0 > 8192, "espaco livre");
    ve(cartao_le(0, "SAVE UM", b, 8192) == CARTAO_NAO_HA, "save que nao existe"); ve(cartao_grava(0, "SAVE UM", a, 8192) == 0, "grava"); ve(cartao_le(0, "SAVE UM", b, 8192) == 8192 && !memcmp(a, b, 8192), "le"); int g = l0 - cartao_livre(0);
    for (int k = 0; k < 3; k++) { a[5]++; ve(cartao_grava(0, "SAVE UM", a, 8192) == 0 && cartao_le(0, "SAVE UM", b, 8192) == 8192 && !memcmp(a, b, 8192), "grava por cima"); } ve(l0 - cartao_livre(0) == g, "gravar por cima nao gasta mais espaco");
    ve(cartao_le(0, "SAVE UM", b, 100) == CARTAO_ESTRAGADO, "destino pequeno"); CartaoSave s[4]; ve(cartao_grava(0, "SAVE DOIS", a, 64) == 0 && cartao_lista(0, s, 4) == 2, "lista");
    /* energia cortada no meio da gravacao: uma nota pela metade com o save antigo ainda la */
    { dir_t d; char velho[80] = "", novo[80]; ve(cpakfs_mount(0, "cartao:/") >= 0, "monta"); for (int r = dir_findfirst("cartao:/", &d); !r; r = dir_findnext("cartao:/", &d)) if (!strncmp(d.d_name, "KTST.64-SAVEUM", 14)) snprintf(velho, sizeof velho, "cartao:/%.60s", d.d_name);
      ve(velho[0], "nome da nota"); strcpy(novo, velho); char *c = novo + strlen(novo) - 1; *c = *c == '1' ? '2' : '1'; FILE *f = fopen(velho, "rb"), *o = fopen(novo, "wb"); setvbuf(o, NULL, _IONBF, 0); fread(b, 1, 300, f); b[7] += 5; fwrite(b, 1, 300, o); fclose(f); fclose(o); cpakfs_unmount(0); }
    ve(cartao_le(0, "SAVE UM", b, 8192) == 8192 && !memcmp(a, b, 8192), "save antigo vale depois de gravacao interrompida"); a[9]++; ve(cartao_grava(0, "SAVE UM", a, 8192) == 0 && cartao_le(0, "SAVE UM", b, 8192) == 8192 && !memcmp(a, b, 8192) && l0 - cartao_livre(0) >= g, "grava depois da interrupcao");
    /* cartao cheio */
    { uint8_t *z = malloc(32768); uint32_t x = 1; for (int i = 0; i < 32768; i++) { x = x * 1103515245 + 12345; z[i] = x >> 16; } int n = cartao_livre(0); ve(cartao_grava(0, "ENCHE", z, n + 1024) == CARTAO_CHEIO, "nao cabe"); n = cartao_livre(0) / 256 * 256 - 256; ve(cartao_grava(0, "ENCHE", z, n) == 0, "enche"); a[9]++;
      ve(cartao_grava(0, "SAVE UM", a, 8192) == 0 && cartao_le(0, "SAVE UM", b, 8192) == 8192 && !memcmp(a, b, 8192), "cheio: troca no lugar"); ve(cartao_grava(0, "SAVE DOIS", z, 8192) == CARTAO_CHEIO && cartao_le(0, "SAVE DOIS", b, 8192) == 64, "cheio: o save antigo continua la"); ve(cartao_apaga(0, "ENCHE") == 0, "apaga"); free(z); }
    ve(!cartao_apaga(0, "SAVE UM") && !cartao_apaga(0, "SAVE DOIS") && cartao_apaga(0, "SAVE UM") == CARTAO_NAO_HA && cartao_livre(0) == l0, "devolve todo o espaco");
    int f = bu_open("bu00:BASLUS-00000ABC", 0x10200); ve(f >= 0 && bu_write(f, a, 8192) == 8192 && bu_close(f) == f, "bu: grava"); memset(b, 0, 8192); f = bu_open("bu00:BASLUS-00000ABC", 1); ve(f >= 0 && bu_read(f, b, 128) == 128 && bu_read(f, b + 128, 9999) == 8064 && bu_close(f) == f && !memcmp(a, b, 8192) && bu_erase("bu00:BASLUS-00000ABC"), "bu: le e apaga");
    printf("um save de 8192 ocupou %d bytes\n", g); debugf("um save de 8192 ocupou %d bytes\n", g);
}
int main(void) {
    debug_init_isviewer(); debug_init_usblog(); dfs_init(DFS_DEFAULT_LOCATION); display_init(RESOLUTION_320x240, DEPTH_16_BPP, 2, GAMMA_NONE, FILTERS_RESAMPLE); console_init(); timer_init(); ctl_init(); wait_ms(100); ctl_passo();
    uint32_t t = get_ticks_ms(); disco(); uint32_t u = get_ticks_ms(); cartao(); uint32_t w = get_ticks_ms(); printf("disco %lu ms, cartao %lu ms\n%d certos, %d errados\n", u - t, w - u, bons, ruins); debugf("disco %lu ms, cartao %lu ms\nRESULTADO %d certos, %d errados\n", u - t, w - u, bons, ruins);
    for (uint32_t a = ~0u;;) { wait_ms(16); ctl_passo(); uint32_t b = PadRead(0); if (b != a) { a = b; printf("controle: %08lx\n", b); debugf("controle: %08lx\n", b); uint8_t p[8]; ctl_pacote(0, p); debugf("pacote %02x %02x %02x %02x\n", p[0], p[1], p[2], p[3]); } console_render(); }
}
