/* tela64: a lista de primitivas do PS1 vira comandos do RDP. Ver tela64.h e o README. Vem dos ports de Diablo, Tekken 3 e Symphony of the Night. */
#include <libdragon.h>
#include <malloc.h>
#include <math.h>
#include <string.h>
#include "tela64.h"
#pragma GCC diagnostic ignored "-Wmisleading-indentation"
/* As funcoes do caminho comum ficam juntas na ROM, para uma nao expulsar a outra do cache de instrucoes (16 KB): QUENTE para poligonos, FIGURA para figuras.
 * Espalhadas, um triangulo custa mais que o dobro */
#define QUENTE __attribute__((noinline))      /* cada uma na sua secao: ordem/ordem.py escolhe o lugar */
#define FIGURA __attribute__((noinline, section(".text.tela64_b")))
/* o SDK preenche toda variavel local com um padrao (-ftrivial-auto-var-init); nos vetores do caminho quente isso custa mais que a propria conta */
#define SOLTO __attribute__((uninitialized))
#define COLD __attribute__((noinline))
/* contagem para medir (make com -DTELA64_CONTA): triangulos, cargas de TMEM, bytes de copia, retalhos, pontos recebidos, envios da lista */
#ifdef TELA64_CONTA
uint32_t tela64_conta[8];
#define CT(i, n) (tela64_conta[i] += (n))
#else
#define CT(i, n) ((void)0)
#endif
/* ------------------------------------------------------------------ memoria de texturas */
static uint16_t texmem[512][1024] __attribute__((aligned(64)));

enum { F_RAW = 0, F_CI4 = 1, F_CI8 = 2, F_MIX = 3, F_RDP = 4 };      /* F_RDP: pintada pelo proprio RDP, ja na cor do N64 (desenho fora da tela) */
#define CB 4                         /* celula = 16 palavras (32 bytes) de uma linha: texturas de 4 e 8 bits vizinhas nao dividem celula */
#define CM 63
static uint8_t  s_cfmt[512][64] __attribute__((aligned(8)));     /* formato de cada celula */
static uint16_t s_cgen[512][16];     /* muda a cada gravacao da celula (valida paletas e copias) */
static uint32_t s_ready[2][16][64];  /* por bloco de 32 linhas: linhas ja em CI4 [0] / CI8 [1] (bit 31 = primeira) */
static uint32_t s_bser[16][64];       /* numero de ordem da ultima gravacao no bloco (valida as copias guardadas) */
static uint32_t s_bwrite[16][64];    /* quadro da ultima gravacao no bloco */
static uint32_t s_frame = 16;        /* quadros desenhados (comeca alto: nada e "recente" no inicio) */
static uint16_t s_gen = 1;
static bool s_suja;
static uint32_t s_texstamp = 1;      /* muda quando qualquer textura e gravada ou troca de formato */
#define USE_FRAMES 6                 /* textura usada ha menos quadros que isto nao muda de formato no lugar */
#define DYN_FRAMES 6                 /* bloco gravado ha menos quadros que isto usa a copia de quadro */

static inline uint64_t rev4(uint64_t v) {     /* 4 palavras: inverte a ordem dos 4 texels de cada uma */
    v = ((v >> 8) & 0x00FF00FF00FF00FFull) | ((v & 0x00FF00FF00FF00FFull) << 8);
    return ((v >> 4) & 0x0F0F0F0F0F0F0F0Full) | ((v & 0x0F0F0F0F0F0F0F0Full) << 4);
}
static inline uint64_t rev8(uint64_t v) {
    return ((v >> 8) & 0x00FF00FF00FF00FFull) | ((v & 0x00FF00FF00FF00FFull) << 8);
}

/* imagem que o RSP ainda esta gravando (rsp_tela64.S): quem for ler ou escrever aquele pedaco da memoria de video espera antes */
static rspq_syncpoint_t s_rsp_sinc; static int s_rsp_r[4]; static bool s_rsp_voa;
static COLD void rsp_espera(void) { s_rsp_voa = false; rspq_syncpoint_wait(s_rsp_sinc); }
#define RSP_LIVRE(x0, y0, x1, y1) do { if (__builtin_expect(s_rsp_voa, 0) && (x0) < s_rsp_r[2] && (x1) > s_rsp_r[0] && (y0) < s_rsp_r[3] && (y1) > s_rsp_r[1]) rsp_espera(); } while (0)
/* 4 pontos de 15 bits do PS1 para os 4 do RDP: o mesmo que col5551 em cada um, e zero continua transparente */
static inline uint64_t cor4(uint64_t v) {
    uint64_t um = ((((v & 0x7FFF7FFF7FFF7FFFull) + 0x7FFF7FFF7FFF7FFFull) | v) >> 15) & 0x0001000100010001ull;
    return (v & 0x001F001F001F001Full) << 11 | (v & 0x03E003E003E003E0ull) << 1 | (v & 0x7C007C007C007C00ull) >> 9 | um;
}
static int s_rok[4] = {-1};
static uint16_t (*s_stp)[64];         /* o bit 15 dos pontos de cada celula passada para F_RDP por tex_16: o RDP nao tem lugar para ele, e aquela memoria pode ser outra textura */
static void cell_convert(int row, int col, int to) {
    s_texstamp++;
    uint64_t *p = (uint64_t *)&texmem[row][col << CB];
    int from = s_cfmt[row][col];
    if (from == to) return;
    if (from == F_RDP) { uint16_t *q = (uint16_t *)p; data_cache_hit_writeback_invalidate(q, 32); for (int i = 0; i < 16; i++) { uint16_t c = q[i]; q[i] = c >> 11 | (c >> 1 & 0x3E0) | (c << 9 & 0x7C00) | (s_stp ? s_stp[row][col] << i & 0x8000 : 0); } from = F_RAW; }
    if (to == F_RDP) { uint32_t b = 0; const uint16_t *q = (const uint16_t *)p; for (int i = 0; i < 16; i++) b = b << 1 | q[i] >> 15; if (from == F_RAW) s_stp[row][col] = b; }
    /* as duas trocas sao involucoes: desfaz a atual, faz a nova */
    for (int i = 0; i < 4; i++) {
        uint64_t v = p[i];
        if (from == F_CI4) v = rev4(v); else if (from == F_CI8) v = rev8(v);
        if (to == F_CI4) v = rev4(v); else if (to == F_CI8) v = rev8(v); else if (to == F_RDP) v = cor4(v);
        p[i] = v;
    }
    s_suja = true;
    if (s_cfmt[row][col] == F_RDP) s_rok[0] = -1; s_cfmt[row][col] = (uint8_t)to;
    uint32_t bit = 0x80000000u >> (row & 31), *a = &s_ready[0][row >> 5][col], *b = &s_ready[1][row >> 5][col];
    *a &= ~bit; *b &= ~bit;
    if (to == F_CI4) *a |= bit; else if (to == F_CI8) *b |= bit;
}


static void list_flush(void);
static bool s_bulk;                   /* carga grande (tela nova): fica parada, pode ser lida direto */
static void cells_to_raw(int x, int y, int w, int h, bool write) {
    if (w <= 0 || h <= 0) return;
    RSP_LIVRE(x, y, x + w, y + h);
    int c0 = x >> CB, c1 = (x + w - 1) >> CB;
    bool waited = false;
    if (write) s_gen++, s_texstamp++;
    for (int r = y; r < y + h; r++) {                                /* linha a linha, 4 celulas por conferida: quase sempre ja estao como o jogo gravou */
        int row = r & 511; const uint8_t *f = s_cfmt[row]; uint16_t *g = s_cgen[row];
        for (int c = c0; c <= c1;) {
            int col = c & CM;
            if (!(col & 3) && c + 3 <= c1 && !*(const uint32_t __attribute__((may_alias)) *)(f + col)) c += 4;      /* F_RAW = 0 */
            else {
                if (f[col] != F_RAW) {
                    if (!waited) { list_flush(); rspq_wait(); waited = true; }     /* o RDP pode estar lendo esta celula */
                    cell_convert(row, col, F_RAW);
                }
                c++;
            }
            if (write) g[col >> 2] = s_gen;
        }
    }
    if (write) for (int c = c0; c <= c1; c++) for (int b = y >> 5; b <= (y + h - 1) >> 5; b++) { s_bwrite[b & 15][c & CM] = s_frame - (s_bulk ? 32 : 0); s_bser[b & 15][c & CM] = s_texstamp; }
}
static void gfx_tex_write_begin(int x, int y, int w, int h) { cells_to_raw(x, y, w, h, true); }
static void gfx_tex_read_begin(int x, int y, int w, int h) { cells_to_raw(x, y, w, h, false); }

static void gfx_texmem_reset(void) {
    rspq_wait();
    memset(texmem, 0, sizeof(texmem));
    data_cache_hit_writeback(texmem, sizeof(texmem));
    memset(s_cfmt, 0, sizeof(s_cfmt)); memset(s_ready, 0, sizeof(s_ready));
    s_gen++;
    for (int r = 0; r < 512; r++) for (int c = 0; c < 16; c++) s_cgen[r][c] = s_gen;
}

/* linhas y..y+h-1 que caem no bloco b */
static inline uint32_t row_mask(int b, int y, int h) {
    int r0 = y - b * 32, r1 = r0 + h - 1;
    if (r0 < 0) r0 = 0;
    if (r1 > 31) r1 = 31;
    return (0xFFFFFFFFu >> r0) & (0xFFFFFFFFu << (31 - r1));
}
/* Quem usou cada bloco ha pouco, por formato: texturas de 4 e de 8 bits dividem celulas (letras em volta dos retratos do
 * menu) e o RDP so le a memoria depois; converter no lugar estragaria a outra. Nesse caso a segunda vai por copia. */
typedef struct { uint32_t frame, rows; } Use;
static Use s_use[2][16][64];
static inline void mark_use(int want, int b, int c, uint32_t m) {
    Use *u = &s_use[want - 1][b & 15][c & CM];
    if (s_frame - u->frame > USE_FRAMES) u->rows = 0;
    u->frame = s_frame; u->rows |= m;
}
static inline bool in_use(int fmt, int b, int c, uint32_t m) {
    const Use *u = &s_use[fmt - 1][b & 15][c & CM];
    return (u->rows & m) && s_frame - u->frame <= USE_FRAMES;
}
/* A area pode ser lida direto pelo RDP no formato "want"? (converte o que faltar) */
static bool __attribute__((noinline)) tex_convert(int want, int c0, int c1, int y, int h) {
    for (int b = y >> 5; b <= (y + h - 1) >> 5; b++) for (int c = c0; c <= c1; c++)
    {
        uint32_t m = row_mask(b, y, h) & ~s_ready[want - 1][b & 15][c & CM];
        if (m && (s_frame - s_bwrite[b & 15][c & CM] < DYN_FRAMES || in_use(want == F_CI4 ? F_CI8 : F_CI4, b, c, m))) return false;
    }
    RSP_LIVRE(c0 << CB, y, (c1 + 1) << CB, y + h); for (int c = c0; c <= c1; c++) for (int r = y; r < y + h; r++) if (s_cfmt[r & 511][c & CM] != want) cell_convert(r & 511, c & CM, want);
    for (int b = y >> 5; b <= (y + h - 1) >> 5; b++) for (int c = c0; c <= c1; c++) mark_use(want, b, c, row_mask(b, y, h));
    return true;
}
static inline bool tex_direct(int want, int hx, int n, int y, int h) {
    int c0 = hx >> CB, c1 = (hx + n - 1) >> CB, b0 = y >> 5, b1 = (y + h - 1) >> 5;
    for (int b = b0; b <= b1; b++) {
        uint32_t m = row_mask(b, y, h);
        for (int c = c0; c <= c1; c++) if (__builtin_expect(m & ~s_ready[want - 1][b & 15][c & CM], 0)) return tex_convert(want, c0, c1, y, h);
    }
    for (int b = b0; b <= b1; b++) { uint32_t m = row_mask(b, y, h); for (int c = c0; c <= c1; c++) mark_use(want, b, c, m); }
    return true;
}

/* Imagem de 16 bits parada (fundo de menu, tela de carga): passa uma vez para a cor do RDP, no lugar, e dai em diante e lida direto. So em celulas inteiras, para nao mexer em vizinha */
static COLD bool tex_16(int hx, int n, int y, int h) {
    if ((hx | n) & 15 || hx + n > 1024 || y + h > 512) return false;
    int c0 = hx >> CB, c1 = (hx + n - 1) >> CB;
    for (int b = y >> 5; b <= (y + h - 1) >> 5; b++) for (int c = c0; c <= c1; c++) { uint32_t m = row_mask(b, y, h); if (s_frame - s_bwrite[b][c] <= DYN_FRAMES || in_use(F_CI4, b, c, m) || in_use(F_CI8, b, c, m)) return false; }
    for (int r = y; r < y + h; r++) for (int c = c0; c <= c1; c++) if (s_cfmt[r][c] != F_RAW && s_cfmt[r][c] != F_RDP) return false;
    if (!s_stp && !(s_stp = calloc(512, sizeof *s_stp))) return false;
    RSP_LIVRE(hx, y, hx + n, y + h); for (int r = y; r < y + h; r++) for (int c = c0; c <= c1; c++) if (s_cfmt[r][c] == F_RAW) cell_convert(r, c, F_RDP);
    return true;
}

/* ------------------------------------------------------------------ quadro: lista de comandos + copias do quadro */
#define NFRAMES   2
#define LIST_SIZE (72 * 1024 + 2688)      /* as tres listas caem em partes diferentes do cache de dados (8 KB): a copia nao se atropela */
#define ARENA_SIZE (64 * 1024)
/* fora do .bss: durante um filme esta memoria vai para o decodificador (tela64_solta) */
static uint8_t *s_list[NFRAMES], *s_arena[NFRAMES];
static COLD void listas_pega(void) {                                             /* em pedacos, e depois das telas: assim cabe tambem na memoria picada que o filme deixa */
    if (s_list[0]) return;
    for (int i = 0; i < NFRAMES; i++) { s_list[i] = memalign(64, LIST_SIZE); assertf(s_list[i], "tela64: sem memoria para as listas de desenho"); data_cache_hit_writeback_invalidate(s_list[i], LIST_SIZE); }
    for (int i = 0; i < NFRAMES; i++) { s_arena[i] = memalign(64, ARENA_SIZE); assertf(s_arena[i], "tela64: sem memoria para as listas de desenho"); data_cache_hit_writeback_invalidate(s_arena[i], ARENA_SIZE); }
}
static rspq_syncpoint_t s_sync[NFRAMES];
static int s_fi = 0;
static uint32_t s_arena_pos = 0;
static uint32_t *s_w, *s_wstart, *s_wend;      /* cursor da lista */
static surface_t *s_fb = NULL;

/* A lista so e escrita: cria as linhas do cache de dados sem buscar da RAM (16 bytes por linha) */
static uint8_t *s_wready;
static inline void list_reserve(int bytes) {
    uint8_t *end = (uint8_t *)s_w + bytes, *p = s_wready;
    for (; p < end; p += 16) asm volatile("cache 0x0D, 0(%0)" :: "r"(p));
    s_wready = p;
}
#define W2(a, b) do { s_w[0] = (uint32_t)(a); s_w[1] = (uint32_t)(b); s_w += 2; } while (0)

/* comandos do RDP */
#define OP(c) ((uint32_t)(0xC0 | (c)) << 24)
enum { C_TEXRECT = 0x24, C_TEXRECT_FLIP = 0x25, C_SYNC_LOAD = 0x26, C_SYNC_PIPE = 0x27, C_SYNC_TILE = 0x28, C_SCISSOR = 0x2D,
       C_OTHER = 0x2F, C_LOAD_TLUT = 0x30, C_TILE_SIZE = 0x32, C_LOAD_TILE = 0x34, C_SET_TILE = 0x35, C_FILL = 0x36,
       C_FOG = 0x38, C_BLEND = 0x39, C_PRIM = 0x3A, C_COMBINE = 0x3C, C_TEXIMG = 0x3D };
enum { T_DRAW = 0, T_LOAD = 6, T_TLUT = 7 };

/* modos prontos (lidos do rdpq uma vez, no inicio) */
enum { B_OPAQUE, B_CONST, B_SUB, B_SHADE, B_ADD, B_MAIS, B_DUPLO, B_N };
enum { K_TEX, K_TEXFLAT, K_TEXSHADE, K_SHADE, K_FLAT, K_ADD, K_CLARAO, K_SOMBRA, K_SOMA2, K_LUZ, K_MENOS2, K_LUZ15, K_N };
static uint64_t s_som[B_N][2];     /* [mistura][sem paleta / com paleta] */
static uint64_t s_cc[K_N], s_som_plain;
#define BLEND_SUBTRACT RDPQ_BLENDER((FOG_RGB, FOG_ALPHA, MEMORY_RGB, INV_MUX_ALPHA))

static void gfx_init(void) {
    surface_t tmp = surface_alloc(FMT_RGBA16, 32, 32);
    rdpq_attach(&tmp, NULL);
    static const rdpq_combiner_t cc[K_N] = { RDPQ_COMBINER_TEX, RDPQ_COMBINER_TEX_FLAT, RDPQ_COMBINER_TEX_SHADE, RDPQ_COMBINER_SHADE, RDPQ_COMBINER_FLAT, RDPQ_COMBINER1((0, 0, 0, 0), (TEX0, 0, PRIM, 0)), RDPQ_COMBINER1((1, 0, PRIM, TEX0), (0, 0, 0, 1)), RDPQ_COMBINER1((TEX0, PRIM, ENV, 0), (0, 0, 0, 1)),
        RDPQ_COMBINER2((TEX0, 0, PRIM, TEX1), (0, 0, 0, 1), (0, 0, 0, COMBINED), (0, 0, 0, 1)), RDPQ_COMBINER1((1, 0, SHADE, TEX0), (0, 0, 0, 1)), RDPQ_COMBINER2((0, TEX0, PRIM, TEX1), (0, 0, 0, 1), (0, 0, 0, COMBINED), (0, 0, 0, 1)), RDPQ_COMBINER2((TEX0, 0, SHADE, 0), (0, 0, 0, TEX0), (COMBINED, 0, PRIM, COMBINED), (0, 0, 0, COMBINED)) };
    for (int b = 0; b < B_N; b++) for (int t = 0; t < 2; t++) {
        rdpq_set_mode_standard();
        rdpq_mode_antialias(AA_NONE); rdpq_mode_dithering(DITHER_NONE_NONE); rdpq_mode_filter(FILTER_POINT);
        rdpq_mode_alphacompare(1);
        rdpq_mode_tlut(t ? TLUT_RGBA16 : TLUT_NONE);
        rdpq_mode_combiner(RDPQ_COMBINER_TEX_FLAT);
        if (b == B_CONST) rdpq_mode_blender(RDPQ_BLENDER_MULTIPLY_CONST);
        if (b == B_SUB)   rdpq_mode_blender(BLEND_SUBTRACT);
        if (b == B_SHADE) rdpq_mode_blender(RDPQ_BLENDER_MULTIPLY);
        if (b == B_ADD)   { rdpq_mode_blender(RDPQ_BLENDER_MULTIPLY); if (t) rdpq_mode_tlut(TLUT_IA16); }
        if (b == B_DUPLO) rdpq_mode_combiner(cc[K_SOMA2]);
        if (b == B_MAIS)  rdpq_mode_blender(RDPQ_BLENDER_ADDITIVE);
        s_som[b][t] = rdpq_get_other_modes_raw();
    }
    rdpq_set_mode_standard(); rdpq_mode_combiner(RDPQ_COMBINER_TEX); s_som_plain = rdpq_get_other_modes_raw();
    for (int k = 0; k < K_N; k++) { rdpq_mode_combiner(cc[k]); s_cc[k] = rdpq_get_combiner_raw(); }
    rdpq_detach_wait();
    surface_free(&tmp);
}

/* estado corrente do RDP dentro da lista */
static int s_st_mode, s_st_comb, s_st_line, s_st_fog; static uint32_t s_st_prim;
static int s_img;                         /* 0 = texmem, 1 = outra */
typedef struct { uint16_t tp, w, h; uint8_t u, v; int fmt; } TKey;
static TKey s_tm;                         /* o que esta na TMEM */
static int s_scx0, s_scy0, s_scx1, s_scy1;
static int s_ln;                          /* linha da textura no ladrilho de carga (-1: nao se sabe) */

static bool s_suja;                       /* ha textura gravada ainda no cache da CPU */
static void list_submit(void) {
    if (s_w == s_wstart) return;
    CT(6, 1);
    W2(OP(C_SYNC_PIPE), 0); W2(OP(C_SYNC_TILE), 0); W2(OP(C_SYNC_LOAD), 0);
    if (s_suja) { s_suja = false; data_cache_writeback_invalidate_all(); } else data_cache_hit_writeback(s_wstart, (uint32_t)((uint8_t *)s_w - (uint8_t *)s_wstart));
    rdpq_exec(s_wstart, (int)((uint8_t *)s_w - (uint8_t *)s_wstart));
    s_wstart = s_w;
}
/* trecho em que os poligonos vao direto ao RSP (rsp_poli64.S), sem passar por esta lista. room() e list_flush() saem dele */
static bool s_forte; static int s_fraco;      /* o RSP esta na conta de dois passos, que clareia a textura ate 1,5 vez; ha quantos poligonos ninguem pede */
static bool s_inrsp; static void rsp_sai(void);
/* textura regravada no meio do quadro: o que ja foi desenhado com ela precisa sair antes (e o quadro nao pode ser repetido) */
static void list_flush(void) { if (s_w) { if (s_inrsp) rsp_sai(); list_submit(); } }
static void rdp_state_begin(void) {
    s_st_mode = s_st_comb = s_st_line = s_st_fog = -1; s_st_prim = 0; s_img = -1; s_tm.w = 0; s_ln = -1;
    W2(OP(C_SYNC_PIPE), 0); W2(OP(C_SYNC_TILE), 0); W2(OP(C_SYNC_LOAD), 0);
    W2(OP(C_TILE_SIZE), (T_DRAW << 24) | (1023 << 14) | (1023 << 2));      /* sem corte: a conta do canto nunca passa do carregado */
    W2(OP(0x3B), 0xFFFFFFFF);             /* branco: usado na conta das sombras */
    W2(OP(C_BLEND), 0x01);                /* limiar do alpha compare */
    W2(OP(C_SCISSOR) | (s_scx0 << 14) | (s_scy0 << 2), (s_scx1 << 14) | (s_scy1 << 2));
}
/* sem espaco na lista ou na area de copias: manda o que ha, espera e recomeca */
static uint32_t s_arena_ep;           /* a area de copias recomecou: as copias anteriores do quadro nao valem mais */
static COLD void frame_overflow(void) {
    if (s_inrsp) rsp_sai();
    s_arena_ep++;
    list_submit(); rspq_wait();
    s_w = s_wstart = (uint32_t *)s_list[s_fi]; s_wready = (uint8_t *)s_w; s_arena_pos = 0;
    list_reserve(512); rdp_state_begin();
}
static inline void room(void) { if (__builtin_expect(s_w > s_wend, 0)) frame_overflow(); list_reserve(512); if (__builtin_expect(s_inrsp, 0)) rsp_sai(); }
static uint8_t *arena_alloc(uint32_t size) {
    size = (size + 15) & ~15u;
    if (s_arena_pos + size > ARENA_SIZE) frame_overflow();
    uint8_t *p = &s_arena[s_fi][s_arena_pos]; s_arena_pos += size;
    return p;
}

static inline void set_mode(int blend, int tlut) {
    int m = blend * 2 + tlut;
    if (m != s_st_mode) {
        s_st_mode = m; uint64_t v = s_som[blend][tlut];
        W2(OP(C_SYNC_PIPE), 0);
        W2(OP(C_OTHER) | ((uint32_t)(v >> 32) & 0xFFFFFF), (uint32_t)v);
    }
}
static inline void set_comb(int k) {
    if (k != s_st_comb) {
        s_st_comb = k; uint64_t v = s_cc[k];
        W2(OP(C_SYNC_PIPE), 0);
        W2(OP(C_COMBINE) | ((uint32_t)(v >> 32) & 0xFFFFFF), (uint32_t)v);
    }
}
static inline void set_prim(uint32_t rgb) {
    rgb = (rgb << 8) | 0xFF;
    if (rgb != s_st_prim) { s_st_prim = rgb; W2(OP(C_PRIM), rgb); }
}
static inline void set_fog(int a) {
    if (a != s_st_fog) { s_st_fog = a; W2(OP(C_SYNC_PIPE), 0); W2(OP(C_FOG), a); }
}
static inline void set_image(int which, const void *addr, int width) {
    if (which == 0 && s_img == 0) return;
    s_img = which;
    W2(OP(C_SYNC_PIPE), 0);               /* no console a troca de imagem atropela o desenho em curso; os emuladores nao mostram */
    W2(OP(C_TEXIMG) | (2 << 19) | (width - 1), PhysicalAddr(addr));
}

/* ------------------------------------------------------------------ paletas */
/* Bit 15 da cor do jogo: num desenho semitransparente so as cores com o bit misturam; as outras saem opacas.
 * variante 0 = todas as cores, 1 = so as opacas, 2 = so as que misturam,
 * 3 = as que misturam, para a transparencia que soma: em vez da cor, o brilho (vira a transparencia) e a posicao entre dois tons (ca..cb) */
typedef struct { uint16_t clut, gen; uint8_t var, has_stp, has_opq, slot; uint16_t *mem; uint32_t tom; } PalEnt;
/* cor do poligono acima de 128 (r | g << 8 | b << 16): no PS1 ela clareia a textura ate o branco, e a conta do RDP so escurece. Entao a paleta ja sai clareada */
static uint32_t s_tom;
static inline uint16_t tinge(uint16_t c, uint32_t t) { if (!t) return c; int r = (c & 31) * (t & 255) >> 7, g = (c >> 5 & 31) * (t >> 8 & 255) >> 7, b = (c >> 10 & 31) * (t >> 16 & 255) >> 7; return (c & 0x8000) | (r > 31 ? 31 : r) | (g > 31 ? 31 : g) << 5 | (b > 31 ? 31 : b) << 10; }
#define PAL_HASH 512
#define PAL_MEM  1024
static PalEnt s_pal[PAL_HASH];
static uint16_t s_palmem[PAL_MEM][16] __attribute__((aligned(64)));
static int s_palnext = 0;
static struct { uint16_t *mem; } s_tlut[16];      /* o que esta em cada faixa de 16 cores da TMEM */
static int s_tlut_next = 0;
static uint16_t *s_tlut256 = NULL;

static inline uint16_t col5551(uint16_t c) {
    return (uint16_t)(((c & 0x001F) << 11) | ((c & 0x03E0) << 1) | ((c & 0x7C00) >> 9) | 1);
}
/* palavra como o jogo a gravou, sem mexer no formato da celula (a paleta pode dividir a celula com uma textura em uso) */
static inline uint16_t word_raw(int y, int x) {
    RSP_LIVRE(x, y, x + 1, y + 1); uint16_t c = texmem[y][x]; int f = s_cfmt[y][x >> CB];
    if (f == F_CI8) return __builtin_bswap16(c);
    if (f == F_RDP) return c >> 11 | (c >> 1 & 0x3E0) | (c << 9 & 0x7C00) | (s_stp ? s_stp[y][x >> CB] << (x & 15) & 0x8000 : 0);
    if (f == F_CI4) return (uint16_t)((c << 12) | ((c & 0x00F0) << 4) | ((c & 0x0F00) >> 4) | (c >> 12));
    return c;
}
/* paleta que so guarda a luz de cada cor (a maior das tres partes, com uma folga para a conta nunca estourar) */
static COLD void pal_luz(uint16_t *d, int y, int x) {
    for (int i = 0; i < 16; i++) {
        uint16_t v = word_raw(y, x + i); int m = v & 31; if ((v >> 5 & 31) > m) m = v >> 5 & 31; if ((v >> 10 & 31) > m) m = v >> 10 & 31;
        d[i] = v & 0x8000 && m ? 0xFF00 | (m >= 30 ? 255 : m * 255 / 31 + 9) : 0;
    }
}
static QUENTE PalEnt *pal_get(uint16_t clut, int var) {
    int x = (clut & 0x3F) * 16, y = (clut >> 6) & 0x1FF;
    PalEnt *e = &s_pal[(clut ^ (clut >> 6) ^ (var * 171) ^ (s_tom ^ s_tom >> 9 ^ s_tom >> 17)) & (PAL_HASH - 1)];
    uint16_t gen = s_cgen[y][x >> 6];
    if (__builtin_expect(e->mem && e->clut == clut && e->gen == gen && e->var == var && e->tom == s_tom, 1)) return e;
    if (s_palnext == PAL_MEM) { s_palnext = 0; memset(s_pal, 0, sizeof(s_pal)); frame_overflow(); for (int i = 0; i < 16; i++) s_tlut[i].mem = NULL; s_tlut256 = NULL; }
    uint16_t *d = s_palmem[s_palnext++];
    int stp = 0, opq = 0;
    for (int i = 0; i < 16; i++) {
        uint16_t c = word_raw(y, x + i);
        if (!c) { d[i] = 0; continue; }
        bool t = c & 0x8000;
        if (t) stp = 1; else opq = 1;
        d[i] = (var == 0 || (var == 1) != t) ? col5551(tinge(c, s_tom)) : 0;
    }
    if (var == 3) pal_luz(d, y, x);
    data_cache_hit_writeback(d, 32);
    e->clut = clut; e->gen = gen; e->tom = s_tom; e->var = (uint8_t)var; e->has_stp = (uint8_t)stp; e->has_opq = (uint8_t)opq; e->mem = d;
    return e;
}
static QUENTE int tlut4_bind(PalEnt *e) {
    int s = e->slot;
    if (s_tlut[s].mem == e->mem) return s;
    s = s_tlut_next; s_tlut_next = (s + 1) & 15;
    s_tlut[s].mem = e->mem; e->slot = (uint8_t)s; s_tlut256 = NULL;
    set_image(1, e->mem, 16);
    W2(OP(C_SYNC_LOAD), 0); W2(OP(C_SYNC_TILE), 0);
    W2(OP(C_SET_TILE) | (256 + s * 16), T_TLUT << 24);
    W2(OP(C_LOAD_TLUT), (T_TLUT << 24) | (15 << 14));
    s_tm.w = s_tm.w;                        /* texels ficam na outra metade da TMEM */
    return s;
}
/* paletas de 256 cores: ficam prontas de um quadro para o outro */
#define PAL256 32
static uint16_t s_p256[PAL256][256] __attribute__((aligned(64))); static struct { uint16_t clut, gen; bool ok; uint8_t var, stp, opq; uint32_t used, tom; } s_p256k[PAL256]; static int s_p256u;      /* s_p256u: a ultima pedida */
static uint32_t s_frame;
/* bit 15 de clut: em vez da cor, o brilho dela (branco com transparencia), para as misturas que somam ou subtraem */
static COLD uint16_t *pal256_get(uint16_t clut, int var) {
    int x = (clut & 0x3F) * 16, y = (clut >> 6) & 0x1FF, lum = clut >> 15, k = -1;
    uint16_t g = 0; for (int c = x >> 6; c <= (x + 255) >> 6; c++) g += s_cgen[y][c & 15] * (c + 1);
    #define IGUAL(i) (s_p256k[i].ok && s_p256k[i].clut == clut && s_p256k[i].gen == g && s_p256k[i].var == var && s_p256k[i].tom == s_tom)
    if (IGUAL(s_p256u)) k = s_p256u; else for (int i = 0; i < PAL256; i++) if (IGUAL(i)) { k = i; break; }
    if (k >= 0) { s_p256u = k; s_p256k[k].used = s_frame; return s_p256[k]; }
    k = 0; for (int i = 1; i < PAL256; i++) if (s_p256k[i].used < s_p256k[k].used) k = i;      /* a mais antiga: as deste quadro e do anterior o RDP ainda pode estar lendo */
    if (s_frame - s_p256k[k].used < 2 && s_p256k[k].ok) frame_overflow();
    s_p256u = k; uint16_t *d = s_p256[k]; int stp = 0, opq = 0;
    for (int i = 0; i < 256; i++) {
        uint16_t c = word_raw(y, (x + i) & 1023); if (!c) { d[i] = 0; continue; }
        bool m = c & 0x8000; if (m) stp = 1; else opq = 1;
        if (lum) { int l = c & 31; if ((c >> 5 & 31) > l) l = c >> 5 & 31; if ((c >> 10 & 31) > l) l = c >> 10 & 31; d[i] = l ? 0xFF00 | (l >= 30 ? 255 : l * 255 / 31 + 9) : 0; }
        else d[i] = var == 0 || (var == 1) != m ? col5551(tinge(c, s_tom)) : 0;
    }
    data_cache_hit_writeback(d, 512); s_p256k[k].clut = clut; s_p256k[k].gen = g; s_p256k[k].var = var; s_p256k[k].tom = s_tom; s_p256k[k].stp = stp; s_p256k[k].opq = opq; s_p256k[k].used = s_frame; s_p256k[k].ok = true;
    return d;
}
static COLD void tlut8_var(uint16_t clut, int var) {
    uint16_t *s_pal256_mem = pal256_get(clut, var);
    if (s_tlut256 == s_pal256_mem) return;
    s_tlut256 = s_pal256_mem;
    for (int i = 0; i < 16; i++) s_tlut[i].mem = NULL;
    set_image(1, s_pal256_mem, 256);
    W2(OP(C_SYNC_LOAD), 0); W2(OP(C_SYNC_TILE), 0);
    W2(OP(C_SET_TILE) | 256, T_TLUT << 24);
    W2(OP(C_LOAD_TLUT), (T_TLUT << 24) | (255 << 14));
}

static void tlut8_bind(uint16_t clut) { tlut8_var(clut, 0); }

/* ------------------------------------------------------------------ textura na TMEM */
static inline int tex_bytes(int depth, int w, int su) {       /* bytes por linha na TMEM */
    return depth == 0 ? ((w + su + 15) & ~15) >> 1 : depth == 1 ? (w + su + 7) & ~7 : ((w + 3) & ~3) * 2;
}
static inline bool tex_fits(int depth, int w, int h, int su) { return tex_bytes(depth, w, su) * h <= 2048; }      /* a outra metade da TMEM e' das paletas */
static QUENTE void tex_pick(int depth, int w, int h, int *tw, int *th) {
    int worst = depth == 0 ? 3 : depth == 1 ? 1 : 0, hh = h > 64 ? 64 : h, ww = w;
    while (ww > 8 && !tex_fits(depth, ww, hh, worst)) ww -= 4;
    while (hh > 1 && !tex_fits(depth, ww, hh, worst)) hh--;
    *tw = ww; *th = hh;
}

/* Copias dentro do quadro: so para o que acabou de ser gravado (sprites descomprimidos, telas em carga) */
typedef struct { uint16_t tp; uint8_t u, v; uint16_t w, h; uint32_t frame; uint16_t gen; uint8_t *p; uint32_t ep; } StageEnt;
static StageEnt s_stage[64];

static COLD uint8_t *stage_copy(int depth, int tp, int hx, int n, int y, int h, int rb, int u, int v, int w) {
    uint16_t gen = s_cgen[y & 511][(hx >> 6) & 15] + s_cgen[(y + h - 1) & 511][((hx + n - 1) >> 6) & 15] * 3;
    StageEnt *e = &s_stage[(u + v * 7 + tp * 13) & 63];
    if (e->frame == s_frame && e->ep == s_arena_ep && e->tp == tp && e->u == u && e->v == v && e->w == w && e->h == h && e->gen == gen) return e->p;
    /* textura parada que divide celula com outra de formato diferente: a copia fica pronta de um quadro para o outro */
    static struct { uint16_t tp, hx, n, y, h, rb; uint8_t depth; uint32_t made, used, ser; } keep[16]; static uint8_t kmem[16][2048] __attribute__((aligned(16)));
    uint32_t wr = 0, sr = 0; for (int b = y >> 5; b <= (y + h - 1) >> 5; b++) for (int c = hx >> CB; c <= (hx + n - 1) >> CB; c++) { if (s_bwrite[b & 15][c & CM] > wr) wr = s_bwrite[b & 15][c & CM]; if (s_bser[b & 15][c & CM] > sr) sr = s_bser[b & 15][c & CM]; }
    int ks = -1;
    if (s_frame - wr > DYN_FRAMES && rb * h <= 2048) {
        for (int i = 0; i < 16; i++) {
            if (keep[i].made && keep[i].ser >= sr && keep[i].tp == tp && keep[i].hx == hx && keep[i].n == n && keep[i].y == y && keep[i].h == h && keep[i].rb == rb && keep[i].depth == depth) { keep[i].used = s_frame; return kmem[i]; }
            if (s_frame - keep[i].used > 3 && (ks < 0 || keep[i].used < keep[ks].used)) ks = i;
        }
    }
    uint8_t *buf;
    if (ks >= 0) { buf = kmem[ks]; keep[ks].tp = tp; keep[ks].hx = hx; keep[ks].n = n; keep[ks].y = y; keep[ks].h = h; keep[ks].rb = rb; keep[ks].depth = depth; keep[ks].made = keep[ks].used = s_frame; keep[ks].ser = s_texstamp; }
    else buf = arena_alloc(rb * h);
    RSP_LIVRE(hx, y, hx + rb / 2, y + h); CT(2, rb * h); int want = depth == 0 ? F_CI4 : depth == 1 ? F_CI8 : F_RAW, dn = rb / 2;
    if (depth < 2 && hx + dn <= 1024) {                          /* caso comum: de como o jogo gravou para o formato do RDP, 4 palavras por vez */
        bool raw = true; for (int r = 0; r < h && raw; r++) for (int c = hx >> CB; c <= (hx + dn - 1) >> CB; c++) if (s_cfmt[(y + r) & 511][c & CM] != F_RAW) { raw = false; break; }
        if (raw) {
            for (int r = 0; r < h; r++) {
                const uint16_t *s = &texmem[(y + r) & 511][hx]; uint64_t *d = (uint64_t *)(buf + r * rb);
                for (int i = 0; i < dn; i += 4, s += 4, d++) { uint64_t v; asm("ldl %0, 0(%1); ldr %0, 7(%1)" : "=&r"(v) : "r"(s)); *d = depth ? rev8(v) : rev4(v); }
            }
            goto pronto;
        }
    }
    for (int r = 0; r < h; r++) {
        int row = (y + r) & 511; const uint16_t *s = texmem[row]; uint16_t *d = (uint16_t *)(buf + r * rb);
        if (depth >= 2 && hx + dn <= 1024) {                     /* 16 bits, 4 pontos por vez */
            bool raw = true; for (int c = hx >> CB; c <= (hx + dn - 1) >> CB; c++) if (s_cfmt[row][c] == F_RDP || s_cfmt[row][c] != F_RAW) { raw = false; break; }
            if (raw) {
                const uint16_t *q = s + hx; uint64_t *o = (uint64_t *)d;
                for (int i = 0; i < dn; i += 4, q += 4) { uint64_t v; asm("ldl %0, 0(%1); ldr %0, 7(%1)" : "=&r"(v) : "r"(q)); *o++ = cor4(v); }
                continue;
            }
        }
        for (int i = 0; i < dn; i++) {
            int x = (hx + i) & 1023; uint16_t c = s[x]; int f = s_cfmt[row][x >> CB];
            if (depth >= 2) { c = word_raw(row, x); d[i] = c ? col5551(c) : 0; continue; }
            if (f != want) {
                if (f == F_CI4 || want == F_CI4) { if (f != F_CI8) c = (uint16_t)(((c & 0x000F) << 12) | ((c & 0x00F0) << 4) | ((c & 0x0F00) >> 4) | (c >> 12)); else { c = __builtin_bswap16(c); c = (uint16_t)(((c & 0x000F) << 12) | ((c & 0x00F0) << 4) | ((c & 0x0F00) >> 4) | (c >> 12)); } if (f == F_CI4 && want == F_CI8) c = __builtin_bswap16(c); }
                else c = __builtin_bswap16(c);
            }
            d[i] = c;
        }
    }
pronto:
    s_suja = true;
    e->frame = s_frame; e->tp = (uint16_t)tp; e->u = (uint8_t)u; e->v = (uint8_t)v; e->w = (uint16_t)w; e->h = (uint16_t)h; e->gen = gen; e->p = buf; e->ep = s_arena_ep;
    return buf;
}

/* figura direta (cor de 16 bits) que esta na tela do jogo (a atual ou a anterior) ou que o RDP pintou fora da tela: carrega de la, sem copia */
/* as areas da memoria de video que o jogo mostra na tela: nao moram em texmem, e sim nas imagens do N64 */
typedef struct { int x, y, w, h; surface_t *fb; } Area;
static Area s_area[2]; static int s_na, s_da, s_dn = -1; static bool s_aberto, s_naotela;      /* quantas; a que esta sendo desenhada; a que esta no ar */
static int area_de(int x, int y, int w, int h) { for (int i = 0; i < s_na; i++) { Area *a = &s_area[i]; if (x >= a->x && y >= a->y && x + w <= a->x + a->w && y < a->y + a->h) return i; } return -1; }
static COLD bool tex_tela(int hx, int y, int w, int h, int line) {
    const void *a = NULL; int larg = 0, ar = area_de(hx, y, w, h);
    if (ar >= 0) { Area *q = &s_area[ar]; surface_t *f = ar == s_da ? s_fb : q->fb; if (!f || f->stride / 2 != q->w) return false; a = f->buffer; larg = q->w; hx -= q->x; y -= q->y; if (y + h > q->h) h = q->h - y; }
    else {
        int c0 = hx >> CB, c1 = (hx + w - 1) >> CB;      /* a ultima area conferida fica guardada: ler a tabela inteira a cada figura custa caro */
        if (!(c0 >= s_rok[0] && c1 <= s_rok[1] && y >= s_rok[2] && y + h <= s_rok[3] && s_rok[0] >= 0)) {
            for (int r = 0; r < h; r++) for (int c = c0; c <= c1; c++) if (s_cfmt[(y + r) & 511][c & CM] != F_RDP) return false;
            if (s_rok[0] >= 0 && s_rok[0] == c0 && s_rok[1] == c1 && s_rok[3] == y) s_rok[3] = y + h; else { s_rok[0] = c0; s_rok[1] = c1; s_rok[2] = y; s_rok[3] = y + h; }
        }
        a = texmem; larg = 1024; }
    W2(OP(C_SYNC_PIPE), 0); W2(OP(C_TEXIMG) | (2 << 19) | (larg - 1), PhysicalAddr(a)); s_img = -1; s_ln = -1;
    W2(OP(C_SET_TILE) | (2 << 19) | (line << 9), T_LOAD << 24); W2(OP(C_LOAD_TILE) | (hx << 14) | (y << 2), (T_LOAD << 24) | ((hx + w - 1) << 14) | ((y + h - 1) << 2));
    return true;
}
/* Deixa a regiao (u,v,w,h) da pagina em T_DRAW. Devolve o deslocamento em S. pal: faixa de paleta (CI4). */
static QUENTE int tex_bind(int tpage, int u, int v, int w, int h, int pal) {
    int depth = (tpage >> 7) & 3; if (depth == 3) depth = 2;
    int tp = tpage & 0x19F;
    int sh = depth == 0 ? 2 : depth == 1 ? 1 : 0, su = u & ((1 << sh) - 1);
    int rb = tex_bytes(depth, w, su), line = rb >> 3;
    int fmt = depth < 2 ? 2 : 0, siz = depth == 0 ? 0 : depth == 1 ? 1 : 2;
    int cfg = (depth << 16) | (line << 4) | pal;
    if (!(s_tm.w == w && s_tm.h == h && s_tm.tp == tp && s_tm.u == u && s_tm.v == v)) {
        int hx = ((tpage & 15) << 6) + (u >> sh), y = ((tpage & 16) << 4) + v;
        int n = (w + su + (1 << sh) - 1) >> sh;             /* palavras por linha */
        int want = depth == 0 ? F_CI4 : F_CI8;
        CT(1, 1); W2(OP(C_SYNC_LOAD), 0); W2(OP(C_SYNC_TILE), 0);
        if (depth == 2 && !s_naotela && (tex_tela(hx, y, w, h, line) || (tex_16(hx, n, y, h) && tex_tela(hx, y, w, h, line)))) ;
        else if (depth < 2 && hx + n <= 1024 && tex_direct(want, hx, n, y, h)) {
            set_image(0, texmem, 1024);
            if (s_ln != line) { s_ln = line; W2(OP(C_SET_TILE) | (2 << 19) | (line << 9), T_LOAD << 24); }
            W2(OP(C_LOAD_TILE) | (hx << 14) | (y << 2), (T_LOAD << 24) | ((hx + n - 1) << 14) | ((y + h - 1) << 2));
        } else {
            uint32_t *before = s_wstart;
            const uint8_t *b = stage_copy(depth, tp, hx, n, y, h, rb, u, v, w);
            if (s_wstart != before) { W2(OP(C_SYNC_LOAD), 0); }   /* a lista recomecou no meio */
            set_image(1, b, rb / 2);
            if (s_ln != line) { s_ln = line; W2(OP(C_SET_TILE) | (2 << 19) | (line << 9), T_LOAD << 24); }
            W2(OP(C_LOAD_TILE), (T_LOAD << 24) | ((rb / 2 - 1) << 14) | ((h - 1) << 2));
        }
        s_tm.w = (uint16_t)w; s_tm.h = (uint16_t)h; s_tm.tp = (uint16_t)tp; s_tm.u = (uint8_t)u; s_tm.v = (uint8_t)v;
        W2(OP(C_SET_TILE) | (fmt << 21) | (siz << 19) | (line << 9), (T_DRAW << 24) | (pal << 20));
        s_tm.fmt = cfg;
    } else if (s_tm.fmt != cfg) {                            /* mesma textura, outra paleta (sombra, destaque) */
        W2(OP(C_SYNC_TILE), 0);
        W2(OP(C_SET_TILE) | (fmt << 21) | (siz << 19) | (line << 9), (T_DRAW << 24) | (pal << 20));
        s_tm.fmt = cfg;
    }
    return su;
}

/* ------------------------------------------------------------------ primitivas */
/* Recorta na janela e escreve; fora dela escreve comandos vazios do mesmo tamanho (o registro reaproveita o lugar) */
static inline uint32_t *put_fill(uint32_t *o, int x0, int y0, int x1, int y1, int cx0, int cy0, int cx1, int cy1) {
    if (x0 < cx0) x0 = cx0;
    if (y0 < cy0) y0 = cy0;
    if (x1 > cx1) x1 = cx1;
    if (y1 > cy1) y1 = cy1;
    if (x1 <= x0 || y1 <= y0) { o[0] = o[1] = 0; return o + 2; }
    o[0] = OP(C_FILL) | (x1 << 14) | (y1 << 2); o[1] = (x0 << 14) | (y0 << 2);
    return o + 2;
}
/* S corre em X e T em Y; sx/sy = +1/-1; s0/t0 = texel do pixel de cima a esquerda. flip = S em Y (passo sx) e T em X (passo sy) */
static inline uint32_t *put_rect(uint32_t *o, int flip, int x0, int y0, int x1, int y1, int s0, int t0, int sx, int sy, int cx0, int cy0, int cx1, int cy1) {
    if (x0 < cx0) { if (flip) t0 += sy * (cx0 - x0); else s0 += sx * (cx0 - x0); x0 = cx0; }
    if (y0 < cy0) { if (flip) s0 += sx * (cy0 - y0); else t0 += sy * (cy0 - y0); y0 = cy0; }
    if (x1 > cx1) x1 = cx1;
    if (y1 > cy1) y1 = cy1;
    if (x1 <= x0 || y1 <= y0) { o[0] = o[1] = o[2] = o[3] = 0; return o + 4; }
    o[0] = OP(C_TEXRECT + flip) | (x1 << 14) | (y1 << 2); o[1] = (T_DRAW << 24) | (x0 << 14) | (y0 << 2);
    o[2] = (s0 << 21) | ((t0 << 5) & 0xFFFF); o[3] = ((uint32_t)(sx * 1024) << 16) | ((sy * 1024) & 0xFFFF);
    return o + 4;
}
static inline __attribute__((always_inline)) bool off_window(int x0, int y0, int x1, int y1) {
    int e = 0;
    return x0 >= s_scx1 + e || y0 >= s_scy1 + e || x1 <= s_scx0 - e || y1 <= s_scy0 - e;
}
static inline void emit_fill(int x0, int y0, int x1, int y1) {
    if (off_window(x0, y0, x1, y1)) return;

    s_w = put_fill(s_w, x0, y0, x1, y1, s_scx0, s_scy0, s_scx1, s_scy1);
}
static FIGURA void emit_rect_any(int flip, int x0, int y0, int x1, int y1, int s0, int t0, int sx, int sy) {
    if (off_window(x0, y0, x1, y1)) return;

    s_w = put_rect(s_w, flip, x0, y0, x1, y1, s0, t0, sx, sy, s_scx0, s_scy0, s_scx1, s_scy1);
}
static inline void emit_rect(int x0, int y0, int x1, int y1, int s0, int t0, int sx, int sy) { emit_rect_any(0, x0, y0, x1, y1, s0, t0, sx, sy); }
static inline void emit_rect_flip(int x0, int y0, int x1, int y1, int s0, int t0, int sy, int tx) { emit_rect_any(1, x0, y0, x1, y1, s0, t0, sy, tx); }

static inline int pisoi(float f) { int r; asm("floor.w.s %1, %1; mfc1 %0, %1" : "=r"(r), "+f"(f)); return r; }
typedef struct { float x, y, u, v, r, g, b, a; } TVtx;      /* cor em 0..255 */
static inline int32_t fx16(float f) { if (f > 32767.0f) f = 32767.0f; if (f < -32767.0f) f = -32767.0f; return (int32_t)(f * 65536.0f); }
#define fminf(a, b) ({ float a_ = (a), b_ = (b); a_ < b_ ? a_ : b_; })
#define fmaxf(a, b) ({ float a_ = (a), b_ = (b); a_ > b_ ? a_ : b_; })
#define fabsf(a) __builtin_fabsf(a)
static inline void coefs(const float a[4], const float dx[4], const float de[4], const float dy[4]) {
    SOLTO int32_t A[4], X[4], E[4], Y[4];
    for (int i = 0; i < 4; i++) { A[i] = fx16(a[i]); X[i] = fx16(dx[i]); E[i] = fx16(de[i]); Y[i] = fx16(dy[i]); }
    #define HI(p, q) (((uint32_t)(p) & 0xFFFF0000u) | ((uint32_t)(q) >> 16))
    #define LO(p, q) (((uint32_t)(p) << 16) | ((uint32_t)(q) & 0xFFFF))
    W2(HI(A[0], A[1]), HI(A[2], A[3])); W2(HI(X[0], X[1]), HI(X[2], X[3]));
    W2(LO(A[0], A[1]), LO(A[2], A[3])); W2(LO(X[0], X[1]), LO(X[2], X[3]));
    W2(HI(E[0], E[1]), HI(E[2], E[3])); W2(HI(Y[0], Y[1]), HI(Y[2], Y[3]));
    W2(LO(E[0], E[1]), LO(E[2], E[3])); W2(LO(Y[0], Y[1]), LO(Y[2], Y[3]));
}
/* triangulo qualquer. kind: bit0 = textura, bit1 = cor por vertice */
static QUENTE void emit_tri(const TVtx *a, const TVtx *b, const TVtx *c, int kind, float su, float sv) {
    if (a->y > b->y) { const TVtx *t = a; a = b; b = t; }
    if (b->y > c->y) { const TVtx *t = b; b = c; c = t; }
    if (a->y > b->y) { const TVtx *t = a; a = b; b = t; }
    int Y1 = pisoi(a->y * 4), Y2 = pisoi(b->y * 4), Y3 = pisoi(c->y * 4); float y1 = Y1 * 0.25f, y2 = Y2 * 0.25f, y3 = Y3 * 0.25f;
    float hx = c->x - a->x, hy = y3 - y1, mx = b->x - a->x, my = y2 - y1, lx = c->x - b->x, ly = y3 - y2;
    float nz = hx * my - hy * mx;
    CT(0, 1); if (fabsf(nz) < 0.05f || hy <= 0) return;
    float af = -1.0f / nz, ish = hx / hy, ism = my > 0 ? mx / my : 0, isl = ly > 0 ? lx / ly : 0;
    float fy = (Y1 & 3) * -0.25f;
    room();
    int op = 0x08 | ((kind & 1) ? 2 : 0) | ((kind & 2) ? 4 : 0);
    W2(OP(op) | ((nz < 0) << 23) | (Y3 & 0x3FFF), ((Y2 & 0x3FFF) << 16) | (Y1 & 0x3FFF));
    W2(fx16(b->x), fx16(isl)); W2(fx16(a->x + fy * ish), fx16(ish)); W2(fx16(a->x + fy * ism), fx16(ism));
    /* conta direta quando nenhum passo pode passar do limite (quase sempre): sem vetores no meio e sem conferir valor por valor */
    float lim = (fabsf(hx) + fabsf(mx) + hy) * fabsf(af);
    if (lim * (1 + fabsf(ish)) < 12.0f) {
        const float F = 65536.0f; float p = hy * af * F, q = my * af * F, u = mx * af * F, w = hx * af * F;
        #define CONTA(j, va, vb, vc) { float a0 = (va), m = (vb) - a0, h = (vc) - a0, x = p * m - q * h, y = u * h - w * m, e = y + x * ish; a0 = a0 * F + fy * e; A##j = (int32_t)a0; X##j = (int32_t)x; Y##j = (int32_t)y; E##j = (int32_t)e; }
        SOLTO int32_t A0, A1, A2, A3, X0, X1, X2, X3, Y0, Y_1, Y_2, Y_3, E0, E1, E2, E3;
        #define Y1 Y_1
        #define Y2 Y_2
        #define Y3 Y_3
        if (kind & 2) {
            CONTA(0, a->r, b->r, c->r) CONTA(1, a->g, b->g, c->g) CONTA(2, a->b, b->b, c->b)
            if (a->a == b->a && a->a == c->a) { A3 = (int32_t)(a->a * F); X3 = Y3 = E3 = 0; } else CONTA(3, a->a, b->a, c->a)
            W2(HI(A0, A1), HI(A2, A3)); W2(HI(X0, X1), HI(X2, X3)); W2(LO(A0, A1), LO(A2, A3)); W2(LO(X0, X1), LO(X2, X3));
            W2(HI(E0, E1), HI(E2, E3)); W2(HI(Y0, Y1), HI(Y2, Y3)); W2(LO(E0, E1), LO(E2, E3)); W2(LO(Y0, Y1), LO(Y2, Y3));
        }
        if (kind & 1) {
            CONTA(0, (a->u - su) * 32, (b->u - su) * 32, (c->u - su) * 32) CONTA(1, (a->v - sv) * 32, (b->v - sv) * 32, (c->v - sv) * 32)
            W2(HI(A0, A1), 0x7FFF0000); W2(HI(X0, X1), 0); W2(LO(A0, A1), 0); W2(LO(X0, X1), 0);
            W2(HI(E0, E1), 0); W2(HI(Y0, Y1), 0); W2(LO(E0, E1), 0); W2(LO(Y0, Y1), 0);
        }
        #undef Y1
        #undef Y2
        #undef Y3
        return;
    }
    for (int pass = 0; pass < 2; pass++) {
        float n = pass ? 2 : 4; SOLTO float A[4], M[4], H[4];
        if (pass == 0) {
            if (!(kind & 2)) continue;
            A[0] = a->r; A[1] = a->g; A[2] = a->b; A[3] = a->a; M[0] = b->r - a->r; M[1] = b->g - a->g; M[2] = b->b - a->b; M[3] = b->a - a->a;
            H[0] = c->r - a->r; H[1] = c->g - a->g; H[2] = c->b - a->b; H[3] = c->a - a->a;
        } else {
            if (!(kind & 1)) continue;
            A[0] = (a->u - su) * 32; A[1] = (a->v - sv) * 32; M[0] = (b->u - a->u) * 32; M[1] = (b->v - a->v) * 32; H[0] = (c->u - a->u) * 32; H[1] = (c->v - a->v) * 32;
            A[2] = 32767; A[3] = 0;
        }
        float X[4] = {0}, E[4] = {0}, Y[4] = {0};
        for (int i = 0; i < n; i++) {
            X[i] = (hy * M[i] - my * H[i]) * af; Y[i] = (mx * H[i] - hx * M[i]) * af; E[i] = Y[i] + X[i] * ish; A[i] += fy * E[i];
        }
        coefs(A, X, E, Y);
    }
}

/* --- poligono generico, dividido em pedacos que cabem na TMEM --- */
static inline TVtx tv_lerp(const TVtx *a, const TVtx *b, float t) {
    SOLTO TVtx o; const float *p = &a->x, *q = &b->x; float *d = &o.x;
    for (int i = 0; i < 8; i++) d[i] = p[i] + (q[i] - p[i]) * t;
    return o;
}
static int tv_clip(const TVtx *in, int n, TVtx *out, int axis_v, float bound, int keep_ge) {
    int m = 0;
    for (int i = 0; i < n; i++) {
        const TVtx *a = &in[i], *b = &in[(i + 1) % n];
        float da = (axis_v ? a->v : a->u) - bound, db = (axis_v ? b->v : b->u) - bound;
        if (!keep_ge) { da = -da; db = -db; }
        if (da >= 0) out[m++] = *a;
        if ((da >= 0) != (db >= 0)) out[m++] = tv_lerp(a, b, da / (da - db));
    }
    return m;
}
static void tv_fan(const TVtx *p, int n, int kind, float su, float sv) {
    for (int i = 1; i + 1 < n; i++) emit_tri(&p[0], &p[i], &p[i + 1], kind, su, sv);
}
static QUENTE void draw_tex_tri(const TVtx *a, const TVtx *b, const TVtx *c, int tpage, int pal, int kind) {
    int depth = (tpage >> 7) & 3; if (depth == 3) depth = 2;
    float minu = fminf(a->u, fminf(b->u, c->u)), maxu = fmaxf(a->u, fmaxf(b->u, c->u));
    float minv = fminf(a->v, fminf(b->v, c->v)), maxv = fmaxf(a->v, fmaxf(b->v, c->v));
    int tu = (int)minu, tv = (int)minv, w = (int)maxu - tu + 1, h = (int)maxv - tv + 1, mw, mh;
    tex_pick(depth, w, h, &mw, &mh);
    if (w <= mw && h <= mh) {
        room(); int su = tex_bind(tpage, tu, tv, w, h, pal);
        emit_tri(a, b, c, kind, (float)(tu - su), (float)tv);
        return;
    }
    int nu = (w + mw - 1) / mw, nv = (h + mh - 1) / mh;
    CT(4, nu * nv); for (int j = 0; j < nv; j++) for (int i = 0; i < nu; i++) {
        int x0 = tu + i * mw, y0 = tv + j * mh, ww = w - i * mw < mw ? w - i * mw : mw, hh = h - j * mh < mh ? h - j * mh : mh;
        SOLTO TVtx p[12], q[12]; p[0] = *a; p[1] = *b; p[2] = *c;
        int n = tv_clip(p, 3, q, 0, x0, 1);
        if (n >= 3) n = tv_clip(q, n, p, 0, x0 + mw, 0);
        if (n >= 3) n = tv_clip(p, n, q, 1, y0, 1);
        if (n >= 3) n = tv_clip(q, n, p, 1, y0 + mh, 0);
        if (n < 3) continue;
        room(); int su = tex_bind(tpage, x0, y0, ww, hh, pal);
        tv_fan(p, n, kind, (float)(x0 - su), (float)y0);
    }
}

/* abr1 (soma) sem estourar: transparente onde a luz e zero */
static void additive_shade(TVtx q[4]) {
    int best = 0;
    for (int i = 0; i < 4; i++) { q[i].a = fmaxf(q[i].r, fmaxf(q[i].g, q[i].b)); if (q[i].a > q[best].a) best = i; }
    for (int i = 0; i < 4; i++) if (q[i].a > 0) { float k = 255.0f / q[i].a; q[i].r *= k; q[i].g *= k; q[i].b *= k; }
    for (int i = 0; i < 4; i++) if (q[i].a <= 0) { q[i].r = q[best].r; q[i].g = q[best].g; q[i].b = q[best].b; }
}

static inline void set_blend(int semi, int abr, int tlut) {
    if (!semi) { set_mode(B_OPAQUE, tlut); return; }
    static const uint8_t f[4] = { 128, 217, 64, 51 };
    set_mode(abr == 2 ? B_SUB : B_CONST, tlut); set_fog(f[abr]);
}

static int s_wt = 320, s_ht = 240;               /* tela atual e a pedida */
static int s_tpage, s_ofx, s_ofy, s_bx, s_by;          /* deslocamento atual; canto da tela na memoria de video do jogo */
static int s_cx0, s_cy0; static bool s_fora;           /* desenho para fora da tela */

static int s_orx, s_ory; static bool s_alvo;           /* deslocamento pedido; true = pintando na memoria de texturas em vez da tela */
static int s_ax;      /* coluna onde comeca a area pintada: 0 ou 512, porque o RDP so conta ate 1023 */
static void alvo(bool fora) {
    static int ax; s_ofx = s_orx - (fora ? s_ax : s_bx); s_ofy = s_ory - (fora ? 0 : s_by); if (fora == s_alvo && (!fora || ax == s_ax)) return; s_alvo = fora; ax = s_ax;
    W2(OP(C_SYNC_PIPE), 0); W2(OP(C_SYNC_LOAD), 0); W2(OP(0x3F) | (2 << 19) | ((fora ? 1024 : s_wt) - 1), PhysicalAddr(fora ? (void *)&texmem[0][s_ax] : s_fb->buffer)); s_tm.w = 0;
}
/* este pedaco passa a guardar cores ja no formato do N64 */
static COLD void marca_rdp(int x0, int y0, int x1, int y1) {
    for (int r = y0; r < y1; r++) {
        data_cache_hit_writeback_invalidate(&texmem[r][x0 & ~15], (((x1 + 15) & ~15) - (x0 & ~15)) << 1);
        if (s_stp) for (int c = x0 >> CB; c <= (x1 - 1) >> CB; c++) s_stp[r][c] = 0;
        for (int c = x0 >> CB; c <= (x1 - 1) >> CB; c++) if (s_cfmt[r][c] != F_RDP) { s_cfmt[r][c] = F_RDP; uint32_t bit = ~(0x80000000u >> (r & 31)); s_ready[0][r >> 5][c] &= bit; s_ready[1][r >> 5][c] &= bit; s_cgen[r][c >> 2]++; }
    }
}
static COLD bool corte_fora(int x0, int y0, int x1, int y1) {
    if (x0 < 0 || y0 < 0 || x1 > 1024 || y1 > 512 || x1 - x0 > 512) return false;
    for (int i = 0; i < s_na; i++) if (x0 < s_area[i].x + s_area[i].w && x1 > s_area[i].x && y0 < s_area[i].y + s_area[i].h && y1 > s_area[i].y) return false;
    s_ax = x0 >= 512 ? 512 : 0; alvo(true); s_scx0 = x0 - s_ax; s_scy0 = y0; s_scx1 = x1 - s_ax; s_scy1 = y1; s_fora = false;
    marca_rdp(x0, y0, x1, y1);
    return true;
}
static void corte(int x0, int y0, int x1, int y1) {
    int a0 = x0, b0 = y0, a1 = x1, b1 = y1; if (x1 <= x0 || y1 <= y0) { s_fora = true; return; }
    x0 -= s_bx; x1 -= s_bx; y0 -= s_by; y1 -= s_by;
    s_fora = x0 >= s_wt || y0 >= s_ht || x1 <= 0 || y1 <= 0;
    if (s_fora && corte_fora(a0, b0, a1, b1)) { W2(OP(C_SCISSOR) | (s_scx0 << 14) | (s_scy0 << 2), (s_scx1 << 14) | (s_scy1 << 2)); return; }
    alvo(false); if (s_fora) { x0 = y0 = 0; x1 = y1 = 1; }
    s_scx0 = x0 < 0 ? 0 : x0; s_scy0 = y0 < 0 ? 0 : y0; s_scx1 = x1 > s_wt ? s_wt : x1; s_scy1 = y1 > s_ht ? s_ht : y1;
    W2(OP(C_SCISSOR) | (s_scx0 << 14) | (s_scy0 << 2), (s_scx1 << 14) | (s_scy1 << 2));
}
static inline int m2(int v) { return v < 128 ? v * 2 : 255; }

/* ------------------------------------------------------------------ cor e mistura */
/* transparencia que soma: o RDP soma sem parar no maximo (a cor daria a volta). Entao sao duas passadas: a primeira escurece o fundo
 * na medida da luz que vai entrar, a segunda soma as cores de verdade. O resultado nunca passa do branco. */
static COLD void soma_fundo(int abr, int r, int g, int b) {
    int m = r > g ? r : g; if (b > m) m = b; m = m2(m); if (abr == 3) m >>= 2;
    set_mode(B_ADD, 1); set_comb(K_ADD); if (s_st_prim != (uint32_t)m) { s_st_prim = m; W2(OP(C_SYNC_PIPE), 0); W2(OP(C_PRIM), m); }
}
static COLD void soma_cor(int abr, int raw, int luz, int r, int g, int b) {
    set_mode(B_MAIS, 1); if (luz) { set_comb(K_TEXSHADE); return; } if (raw && abr != 3) { set_comb(K_TEX); return; }
    if (raw) r = g = b = 128; r = m2(r); g = m2(g); b = m2(b); if (abr == 3) r >>= 2, g >>= 2, b >>= 2;
    set_comb(K_TEXFLAT); set_prim((uint32_t)r << 16 | g << 8 | b);
}
typedef struct { int semi, pal; } Passo;
/* prepara a passada k de um desenho com textura. false = nao ha mais passadas. luz: cor por canto */
static int s_soma;
/* sai da lista propria, deixa o codigo nativo desenhar com o rdpq e volta sem confiar em nada do que estava no RDP */
static surface_t *(*s_z)(void); void tela64_z(surface_t *(*z)(void)) { s_z = z; }
static COLD void nativo(void (*f)(void *), void *arg) {
    if (s_fora || s_alvo) return;
    room(); list_submit(); f(arg); rdp_state_begin(); for (int i = 0; i < 16; i++) s_tlut[i].mem = NULL; s_tlut256 = NULL;
}
static bool passo_(int k, int tp, uint16_t clut, int semi, int raw, int luz, int r, int g, int b, int *pal);
/* s_tomluz: tom comum aos cantos de um poligono com luz (ver poli) */
static uint32_t s_tomluz;
static inline bool passo(int k, int tp, uint16_t clut, int semi, int raw, int luz, int r, int g, int b, int *pal) { s_tom = luz ? s_tomluz : 0; bool v = passo_(k, tp, clut, semi, raw, luz, r, g, b, pal); s_tom = 0; return v; }
static QUENTE bool passo_(int k, int tp, uint16_t clut, int semi, int raw, int luz, int r, int g, int b, int *pal) {
    int depth = tp >> 7 & 3, abr = tp >> 5 & 3; if (depth == 3) depth = 2;
    *pal = 0; if (depth == 2 || raw || luz) ; else if (r > 128 || g > 128 || b > 128) s_tom = r | g << 8 | b << 16, r = g = b = 128;
    if (s_soma) {                        /* soma exata: 1 = so as cores opacas, na tela; 2 = so as que somam, no rascunho */
        if (k) return false;
        if (depth == 0) { PalEnt *e = pal_get(clut, 0); if (s_soma == 1 && !e->has_opq) return false; *pal = tlut4_bind(pal_get(clut, s_soma == 1 ? 1 : e->has_opq ? 2 : 0)); }
        else if (depth == 1) { pal256_get(clut, 0); if (s_soma == 1 && !s_p256k[s_p256u].opq) return false; tlut8_var(clut, s_soma == 1 ? 1 : s_p256k[s_p256u].opq ? 2 : 0); }
        else if (s_soma == 1) return false;
        semi = 0; goto cor;
    }
    if (depth == 0) {
        PalEnt *e = pal_get(clut, 0);
        if (semi && e->has_stp) {
            int j = k - e->has_opq; bool soma = abr & 1;
            if (j < 0) { e = pal_get(clut, 1); semi = 0; }
            else {
                if (j > soma) return false;
                if (soma) {
                    e = pal_get(clut, j == 0 ? 3 : e->has_opq ? 2 : 0); *pal = tlut4_bind(e);
                    if (!j) { if (raw) r = g = b = 128; soma_fundo(luz ? 1 : abr, r, g, b); } else soma_cor(abr, raw, luz, r, g, b);
                    return true;
                }
                if (e->has_opq) e = pal_get(clut, 2);
            }
        } else { if (k) return false; semi = 0; }
        *pal = tlut4_bind(e);
    } else {
        if (k > (depth == 1 && semi && (abr & 1))) return false;
        if (depth == 1) { if (semi && (abr & 1)) { tlut8_bind(k ? clut : clut | 0x8000); if (!k) { if (raw) r = g = b = 128; soma_fundo(luz ? 1 : abr, r, g, b); } else soma_cor(abr, raw, luz, r, g, b); return true; }
            if (semi && abr) { tlut8_bind(clut | 0x8000); set_mode(B_ADD, 1); set_comb(K_TEXFLAT); s_st_prim = 0xFF; W2(OP(C_SYNC_PIPE), 0); W2(OP(C_PRIM), s_st_prim); return true; } tlut8_bind(clut); }
    }
cor:
    if (luz && s_tomluz && !semi) { set_mode(B_DUPLO, 1); set_comb(K_LUZ15); set_prim(0x808080); return true; }      /* luz acima de 128: paleta clareada ate 1,5 e a conta multiplica por 1,5 */
    set_blend(semi, abr, depth < 2);
    if (luz) set_comb(K_TEXSHADE); else if (raw) set_comb(K_TEX); else { set_comb(K_TEXFLAT); set_prim((uint32_t)m2(r) << 16 | m2(g) << 8 | m2(b)); }
    return true;
}
/* cor lisa transparente: vira cor + transparencia */
static COLD void lisa(int semi, int r, int g, int b) {
    if (s_soma) semi = 0;
    int abr = s_tpage >> 5 & 3;
    if (!semi || !abr) { set_blend(semi, abr, 0); set_comb(K_FLAT); set_prim((uint32_t)r << 16 | g << 8 | b); return; }
    int a = r > g ? r : g; if (b > a) a = b; uint32_t c = 0;
    if (abr != 2 && a) c = (uint32_t)(r * 255 / a) << 24 | (g * 255 / a) << 16 | (b * 255 / a) << 8; if (abr == 3) a >>= 2;
    set_mode(B_SHADE, 0); set_comb(K_FLAT); s_st_prim = c | a; W2(OP(C_SYNC_PIPE), 0); W2(OP(C_PRIM), s_st_prim);
}
/* clarao grande (a tela toda fica clara): a propria tela entra como textura e a soma e' feita na conta da cor, que para no branco como no PS1 */
static COLD bool clarao(int semi, int r, int g, int b, int x0, int y0, int x1, int y1) {
    int abr = s_tpage >> 5 & 3; bool menos = abr == 2; if (!semi || !abr || s_soma) return false; if (abr == 3) r >>= 2, g >>= 2, b >>= 2;
    if (x0 < s_scx0) x0 = s_scx0; if (y0 < s_scy0) y0 = s_scy0; if (x1 > s_scx1) x1 = s_scx1; if (y1 > s_scy1) y1 = s_scy1; if (x1 <= x0 || y1 <= y0) return true; if (!s_alvo && !menos && (x1 - x0) * (y1 - y0) < 3000) return false;
    if (!(r | g | b)) return true; 
    if (r > 127 || g > 127 || b > 127) { int o = s_tpage; s_tpage = (s_tpage & ~0x60) | (menos ? 0x40 : 0x20); clarao(1, r >> 1, g >> 1, b >> 1, x0, y0, x1, y1); r -= r >> 1; g -= g >> 1; b -= b >> 1; s_tpage = o; }      /* a conta da cor so segura de -128 a 383: em duas vezes */
    set_mode(B_OPAQUE, 0); set_comb(menos ? K_SOMBRA : K_CLARAO); set_prim((uint32_t)r << 16 | g << 8 | b);
    W2(OP(C_SYNC_PIPE), 0); W2(OP(C_SYNC_TILE), 0); W2(OP(C_TEXIMG) | (2 << 19) | ((s_alvo ? 1024 : s_wt) - 1), PhysicalAddr(s_alvo ? (void *)&texmem[0][s_ax] : s_fb->buffer));
    W2(OP(C_SET_TILE) | (2 << 19) | (32 << 9), T_LOAD << 24); W2(OP(C_SET_TILE) | (2 << 19) | (32 << 9), T_DRAW << 24);
    for (int y = y0; y < y1; y += 8) for (int x = x0; x < x1; x += 124) {
        int a = x & ~3, w = x1 - x < 124 ? x1 - x : 124, h = y1 - y < 8 ? y1 - y : 8, e = (x + w + 3) & ~3; room();
        W2(OP(C_SYNC_PIPE), 0); W2(OP(C_SYNC_LOAD), 0); W2(OP(C_LOAD_TILE) | (a << 14) | (y << 2), (T_LOAD << 24) | ((e - 1) << 14) | ((y + h - 1) << 2));
        emit_rect(x, y, x + w, y + h, x - a, 0, 1, 1);
    }
    s_img = -1; s_ln = -1; s_tm.w = 0; s_tm.fmt = -1; return true;
}
/* figura direta (cor de 16 bits) somada ao fundo, sem mudar de tamanho: as duas entram como textura e a conta da cor faz a soma */
static COLD bool soma2(int x0, int y0, int w, int h, int u, int v, int tp, int raw, int r, int g, int b) {
    int dx = x0 < s_scx0 ? s_scx0 - x0 : 0, dy = y0 < s_scy0 ? s_scy0 - y0 : 0; x0 += dx; u += dx; w -= dx; y0 += dy; v += dy; h -= dy; if (x0 + w > s_scx1) w = s_scx1 - x0; if (y0 + h > s_scy1) h = s_scy1 - y0; if (w <= 0 || h <= 0) return true;
    int hx = ((tp & 15) << 6) + u, ty = ((tp & 16) << 4) + v; if (raw) r = g = b = 128;
    for (int j = 0; j < h; j += 4) for (int i = 0; i < w; i += 60) {
        int W = w - i < 60 ? w - i : 60, H = h - j < 4 ? h - j : 4, a = x0 + i, e = a + W; room();
        if (!tex_tela(hx + i, ty + j, W, H, 16)) return i + j > 0;
        set_mode(B_DUPLO, 0); set_comb(K_SOMA2); set_prim((uint32_t)m2(r) << 16 | m2(g) << 8 | m2(b));
        W2(OP(C_SYNC_TILE), 0); W2(OP(C_SET_TILE) | (2 << 19) | (16 << 9), T_DRAW << 24);
        W2(OP(C_SYNC_LOAD), 0); W2(OP(C_TEXIMG) | (2 << 19) | ((s_alvo ? 1024 : s_wt) - 1), PhysicalAddr(s_alvo ? (void *)&texmem[0][s_ax] : s_fb->buffer));
        W2(OP(C_SET_TILE) | (2 << 19) | (16 << 9) | 128, T_LOAD << 24); W2(OP(C_LOAD_TILE) | (a << 14) | ((y0 + j) << 2), (T_LOAD << 24) | ((e - 1) << 14) | ((y0 + j + H - 1) << 2));
        W2(OP(C_SET_TILE) | (2 << 19) | (16 << 9) | 128, 1 << 24); W2(OP(C_TILE_SIZE), (1 << 24) | (1023 << 14) | (1023 << 2));
        emit_rect(x0 + i, y0 + j, x0 + i + W, y0 + j + H, 0, 0, 1, 1);
    }
    s_img = -1; s_ln = -1; s_tm.w = 0; s_tm.fmt = -1; return true;
}
static void luz_alfa(TVtx *t, int n, int abr) {
    SOLTO TVtx q[4]; for (int i = 0; i < 4; i++) q[i] = t[i < n ? i : n - 1];
    additive_shade(q);
    for (int i = 0; i < n; i++) { float x = t[i].x, y = t[i].y; t[i] = q[i]; t[i].x = x; t[i].y = y; if (abr == 2) t[i].r = t[i].g = t[i].b = 0; else if (abr == 3) t[i].a *= 0.25f; }
}

/* retangulo com textura, para o caso de quase todos os personagens e do cenario: 4 bits, um pedaco so, sem mistura (ou toda misturada pela constante) */
static FIGURA bool ret4(int x, int y, int w, int h, int u, int v, int su, int sv, int tp, uint16_t clut, int semi, int cor) {
    if (off_window(x, y, x + w, y + h)) return true;
    int uu = su > 0 ? u : u - w + 1, vv = sv > 0 ? v : v - h + 1; if (uu < 0 || vv < 0 || uu + w > 256 || vv + h > 256) return false;
    int so = uu & 3, rb = ((w + so + 15) & ~15) >> 1; if (rb * h > 2048) return false;
    static PalEnt *ult; static uint32_t uclut = ~0u; static uint16_t ugen; PalEnt *e; int py = clut >> 6 & 511, px = (clut & 63) >> 2;
    if (uclut == clut && ugen == s_cgen[py][px] && ult->mem && ult->clut == clut && ult->var == 0) e = ult; else { e = pal_get(clut, 0); ult = e; uclut = clut; ugen = e->gen; }
    if (semi && e->has_stp) { if (e->has_opq || (tp >> 5 & 1)) return false; } else semi = 0;
    int hx = ((tp & 15) << 6) + (uu >> 2), yy = ((tp & 16) << 4) + vv, n = (w + so + 3) >> 2; if (hx + n > 1024) return false;
    room();
    int m = tp & 0x1F, line = rb >> 3; bool mesma = s_tm.w == w && s_tm.h == h && s_tm.tp == m && s_tm.u == uu && s_tm.v == vv;
    if (!mesma) {
        int c0 = hx >> CB, c1 = (hx + n - 1) >> CB, b0 = yy >> 5, b1 = (yy + h - 1) >> 5;
        for (int b = b0; b <= b1; b++) {
            uint32_t k = row_mask(b, yy, h);
            for (int c = c0; c <= c1; c++) { if (k & ~s_ready[0][b][c]) return false; Use *q = &s_use[0][b][c]; if (q->frame != s_frame || (k & ~q->rows)) { q->rows = q->frame == s_frame ? q->rows | k : k; q->frame = s_frame; } }
        }
    }
    int pal = e->slot; if (s_tlut[pal].mem != e->mem) pal = tlut4_bind(e);
    if (semi) set_blend(1, tp >> 5 & 3, 1); else set_mode(B_OPAQUE, 1);
    if (cor < 0) set_comb(K_TEX); else { set_comb(K_TEXFLAT); set_prim(cor); }
    int cfg = (line << 4) | pal;
    if (!mesma) {
        W2(OP(C_SYNC_LOAD), 0); if (s_img) set_image(0, texmem, 1024);
        if (s_ln != line) { s_ln = line; W2(OP(C_SYNC_TILE), 0); W2(OP(C_SET_TILE) | (2 << 19) | (line << 9), T_LOAD << 24); }
        W2(OP(C_LOAD_TILE) | (hx << 14) | (yy << 2), (T_LOAD << 24) | ((hx + n - 1) << 14) | ((yy + h - 1) << 2));
        s_tm.w = w; s_tm.h = h; s_tm.tp = m; s_tm.u = uu; s_tm.v = vv;
    }
    if (s_tm.fmt != cfg) { s_tm.fmt = cfg; W2(OP(C_SYNC_TILE), 0); W2(OP(C_SET_TILE) | (2 << 21) | (line << 9), (T_DRAW << 24) | (pal << 20)); }
    s_w = put_rect(s_w, 0, x, y, x + w, y + h, so + (su > 0 ? 0 : w - 1), sv > 0 ? 0 : h - 1, su, sv, s_scx0, s_scy0, s_scx1, s_scy1); return true;
}
/* ------------------------------------------------------------------ retangulo com textura */
/* x,y,w,h na tela; (u,v) = texel do canto de cima a esquerda; su,sv = +1 ou -1 */
static FIGURA void ret_tex(int x, int y, int w, int h, int u, int v, int su, int sv, int tp, uint16_t clut, int semi, int raw, int r, int g, int b) {
    if (off_window(x, y, x + w, y + h)) return;
    int depth = tp >> 7 & 3, pw, ph, pal; if (depth == 3) depth = 2;
    if (depth == 0 && !s_soma && (raw || !((r | g | b) > 128 && (r > 128 || g > 128 || b > 128))) && ret4(x, y, w, h, u, v, su, sv, tp, clut, semi, raw ? -1 : m2(r) << 16 | m2(g) << 8 | m2(b))) return;
    if (depth == 2 && semi && !s_soma && (tp & 0x60) == 0x20 && su > 0 && sv > 0 && soma2(x, y, w, h, u, v, tp, raw, r, g, b)) return;
    tex_pick(depth, w, h, &pw, &ph);
    for (int k = 0;; k++) {
        room(); if (!passo(k, tp, clut, semi, raw, 0, r, g, b, &pal)) break;
        for (int j = 0; j < h; j += ph) for (int i = 0; i < w; i += pw) {
            int ww = w - i < pw ? w - i : pw, hh = h - j < ph ? h - j : ph, X = x + i, Y = y + j;
            if (off_window(X, Y, X + ww, Y + hh)) continue;
            int uu = su > 0 ? u + i : u - i - ww + 1, vv = sv > 0 ? v + j : v - j - hh + 1;      /* menor texel do pedaco */
            room(); int o = tex_bind(tp, uu & 255, vv & 255, ww, hh, pal);
            int S = o + (su > 0 ? 0 : ww - 1), T = sv > 0 ? 0 : hh - 1;
            emit_rect(X, Y, X + ww, Y + hh, S, T, su, sv);
        }
    }
}
/* retangulo deitado com a figura esticada ou encolhida: um retangulo do RDP por pedaco. O ponto i mostra o texel u0 + du * i / w + 1/2, como no PS1 */
typedef struct { int p, q, a, n, s; } Peda;                 /* pontos [p, q), menor texel, quantos, coordenada (1/32) no primeiro ponto */
static inline Peda pedaco(int u0, int du, int m, int i, int max) {
    #define TX(k) ((u0 * 2 * m + 2 * du * (k) + m) / (2 * m))
    int d = du < 0 ? -du : du, j = d < max ? m : i + 1 + (max - 2) * m / d; if (j > m) j = m; if (j <= i) j = i + 1;      /* a figura inteira cabe: um pedaco so */
    int a = TX(i), b = TX(j - 1); if (a > b) { int t = a; a = b; b = t; }
    return (Peda){ i, j, a, b - a + 1, (u0 * 2 * m + 2 * du * i + m) * 16 / m - a * 32 };
}
static COLD void ret_esc(int x, int y, int w, int h, int u0, int v0, int du, int dv, int tp, uint16_t clut, int semi, int raw, int r, int g, int b) {
    if (off_window(x, y, x + w, y + h)) return;
    int depth = tp >> 7 & 3, pw, ph, pal; if (depth == 3) depth = 2; tex_pick(depth, (du < 0 ? -du : du) + 1, (dv < 0 ? -dv : dv) + 1, &pw, &ph); if (ph < 2) ph = 2;
    int ds = du * 1024 / w, dt = dv * 1024 / h;
    for (int k = 0;; k++) {
        room(); if (!passo(k, tp, clut, semi, raw, 0, r, g, b, &pal)) break;
        for (int j = 0; j < h;) {
            Peda V = pedaco(v0, dv, h, j, ph); j = V.q; if (y + V.p >= s_scy1 || y + V.q <= s_scy0) continue;
            for (int i = 0; i < w;) {
                Peda U = pedaco(u0, du, w, i, pw); i = U.q; if (x + U.p >= s_scx1 || x + U.q <= s_scx0) continue;
                room(); int o = tex_bind(tp, U.a & 255, V.a & 255, U.n, V.n, pal), s0 = U.s + o * 32, T0 = V.s, X0 = x + U.p, Y0 = y + V.p, X1 = x + U.q, Y1 = y + V.q;
                if (X0 < s_scx0) { s0 += ds * (s_scx0 - X0) >> 5; X0 = s_scx0; } if (Y0 < s_scy0) { T0 += dt * (s_scy0 - Y0) >> 5; Y0 = s_scy0; }
                if (X1 > s_scx1) X1 = s_scx1; if (Y1 > s_scy1) Y1 = s_scy1;
                W2(OP(C_TEXRECT) | (X1 << 14) | (Y1 << 2), (T_DRAW << 24) | (X0 << 14) | (Y0 << 2)); W2((s0 << 16) | (T0 & 0xFFFF), ((uint32_t)ds << 16) | (dt & 0xFFFF));
            }
        }
    }
}
/* janela de textura do PS1 (um pedaco da pagina que se repete): a propria repeticao do RDP. O pedaco carrega uma vez e serve para todas as faces */
static uint32_t s_jan; static int s_jw, s_jh, s_ju, s_jv;
static COLD void janela(uint32_t w) { w &= 0xFFFFF; if (w == s_jan) return; s_jan = w; int a = w & 31, b = w >> 5 & 31; s_jw = a ? __builtin_ctz(a) + 3 : 8; s_jh = b ? __builtin_ctz(b) + 3 : 8; s_ju = (w >> 10 & 31 & a) << 3; s_jv = (w >> 15 & 31 & b) << 3; }
static COLD void tri_janela(const TVtx *t, int n, int tp, int pal, int kind) {
    int depth = tp >> 7 & 3, W = 1 << s_jw, H = 1 << s_jh, cfg = 1 << 24 | s_jw << 20 | s_jh << 16 | pal; if (depth > 1) depth = 1; room();
    if (!(s_tm.fmt == cfg && s_tm.w == W && s_tm.h == H && s_tm.tp == (tp & 0x19F) && s_tm.u == s_ju && s_tm.v == s_jv)) {
        tex_bind(tp, s_ju, s_jv, W, H, pal); int line = tex_bytes(depth, W, 0) >> 3; W2(OP(C_SYNC_TILE), 0);
        W2(OP(C_SET_TILE) | (2 << 21) | (depth << 19) | (line << 9), (T_DRAW << 24) | (pal << 20) | (s_jh << 14) | (s_jw << 4)); s_tm.fmt = cfg;
    }
    emit_tri(&t[0], &t[1], &t[2], kind, 0, 0); if (n == 4) { room(); emit_tri(&t[1], &t[3], &t[2], kind, 0, 0); }
}
static QUENTE void tri_tex(const TVtx *t, int n, int tp, uint16_t clut, int semi, int raw, int luz, int r, int g, int b) {
    int pal;
    for (int k = 0;; k++) {
        room(); if (!passo(k, tp, clut, semi, raw, luz, r, g, b, &pal)) break;
        int kind = s_st_comb == K_TEXSHADE || s_st_comb == K_LUZ15 ? 3 : 1;
        if (s_jan && tex_fits(tp >> 7 & 3 ? 1 : 0, 1 << s_jw, 1 << s_jh, 0) && (tp >> 7 & 3) < 2) { tri_janela(t, n, tp, pal, kind); continue; }
        draw_tex_tri(&t[0], &t[1], &t[2], tp, pal, kind); if (n == 4) draw_tex_tri(&t[1], &t[3], &t[2], tp, pal, kind);
    }
}

/* ------------------------------------------------------------------ pacotes */
#define X(w) ((int16_t)((w) >> 16) + s_ofx)
#define Y(w) ((int16_t)(w) + s_ofy)
static void estado(uint32_t w) {
    switch (w >> 24) {
        case 0xE2: janela(w); return;
        case 0xE1: s_tpage = w & 0x9FF; return;
        case 0xE3: s_cx0 = w & 1023; s_cy0 = w >> 10 & 1023; return;
        case 0xE4: corte(s_cx0, s_cy0, (w & 1023) + 1, (w >> 10 & 1023) + 1); return;
        case 0xE5: s_orx = (int32_t)(w << 21) >> 21; s_ory = (int32_t)(w << 10) >> 21; s_ofx = s_orx - (s_alvo ? s_ax : s_bx); s_ofy = s_ory - (s_alvo ? 0 : s_by); return;
    }
}
static COLD void estados(const uint32_t *w, int len) {
    room();
    for (int i = 0; i < len; i++) {
        if (w[i] >> 24 == 2) {                                   /* limpa um retangulo da memoria de video */
            uint32_t c = w[i], p = w[i + 1], d = w[i + 2]; i += 2; if (s_fora) continue;
            int x = (int16_t)p - (s_alvo ? s_ax : s_bx), y = (int16_t)(p >> 16) - (s_alvo ? 0 : s_by);
            if (s_alvo && !(c & 0xF8F8F8)) {  /* preto fora da tela: no PS1 a cor 0 e' transparente; so o modo de preencher grava zero de verdade */
                int x1 = x + (int16_t)d, y1 = y + (int16_t)(d >> 16); if (x < s_scx0) x = s_scx0; if (y < s_scy0) y = s_scy0; if (x1 > s_scx1) x1 = s_scx1; if (y1 > s_scy1) y1 = s_scy1; if (x1 <= x || y1 <= y) continue;
                W2(OP(C_SYNC_PIPE), 0); W2(OP(C_OTHER) | (3 << 20), 0); W2(OP(0x37), 0); W2(OP(C_FILL) | ((x1 - 1) << 14) | ((y1 - 1) << 2), (x << 14) | (y << 2)); W2(OP(C_SYNC_PIPE), 0); s_st_mode = -1; continue;
            }
            set_blend(0, 0, 0); set_comb(K_FLAT); set_prim((c & 255) << 16 | (c & 0xFF00) | (c >> 16 & 255));
            emit_fill(x, y, x + (int16_t)d, y + (int16_t)(d >> 16));
        } else if (w[i] >> 24 == 0x80 && i + 3 < len) {          /* DR_MOVE */
            Ret r = { (int16_t)w[i + 1], w[i + 1] >> 16, (int16_t)w[i + 3], w[i + 3] >> 16 }; tela64_move(&r, (int16_t)w[i + 2], w[i + 2] >> 16); i += 3;
        } else if (w[i] >> 24 == 0xA0 && i + 2 < len) {          /* DR_LOAD */
            Ret r = { (int16_t)w[i + 1], w[i + 1] >> 16, (int16_t)w[i + 2], w[i + 2] >> 16 }; tela64_carrega(&r, &w[i + 3], TM_DISCO); return;
        } else if (w[i] >> 24 == 0xB0 && i + 2 < len) { nativo((void (*)(void *))w[i + 1], (void *)w[i + 2]); i += 2; room();      /* DR_NATIVO */
        } else estado(w[i]);
    }
}
static inline void vt(TVtx *t, uint32_t c, uint32_t xy, int tex) {      /* tex: a cor que vale 1,0 (128, ou mais se algum canto passa disso) */
    int r = c >> 24, g = c >> 16 & 255, b = c >> 8 & 255; if (tex) { r = r * 255 / tex; g = g * 255 / tex; b = b * 255 / tex; }
    t->x = X(xy); t->y = Y(xy); t->r = r; t->g = g; t->b = b; t->a = 255;
}

/* ------------------------------------------------------------------ poligonos pelo RSP (rsp_poli64.S) */
/* O poligono opaco com textura de 4 ou 8 bits (ate 64x64) ou sem textura vai como veio na lista: a CPU so confere textura e paleta. O resto (mistura,
 * luz acima de 128, janela de textura, desenho fora da tela) segue pelo caminho da CPU, na mesma ordem */
#ifndef TELA64_SEM_RSP
#ifdef TELA64_PALAVRAS
DEFINE_RSP_UCODE(rsp_pac64);              /* a memoria do jogo esta na ordem do PS1: o RSP busca os pacotes sozinho (rapido) */
#define rsp_poli64 rsp_pac64
#else
DEFINE_RSP_UCODE(rsp_poli64);
#endif
#endif
static uint32_t s_ovl; enum { P_DESL = 0, P_F4 = 3, P_RESYNC = 4, P_FIM = 6, P_FT4 = 7, P_PAC = 7, P_GT3 = 8, P_GT4 = 9, P_TEX8 = 10, P_G4 = 11 };
static struct { uint32_t tp; uint16_t *pal; int u0, v0, u1, v1; } s_t8;      /* textura de 8 bits presa no RSP */
static int s_rliso, s_rofx, s_rofy; static uint32_t s_rstamp;
static COLD void rsp_entra(void) {
    s_forte = false;
    list_submit(); s_inrsp = true;
    rdpq_set_scissor(s_scx0, s_scy0, s_scx1, s_scy1);                        /* a troca de modo do rdpq repoe a janela que ele conhece */
    rdpq_set_other_modes_raw(s_som[B_OPAQUE][1]); rdpq_set_combiner_raw(s_cc[K_TEXSHADE]);
    rdpq_set_tile(TILE6, FMT_RGBA16, 0, 32, NULL); rdpq_set_tile(TILE0, FMT_CI4, 0, 32, NULL); rdpq_set_tile_size(TILE0, 0, 0, 256, 256);
    rspq_write(s_ovl, P_RESYNC, 1, PhysicalAddr(s_palmem), PhysicalAddr(texmem), 0);
    s_rofx = 0x7FFF; s_t8.pal = NULL; s_rliso = 0; s_rstamp = s_texstamp;
}
static COLD void rsp_forte(bool f) {
    s_forte = f; s_fraco = 0; s_rliso = 0; rdpq_set_other_modes_raw(s_som[f ? B_DUPLO : B_OPAQUE][1]); rdpq_set_combiner_raw(s_cc[f ? K_LUZ15 : K_TEXSHADE]); if (f) rdpq_set_prim_color(RGBA32(0x80, 0x80, 0x80, 0x80));
}
static COLD void rsp_sai(void) {
    s_inrsp = false; rspq_write(s_ovl, P_FIM);
    list_reserve(512); rdp_state_begin(); for (int i = 0; i < 16; i++) s_tlut[i].mem = NULL; s_tlut256 = NULL;
}
static inline uint32_t dobra(uint32_t c) { c >>= 8; uint32_t t = c & 0x808080; return ((c & 0x7F7F7F) << 1) | (t - (t >> 7)) | t; }      /* 128 do PS1 = 1,0 */
static inline void rsp_pronto(void) {
    if (__builtin_expect(s_suja, 0)) { s_suja = false; data_cache_writeback_invalidate_all(); }
    if (!s_inrsp) rsp_entra();
    if (s_rofx != s_ofx || s_rofy != s_ofy) { s_rofx = s_ofx; s_rofy = s_ofy; rspq_write(s_ovl, P_DESL, 0, (uint32_t)s_ofx << 16 | (s_ofy & 0xFFFF)); }
}
/* w: pacote ja na ordem do kit. false = a CPU desenha */
/* textura e paleta ja conferidas neste quadro, em quadradinhos de 16x16: os poligonos vizinhos de um modelo usam as mesmas e pulam a conferencia.
 * O que um quadro usou (vel) e conferido de uma vez no primeiro poligono do quadro seguinte com a mesma pagina e paleta */
typedef struct { uint32_t k; uint16_t *p8; uint32_t key; bool stp, visto; uint16_t cel[16], vel[16]; } Ficha;
#define NFIC 32
static Ficha s_fic[NFIC]; static uint32_t s_ficv[4];
static COLD void ficha_limpa(void) {
    for (int i = 0; i < NFIC; i++) { Ficha *f = &s_fic[i]; if (!f->k) continue; for (int r = 0; r < 16; r++) f->vel[r] |= f->cel[r], f->cel[r] = 0; f->visto = false; }
    s_ficv[0] = s_texstamp; s_ficv[1] = s_frame; s_ficv[2] = s_arena_ep; s_ficv[3] = s_tom;
}
static COLD bool ficha_pal(Ficha *f, int d8, uint16_t clut) {
    if (d8) { f->p8 = pal256_get(clut, 0); f->key = 0; f->stp = s_p256k[s_p256u].stp; }
    else { if (s_palnext >= PAL_MEM - 1) return false; PalEnt *e = pal_get(clut, 0); f->p8 = NULL; f->stp = e->has_stp; f->key = (uint32_t)(e->mem - s_palmem[0]) / 16 + 1; }
    return true;
}
/* os quadradinhos do quadro passado continuam no formato certo? */
static COLD void ficha_volta(Ficha *f, int d8, int tp) {
    int want = d8 ? F_CI8 : F_CI4, larg = d8 ? 2 : 4, c0 = ((tp & 15) << 6) >> CB, b0 = (tp & 16) >> 1; f->visto = true;
    for (int b = 0; b < 8; b++) {
        uint32_t a = f->vel[b * 2], z = f->vel[b * 2 + 1]; if (!(a | z)) continue;
        for (int c = 0; c < 16 / larg; c++) {
            uint32_t q = ((1 << larg) - 1) << (c * larg), m = (a & q ? 0xFFFF0000u : 0) | (z & q ? 0xFFFFu : 0); if (!m) continue;
            if (c0 + c > CM || m & ~s_ready[want - 1][(b0 + b) & 15][c0 + c]) { a &= ~q; z &= ~q; } else mark_use(want, b0 + b, c0 + c, m);
        }
        f->cel[b * 2] = a; f->cel[b * 2 + 1] = z;
    }
    memset(f->vel, 0, sizeof f->vel);
}
static COLD Ficha *ficha_poe(Ficha *f, uint32_t k, int d8, int tp, int u0, int v0, int u1, int v1) {
    int hx = ((tp & 15) << 6) + (u0 >> (2 - d8)), nw = (u1 >> (2 - d8)) - (u0 >> (2 - d8)) + 1, y = ((tp & 16) << 4) + v0; if (hx + nw > 1024) return NULL;
    if (f->k != k) { f->k = k; memset(f->cel, 0, sizeof f->cel); memset(f->vel, 0, sizeof f->vel); f->visto = true; if (!ficha_pal(f, d8, k)) { f->k = 0; return NULL; } }
    else if (!f->visto) {
        if (!ficha_pal(f, d8, k)) { f->k = 0; return NULL; }
        ficha_volta(f, d8, tp); uint32_t cm = (2 << (u1 >> 4)) - (1 << (u0 >> 4)); for (int r = v0 >> 4; r <= v1 >> 4; r++) cm &= f->cel[r]; if (cm == (2u << (u1 >> 4)) - (1u << (u0 >> 4))) return f;
    }
    if (!tex_direct(d8 ? F_CI8 : F_CI4, hx, nw, y, v1 - v0 + 1)) return NULL;
    /* o que faltar dos quadradinhos em volta e convertido junto, se ninguem mais usa aquilo noutro formato */
    u0 &= ~15; v0 &= ~15; u1 |= 15; v1 |= 15; hx = ((tp & 15) << 6) + (u0 >> (2 - d8)); nw = (u1 - u0 + 1) >> (2 - d8); y = ((tp & 16) << 4) + v0;
    if (hx + nw <= 1024 && tex_direct(d8 ? F_CI8 : F_CI4, hx, nw, y, v1 - v0 + 1)) for (int r = v0 >> 4; r <= v1 >> 4; r++) f->cel[r] |= (2 << (u1 >> 4)) - (1 << (u0 >> 4));
    return f;
}
#ifdef TELA64_PALAVRAS
/* pacotes que o RSP ainda vai buscar na lista do jogo: ele so pode mexer nela depois de DrawSync, como no PS1 */
static rspq_syncpoint_t s_pac_sinc; static bool s_pac_voa, s_pac_novo; bool tela64_copia;
static COLD void pac_espera(void) { s_pac_voa = false; rspq_syncpoint_wait(s_pac_sinc); }
static COLD void tex8_prende(uint16_t *p8, int tp, int u0, int v0, int u1, int v1) {
    CT(1, 1); int vh = v1 - v0, a = u0 & ~1, l = (u1 - a + 8) >> 3, X8 = ((tp & 15) << 6) + (a >> 1), N = l * 4, y = ((tp & 16) << 4) + v0; if (X8 + N > 1024) N = 1024 - X8;
    s_t8.pal = p8; s_t8.tp = tp; s_t8.u0 = a; s_t8.v0 = v0; s_t8.u1 = u1; s_t8.v1 = v1;
    rspq_write(s_ovl, P_TEX8, 0, PhysicalAddr(p8), (uint32_t)a << 16 | v0, 0x35100000u | l << 9, 0x34000000u | X8 << 14 | y << 2, 0x06000000u | (X8 + N - 1) << 14 | (y + vh) << 2, 0x35480000u | l << 9);
}
static COLD const uint32_t *pac_copia(const uint32_t *s) { uint32_t *d = (uint32_t *)arena_alloc(52); memcpy(d, s, 52); return d; }
/* o caminho de quase todo poligono: confere luz, textura e paleta e manda quatro palavras. false = tem mistura, luz acima de 128, janela...: segue em poli() */
static QUENTE bool rapido(const uint32_t *s) {
    uint32_t w0 = s[0], c = w0 >> 24, g = c >> 4 & 1, q = c >> 3 & 1, tx = c >> 2 & 1, semi = c >> 1 & 1, raw = c & tx; const uint32_t *p = s + 1;      /* sem textura o bit "sem luz" nao quer dizer nada */
    if (__builtin_expect(!s_ovl || s_soma || s_alvo || s_jan, 0)) return false;
    uint32_t fl = q | g << 1 | tx << 2 | raw << 3, pk = 0, lim = 0;
    if (tx) {
        uint32_t st = 2 + g, t0 = p[1], t1 = p[1 + st], t2 = p[1 + 2 * st], t3 = q ? p[1 + 3 * st] : t2; int tp = t1 >> 16 & 0x9FF, d8 = tp >> 7 & 3; tp = s_tpage = (s_tpage & 0x600) | tp;
        if (d8 > 1 || (semi && (tp & 0x60))) return false;
        #define FORTE(v) (((v) & (((v) & 0x7F7F7F) + 0x7F7F7F)) & 0x808080)      /* algum canal acima de 128 */
        if (!raw) { uint32_t m = FORTE(w0); if (g) { uint32_t a = p[2], b = p[5]; m |= FORTE(a) | FORTE(b); if (q) { a = p[8]; m |= FORTE(a); } }
            if (__builtin_expect(m, 0)) {                                         /* ate 192 a conta de dois passos da; acima disso, poli() clareia a paleta */
                #define DEMAIS(v) (((v) & (((v) & 0x7F7F7F) + 0x3F3F3F)) & 0x808080)
                uint32_t d = DEMAIS(w0); if (g) { uint32_t a = p[2], b = p[5]; d |= DEMAIS(a) | DEMAIS(b); if (q) { a = p[8]; d |= DEMAIS(a); } } if (d) return false;
                fl |= 32;
            }
        }
        if (q && (!g || raw)) {                                                   /* retangulo deitado do tamanho da figura: sai mais barato como retangulo do RDP */
            uint32_t a = p[0], b = p[st], d = p[2 * st], e = p[3 * st];
            if (!((a ^ d) & 0xFFFF) && !((b ^ e) & 0xFFFF) && !((a ^ b) >> 16) && !((d ^ e) >> 16) && !((t0 ^ t2) & 255) && !((t1 ^ t3) & 255) && !((t0 ^ t1) & 0xFF00) && !((t2 ^ t3) & 0xFF00)) {
                int dx = (int16_t)b - (int16_t)a, dy = ((int32_t)d >> 16) - ((int32_t)a >> 16), du = (int)(t1 & 255) - (int)(t0 & 255), dv = (int)(t2 >> 8 & 255) - (int)(t0 >> 8 & 255);
                if (!dx || !dy || ((du == dx || du == -dx) && (dv == dy || dv == -dy))) return false;      /* esticado: as divisoes da peca custam mais que mandar ao RSP */
            }
        }
        int u0 = t0 & 255, u1 = u0, v0 = t0 >> 8 & 255, v1 = v0;
        #define MM2(t) { int a = (t) & 255, b = (t) >> 8 & 255; if (a < u0) u0 = a; if (a > u1) u1 = a; if (b < v0) v0 = b; if (b > v1) v1 = b; }
        MM2(t1) MM2(t2) if (q) MM2(t3)
        int uw = u1 - u0, vh = v1 - v0; if (uw > 63 || vh > 63 || (d8 && ((uw + 1 + (u0 & 1) + 7) & ~7) * (vh + 1) > 2048)) return false;
        if (__builtin_expect(((s_ficv[0] ^ s_texstamp) | (s_ficv[1] ^ s_frame) | (s_ficv[2] ^ s_arena_ep) | (s_ficv[3] ^ s_tom)) != 0, 0)) ficha_limpa();
        uint32_t fk = 1u << 31 | (tp & 0x19F) << 16 | t0 >> 16, cm = (2u << (u1 >> 4)) - (1u << (u0 >> 4)), tem = 0;
        Ficha *fi = &s_fic[(fk ^ fk >> 5 ^ fk >> 11 ^ fk >> 17) & (NFIC - 1)]; if (fi->k == fk) { tem = cm; for (int r = v0 >> 4; r <= v1 >> 4; r++) tem &= fi->cel[r]; }
        if (__builtin_expect(tem != cm, 0) && !(fi = ficha_poe(fi, fk, d8, tp, u0, v0, u1, v1))) return false;
        if (semi && fi->stp) return false;
        rsp_pronto();
        if (__builtin_expect(fl & 32, 0)) { if (!s_forte) rsp_forte(true); s_fraco = 0; } else if (__builtin_expect(s_forte, 0) && ++s_fraco > 48) rsp_forte(false);
        if (s_rliso) { rdpq_set_combiner_raw(s_cc[s_forte ? K_LUZ15 : K_TEXSHADE]); s_rliso = 0; }
        fl = (fl & 15) | s_forte << 4;
        if (__builtin_expect(s_rstamp != s_texstamp, 0)) { s_rstamp = s_texstamp; s_t8.pal = NULL; rspq_write(s_ovl, P_RESYNC, 0, PhysicalAddr(s_palmem), PhysicalAddr(texmem), 0); }
        pk = (tp & 0x19F) << 16 | fi->key; lim = (uint32_t)u0 << 24 | v0 << 16 | uw << 8 | vh;
        if (d8) { pk |= 0x80000000u; if (s_t8.pal != fi->p8 || s_t8.tp != (uint32_t)tp || u0 < s_t8.u0 || v0 < s_t8.v0 || u1 > s_t8.u1 || v1 > s_t8.v1) tex8_prende(fi->p8, tp, u0, v0, u1, v1); } else s_t8.pal = NULL;
    } else {
        if (semi) return false;
        if (q && !g) { uint32_t a = p[0], b = p[1], d = p[2], e = p[3]; if ((!((a ^ d) & 0xFFFF) && !((b ^ e) & 0xFFFF) && !((a ^ b) >> 16) && !((d ^ e) >> 16)) || (!((a ^ b) & 0xFFFF) && !((d ^ e) & 0xFFFF) && !((a ^ d) >> 16) && !((b ^ e) >> 16))) return false; }      /* retangulo: o RDP pinta mais rapido no modo dele */
        rsp_pronto(); if (!s_rliso) { rdpq_set_combiner_raw(s_cc[K_SHADE]); s_rliso = 1; }
    }
    uint32_t a = (uint32_t)s & ~15u, z = (uint32_t)s + 52; do __asm__ volatile("cache 0x19, 0(%0)" :: "r"(a)); while ((a += 16) < z);       /* o que o jogo acabou de escrever pode estar so no cache */
    rspq_write(s_ovl, P_PAC, fl, PhysicalAddr(s), pk, lim); s_pac_novo = true; CT(3, 1); return true;
}
#define rsp_poli(w, g, q, semi, raw) false
#define rsp_liso(w, g, q) false
#else
static QUENTE bool rsp_poli(const uint32_t *w, int g, int q, int semi, int raw) {
    int n = 3 + q, st = 2 + g, tp = s_tpage, d8 = tp >> 7 & 3; const uint32_t *p = w + 1;
    if (d8 > 1) return false;
    if (!raw) { uint32_t m = 0; for (int k = 0; k < (g ? n : 1); k++) { uint32_t v = w[k * st] >> 8; m |= v & ((v & 0x7F7F7F) + 0x7F7F7F) & 0x808080; } if (m) return false; }      /* algum canto acima de 128 */
    uint32_t t0 = p[1], t1 = p[1 + st], t2 = p[1 + 2 * st], t3 = q ? p[1 + 3 * st] : t2; int u0 = t0 >> 24, u1 = u0, v0 = t0 >> 16 & 255, v1 = v0;
    #define MM(t) { int a = (t) >> 24, b = (t) >> 16 & 255; if (a < u0) u0 = a; if (a > u1) u1 = a; if (b < v0) v0 = b; if (b > v1) v1 = b; }
    MM(t1) MM(t2) MM(t3)
    int uw = u1 - u0, vh = v1 - v0; if (uw > 63 || vh > 63) return false;
    uint16_t *p8 = NULL; uint32_t key = 0, pg = tp & 0x19F, mn = (uint32_t)u0 << 8 | v0, sz = (uint32_t)(uw ? uw : 1) << 8 | (vh ? vh : 1), fk = 1u << 31 | pg << 16 | (t0 & 0xFFFF);
    if (d8 && ((uw + 1 + (u0 & 1) + 7) & ~7) * (vh + 1) > 2048) return false;
    if (__builtin_expect(((s_ficv[0] ^ s_texstamp) | (s_ficv[1] ^ s_frame) | (s_ficv[2] ^ s_arena_ep) | (s_ficv[3] ^ s_tom)) != 0, 0)) ficha_limpa();
    Ficha *fi = &s_fic[(fk ^ fk >> 5 ^ fk >> 11 ^ fk >> 17) & (NFIC - 1)]; uint32_t cm = (2u << (u1 >> 4)) - (1u << (u0 >> 4)), tem = 0; if (fi->k == fk) { tem = cm; for (int r = v0 >> 4; r <= v1 >> 4; r++) tem &= fi->cel[r]; }
    if (__builtin_expect(tem != cm, 0) && !(fi = ficha_poe(fi, fk, d8, tp, u0, v0, u1, v1))) return false;
    if (semi && fi->stp) return false;
    p8 = fi->p8; key = fi->key;
    rsp_pronto();
    if (s_rliso) { rdpq_set_combiner_raw(s_cc[K_TEXSHADE]); s_rliso = 0; }
    if (__builtin_expect(s_rstamp != s_texstamp, 0)) { s_rstamp = s_texstamp; s_t8.pal = NULL; rspq_write(s_ovl, P_RESYNC, 0, PhysicalAddr(s_palmem), PhysicalAddr(texmem), 0); }      /* a textura mudou: o que esta na TMEM nao vale */
    if (d8) {
        pg |= 0x8000;
        if (s_t8.pal != p8 || s_t8.tp != (uint32_t)tp || u0 < s_t8.u0 || v0 < s_t8.v0 || u1 > s_t8.u1 || v1 > s_t8.v1) {
            CT(1, 1); int a = u0 & ~1, l = (u1 - a + 8) >> 3, X8 = ((tp & 15) << 6) + (a >> 1), N = l * 4, y = ((tp & 16) << 4) + v0; if (X8 + N > 1024) N = 1024 - X8;
            s_t8.pal = p8; s_t8.tp = tp; s_t8.u0 = a; s_t8.v0 = v0; s_t8.u1 = u1; s_t8.v1 = v1;
            rspq_write(s_ovl, P_TEX8, 0, PhysicalAddr(p8), (uint32_t)a << 16 | v0, 0x35100000u | l << 9, 0x34000000u | X8 << 14 | y << 2, 0x06000000u | (X8 + N - 1) << 14 | (y + vh) << 2, 0x35480000u | l << 9);
        }
    } else s_t8.pal = NULL;
    #define UV(t, k) (((t) & 0xFFFF0000u) | (k))
    uint32_t c0 = raw ? 0xFFFFFF : dobra(w[0]);
    if (!g) {
        if (q) rspq_write(s_ovl, P_FT4, c0, p[0], UV(t0, key), p[2], UV(t1, pg), p[4], UV(t2, mn), p[6], UV(t3, sz));
        else rspq_write(s_ovl, P_GT3, c0, p[0], UV(t0, key), (sz >> 8) << 24 | c0, p[2], UV(t1, pg), sz << 24 | c0, p[4], UV(t2, mn));
    } else {
        uint32_t c1 = raw ? c0 : dobra(w[3]), c2 = raw ? c0 : dobra(w[6]);
        if (q) rspq_write(s_ovl, P_GT4, c0, p[0], UV(t0, key), c1, p[3], UV(t1, pg), c2, p[6], UV(t2, mn), raw ? c0 : dobra(w[9]), p[9], UV(t3, sz));
        else rspq_write(s_ovl, P_GT3, c0, p[0], UV(t0, key), (sz >> 8) << 24 | c1, p[3], UV(t1, pg), sz << 24 | c2, p[6], UV(t2, mn));
    }
    CT(3, 1); return true;
}
static QUENTE bool rsp_liso(const uint32_t *w, int g, int q) {
    rsp_pronto(); if (!s_rliso) { rdpq_set_combiner_raw(s_cc[K_SHADE]); s_rliso = 1; }
    int st = 1 + g; const uint32_t *p = w + 1; uint32_t e = p[(2 + q) * st];
    if (!g) rspq_write(s_ovl, P_F4, w[0] >> 8, p[0], p[1], p[2], e);
    else rspq_write(s_ovl, P_G4, w[0] >> 8, p[0], w[2] >> 8, p[2], w[4] >> 8, p[4], w[(2 + q) * 2] >> 8, e);
    CT(3, 1); return true;
}
#endif
typedef void (*Desenha)(const uint32_t *w, int c);
static bool soma_exata(Desenha f, const uint32_t *w, int c, int x0, int y0, int x1, int y1, int tx, int cor);
static QUENTE void poli(const uint32_t *w, int c) {
    int g = c >> 4 & 1, q = c >> 3 & 1, tx = c >> 2 & 1, semi = c >> 1 & 1, raw = c & 1, n = 3 + q, st = 1 + tx + g;
    const uint32_t *p = w + 1; int mnx = 9999, mxx = -9999, mny = 9999, mxy = -9999; bool igual = true;
    for (int k = 0; k < n; k++) { int x = X(p[k * st]), y = Y(p[k * st]); if (x < mnx) mnx = x; if (x > mxx) mxx = x; if (y < mny) mny = y; if (y > mxy) mxy = y; if (g && k && ((p[k * st - 1] ^ w[0]) >> 8)) igual = false; }
    if (tx) s_tpage = (s_tpage & 0x600) | (p[st + 1] & 0x9FF);
    if (mxx <= s_scx0 || mnx >= s_scx1 || mxy <= s_scy0 || mny >= s_scy1) return;
    int R = w[0] >> 24, G = w[0] >> 16 & 255, B = w[0] >> 8 & 255;
    if (semi && (s_tpage & 0x60) && !s_soma) {
        int m = 0; for (int k = 0; k < (g ? n : 1); k++) { uint32_t v = w[k * st]; int a = v >> 24; if ((v >> 16 & 255) > a) a = v >> 16 & 255; if ((v >> 8 & 255) > a) a = v >> 8 & 255; if (a > m) m = a; } if (tx) m = m2(m);
        if ((tx || !igual) && soma_exata(poli, w, c, mnx, mny, mxx, mxy, tx, m)) return;
    }
    if (tx) {
        uint32_t t0 = p[1], t1 = p[1 + st], t2 = p[1 + 2 * st], t3 = q ? p[1 + 3 * st] : 0; uint16_t clut = t0; int tp = s_tpage;
        if (raw) igual = true;
        if (q && igual && !s_jan) {                                        /* retangulo deitado: o caso dos personagens e do cenario */
            uint32_t a = p[0], b = p[st], d = p[2 * st], e = p[3 * st];
            if (!((a ^ d) >> 16) && !((b ^ e) >> 16) && !((a ^ b) & 0xFFFF) && !((d ^ e) & 0xFFFF) && !((t0 ^ t2) >> 24) && !((t1 ^ t3) >> 24) && !((t0 ^ t1) >> 16 & 255) && !((t2 ^ t3) >> 16 & 255)) {
                int x0 = X(a), x1 = X(b), y0 = Y(a), y1 = Y(d), u0 = t0 >> 24, u1 = t1 >> 24, v0 = t0 >> 16 & 255, v1 = t2 >> 16 & 255, dx = x1 - x0, dy = y1 - y0, du = u1 - u0, dv = v1 - v0;
                if (dx && dy && (du == dx || du == -dx) && (dv == dy || dv == -dy)) {
                    int su = du == dx ? 1 : -1, sv = dv == dy ? 1 : -1, l = dx > 0 ? x0 : x1, t = dy > 0 ? y0 : y1;
                    ret_tex(l, t, dx > 0 ? dx : -dx, dy > 0 ? dy : -dy, u0 + (l - x0) * su, v0 + (t - y0) * sv, su, sv, tp, clut, semi, raw, R, G, B); return;
                }
                if (dx > 0 && dy > 0 && du && dv && (du < 0 ? -du : du) < dx * 31 && (dv < 0 ? -dv : dv) < dy * 31) { ret_esc(x0, y0, dx, dy, u0, v0, du, dv, tp, clut, semi, raw, R, G, B); return; }
            }
        }
        if (s_ovl && !s_soma && !s_alvo && !s_jan && rsp_poli(w, g, q, semi, raw)) return;
        SOLTO TVtx t[4]; int m = 128; if (!igual) { for (int k = 0; k < n; k++) { uint32_t v = w[k * st]; int a = v >> 24; if ((v >> 16 & 255) > a) a = v >> 16 & 255; if ((v >> 8 & 255) > a) a = v >> 8 & 255; if (a > m) m = a; } R = G = B = m > 128 ? 128 : m; if ((tp >> 7 & 3) > 1 || ((tp >> 7 & 3) == 1 && semi && !s_soma)) m = 128; }
        s_tomluz = m > 128 ? ((semi && !s_soma && (tp & 0x60) == 0 ? m : (m * 2 + 2) / 3)) * 0x10101u : 0;
        for (int k = 0; k < n; k++) { uint32_t u = p[k * st + 1]; vt(&t[k], g ? w[k * st] : w[0], p[k * st], m); t[k].u = (u >> 24) + 0.5f; t[k].v = (u >> 16 & 255) + 0.5f; }
        tri_tex(t, n, tp, clut, semi, raw, !igual, R, G, B); return;
    }
    if (s_ovl && !semi && !s_soma && !s_alvo && !(igual && q) && rsp_liso(w, g, q)) return;
    room();
    if (igual && q) {
        uint32_t a = p[0], b = p[st], d = p[2 * st], e = p[3 * st];
        if (!((a ^ d) >> 16) && !((b ^ e) >> 16) && !((a ^ b) & 0xFFFF) && !((d ^ e) & 0xFFFF)) { if (!clarao(semi, R, G, B, mnx, mny, mxx, mxy)) { lisa(semi, R, G, B); emit_fill(mnx, mny, mxx, mxy); } return; }
    }
    SOLTO TVtx t[4]; for (int k = 0; k < n; k++) vt(&t[k], g ? w[k * st] : w[0], p[k * st], 0);
    int abr = s_tpage >> 5 & 3;
    if (s_soma) set_mode(B_OPAQUE, 0); else if (semi && abr) { luz_alfa(t, n, abr); set_mode(B_SHADE, 0); } else set_blend(semi, abr, 0);
    set_comb(K_SHADE); emit_tri(&t[0], &t[1], &t[2], 2, 0, 0); if (q) { room(); emit_tri(&t[1], &t[3], &t[2], 2, 0, 0); }
}
/* linha em pe que soma luz (colunas de luz): o fundo entra como textura e a conta da cor para no branco, como no PS1 */
static COLD void linha_luz(const TVtx *a, const TVtx *b) {
    if (a->y > b->y) { const TVtx *t = a; a = b; b = t; }
    int x = a->x, y0 = a->y, y1 = b->y + 1, c0 = y0 < s_scy0 ? s_scy0 : y0, c1 = y1 > s_scy1 ? s_scy1 : y1, e = x & ~3; if (x < s_scx0 || x >= s_scx1 || c1 <= c0) return;
    if (a->r > 128 || a->g > 128 || a->b > 128 || b->r > 128 || b->g > 128 || b->b > 128) {      /* a conta segura ate 383: em duas metades */
        TVtx p = *a, q = *b; p.r *= .5f; p.g *= .5f; p.b *= .5f; q.r *= .5f; q.g *= .5f; q.b *= .5f; linha_luz(&p, &q); linha_luz(&p, &q); return;
    }
    TVtx t[4] = { *a, *a, *b, *b }; t[1].x = t[3].x = x + 1; t[2].y = t[3].y = y1; for (int i = 0; i < 4; i++) { t[i].u = t[i].x - e; t[i].v = t[i].y; }
    room(); set_mode(B_OPAQUE, 0); set_comb(K_LUZ);
    W2(OP(C_SYNC_PIPE), 0); W2(OP(C_SYNC_TILE), 0); W2(OP(C_SYNC_LOAD), 0);
    W2(OP(C_TEXIMG) | (2 << 19) | (s_wt - 1), PhysicalAddr(s_fb->buffer)); W2(OP(C_SET_TILE) | (2 << 19) | (1 << 9), T_LOAD << 24); W2(OP(C_SET_TILE) | (2 << 19) | (1 << 9), T_DRAW << 24);
    W2(OP(C_LOAD_TILE) | (e << 14) | (c0 << 2), (T_LOAD << 24) | ((e + 3) << 14) | ((c1 - 1) << 2));
    emit_tri(&t[0], &t[1], &t[2], 3, 0, c0); room(); emit_tri(&t[1], &t[3], &t[2], 3, 0, c0);
    s_img = -1; s_ln = -1; s_tm.w = 0; s_tm.fmt = -1;
}
/* ---- soma exata: no PS1 a luz soma ate' virar branco. O brilho e' desenhado num rascunho preto e somado na tela pela conta da cor */
static uint16_t *s_rasc; static int s_soma_px, s_sc4[4];
#define SOMA_MAX 90000                /* pontos por quadro; depois disso volta a mistura aproximada, mais leve */
static COLD void soma_abre(const int *b) {
    s_sc4[0] = s_scx0; s_sc4[1] = s_scy0; s_sc4[2] = s_scx1; s_sc4[3] = s_scy1; s_scx0 = b[0]; s_scy0 = b[1]; s_scx1 = b[2]; s_scy1 = b[3]; room();
    W2(OP(C_SYNC_PIPE), 0); W2(OP(C_SYNC_LOAD), 0); W2(OP(0x3F) | (2 << 19) | (s_wt - 1), PhysicalAddr(s_rasc)); W2(OP(C_SCISSOR) | (b[0] << 14) | (b[1] << 2), (b[2] << 14) | (b[3] << 2));
    W2(OP(C_OTHER) | (3 << 20), 0); W2(OP(0x37), 0); W2(OP(C_FILL) | ((b[2] - 1) << 14) | ((b[3] - 1) << 2), (b[0] << 14) | (b[1] << 2)); W2(OP(C_SYNC_PIPE), 0); s_st_mode = -1;
}
static COLD void soma_fecha(const int *b, int abr, bool forte) {
    room(); W2(OP(C_SYNC_PIPE), 0); W2(OP(0x3F) | (2 << 19) | (s_wt - 1), PhysicalAddr(s_fb->buffer)); s_scx0 = s_sc4[0]; s_scy0 = s_sc4[1]; s_scx1 = s_sc4[2]; s_scy1 = s_sc4[3];
    W2(OP(C_SCISSOR) | (s_scx0 << 14) | (s_scy0 << 2), (s_scx1 << 14) | (s_scy1 << 2));
    if (abr == 3) forte = false; set_mode(B_DUPLO, 0); set_comb(abr == 2 ? K_MENOS2 : K_SOMA2); set_prim(abr == 3 ? 0x404040 : forte ? 0x808080 : 0xFFFFFF);
    W2(OP(C_SYNC_TILE), 0); W2(OP(C_SET_TILE) | (2 << 19) | (16 << 9), T_DRAW << 24); W2(OP(C_SET_TILE) | (2 << 19) | (16 << 9) | 128, 1 << 24); W2(OP(C_TILE_SIZE), (1 << 24) | (1023 << 14) | (1023 << 2));
    for (int y = b[1]; y < b[3]; y += 8) for (int x = b[0]; x < b[2]; x += 60) {
        int W = b[2] - x < 60 ? b[2] - x : 60, H = b[3] - y < 8 ? b[3] - y : 8; uint32_t p = (x << 14) | (y << 2), q = ((x + W - 1) << 14) | ((y + H - 1) << 2); room();
        W2(OP(C_SYNC_PIPE), 0); W2(OP(C_SYNC_LOAD), 0); W2(OP(C_SYNC_TILE), 0);
        W2(OP(C_TEXIMG) | (2 << 19) | (s_wt - 1), PhysicalAddr(s_rasc)); W2(OP(C_SET_TILE) | (2 << 19) | (16 << 9), T_LOAD << 24); W2(OP(C_LOAD_TILE) | p, (T_LOAD << 24) | q);
        W2(OP(C_SYNC_TILE), 0); W2(OP(C_TEXIMG) | (2 << 19) | (s_wt - 1), PhysicalAddr(s_fb->buffer)); W2(OP(C_SET_TILE) | (2 << 19) | (16 << 9) | 128, T_LOAD << 24);
        for (int n = 0; n <= forte; n++) { if (n) { W2(OP(C_SYNC_PIPE), 0); W2(OP(C_SYNC_LOAD), 0); } W2(OP(C_LOAD_TILE) | p, (T_LOAD << 24) | q); emit_rect(x, y, x + W, y + H, 0, 0, 1, 1); }
    }
    s_img = -1; s_ln = -1; s_tm.w = 0; s_tm.fmt = -1;
}
/* devolve true se desenhou. b = area na tela; forte = alguma cor passa da metade */
static COLD bool soma_exata(Desenha f, const uint32_t *w, int c, int x0, int y0, int x1, int y1, int tx, int cor) {
    int abr = s_tpage >> 5 & 3; if (!abr || s_soma || s_alvo || !s_rasc || s_jan) return false;
    int b[4] = { x0 < s_scx0 ? s_scx0 : x0, y0 < s_scy0 ? s_scy0 : y0, x1 > s_scx1 ? s_scx1 : x1, y1 > s_scy1 ? s_scy1 : y1 }, px = (b[2] - b[0]) * (b[3] - b[1]); if (px <= 0) return true;
    bool forte = cor > 128, opq = false; int d = s_tpage >> 7 & 3;
    if (tx) {
        uint16_t clut = w[2];
        if (d == 0) { PalEnt *e = pal_get(clut, 0); if (!e->has_stp) return false; opq = e->has_opq; int m = 0; uint16_t *t = pal_get(clut, opq ? 2 : 0)->mem; for (int i = 0; i < 16; i++) { int v = t[i], k = v >> 11; if ((v >> 6 & 31) > k) k = v >> 6 & 31; if ((v >> 1 & 31) > k) k = v >> 1 & 31; if (k > m) m = k; } forte = ((c & 1) ? 255 : cor) * m > 31 * 128; }
        else if (d == 1) { pal256_get(clut, 0); if (!s_p256k[s_p256u].stp) return false; opq = s_p256k[s_p256u].opq; forte = true; } else forte = true;
    }
    if (forte && abr != 3) px += px / 2; if (s_soma_px + px > SOMA_MAX) return false; s_soma_px += px;
    int tp = s_tpage; if (opq) { s_soma = 1; f(w, c); s_tpage = tp; }
    soma_abre(b); s_soma = 2; f(w, c); s_soma = 0; s_tpage = tp; soma_fecha(b, abr, forte); return true;
}
static COLD void linha2(uint32_t c0, uint32_t p0, uint32_t c1, uint32_t p1, int c) {
    TVtx a, b; vt(&a, c0, p0, 0); vt(&b, c1, p1, 0); room();
    if ((c & 2) && (s_tpage >> 5 & 3) == 1 && a.x == b.x && !s_alvo && fabsf(a.y - b.y) > 8) { linha_luz(&a, &b); return; }
    /* ponto a ponto como no PS1: do extremo da esquerda, um passo por ponto na direcao maior. Pontos seguidos na mesma fileira saem num retangulo so */
    int x0 = a.x, y0 = a.y, x1 = b.x, y1 = b.y; if (x0 >= x1) { TVtx t = a; a = b; b = t; x0 = a.x; y0 = a.y; x1 = b.x; y1 = b.y; }
    int dx = x1 - x0, dy = y1 - y0, ady = dy < 0 ? -dy : dy, n = dx > ady ? dx : ady, deitada = dx >= ady, lisa_ = c0 >> 8 == c1 >> 8; if (dx > 1023 || ady > 511) return;
    int64_t fx = ((int64_t)x0 << 32 | 1u << 31) - 1024, fy = ((int64_t)y0 << 32 | 1u << 31) - (dy < 0 ? 1024 : 0), px = n ? ((int64_t)dx << 32) / n : 0, py = n ? ((int64_t)dy << 32) / n : 0;
    for (int i = 0; i <= n;) {
        int X0 = fx >> 32, Y0 = fy >> 32, k = i, X1 = X0, Y1 = Y0;
        while (i <= n && (deitada ? (int)(fy >> 32) == Y0 : (int)(fx >> 32) == X0) && (lisa_ || i - k < 4)) { X1 = fx >> 32; Y1 = fy >> 32; fx += px; fy += py; i++; }
        if (k == 0 || !lisa_) { float t = n ? (k + i - 1) * 0.5f / n : 0; room(); lisa(c >> 1 & 1, a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t); } else room();
        if (Y1 < Y0) { int t = Y0; Y0 = Y1; Y1 = t; } emit_fill(X0, Y0, X1 + 1, Y1 + 1);
    }
}
static FIGURA void figura(const uint32_t *w, int c) {
    int x = X(w[1]), y = Y(w[1]), k = c >> 3 & 3, tx = c >> 2 & 1, semi = c >> 1 & 1, ww = k == 1 ? 1 : k == 2 ? 8 : 16, hh = ww, R = w[0] >> 24, G = w[0] >> 16 & 255, B = w[0] >> 8 & 255;
    if (k == 0) ww = w[2 + tx] >> 16, hh = w[2 + tx] & 0xFFFF;
    if (!ww || !hh) return;
    if (tx && semi && (s_tpage & 0x60) && !s_soma) { int m = R > G ? R : G; if (B > m) m = B; if (soma_exata(figura, w, c, x, y, x + ww, y + hh, 1, m2(m))) return; }
    if (tx) ret_tex(x, y, ww, hh, w[2] >> 24, w[2] >> 16 & 255, 1, 1, s_tpage, w[2], semi, c & 1, R, G, B);
    else { room(); if (!clarao(semi, R, G, B, x, y, x + ww, y + hh)) { lisa(semi, R, G, B); emit_fill(x, y, x + ww, y + hh); } }
}
/* desenha uma primitiva e devolve quantas palavras ela ocupa (um pacote pode ter varias emendadas) */
static QUENTE int pacote(const uint32_t *w, int len) {
    int c = w[0] & 255;
    switch (c >> 5) {
        case 1: if (!s_fora) poli(w, c); return 1 + (3 + (c >> 3 & 1)) * (1 + (c >> 2 & 1) + (c >> 4 & 1)) - (c >> 4 & 1);
        case 2: {
            int g = c >> 4 & 1, i = 2; uint32_t cor = w[0], p = w[1];
            for (;;) { if (i >= len || ((c & 8) && (w[i] & 0xF000F000) == 0x50005000)) return i + (i < len); uint32_t k = g ? w[i++] : cor, q = w[i++]; if (!s_fora) linha2(cor, p, k, q, c); cor = k; p = q; if (!(c & 8)) return i; }
        }
        case 3: if (!s_fora) figura(w, c); return 2 + (c >> 2 & 1) + !(c >> 3 & 3);
    }
    return len;
}
/* ------------------------------------------------------------------ quadro */
struct Tela64Info tela64_info; void (*tela64_ocioso)(void);
static Ambiente s_amb; static bool s_ambnovo, s_conserva = true, s_apaga; static int s_wa, s_ha; static uint32_t s_us;
static void ocioso(void) { if (tela64_ocioso) tela64_ocioso(); }
/* as imagens ficam reservadas no maior tamanho ja pedido: trocar de largura no meio do jogo nao mexe na memoria */
static COLD void abre_tela(int w, int h) {
    rspq_wait(); int a = w > s_wa ? w : s_wa, b = h > s_ha ? h : s_ha; if (a <= 384 && s_wa <= 384) a = 384; resolution_t r = { .width = a, .height = b, .interlaced = b > 288 ? INTERLACE_HALF : INTERLACE_OFF };
    if (a != s_wa || b != s_ha) { if (s_wa) display_close(); s_wa = a; s_ha = b; display_init(r, DEPTH_16_BPP, 3, GAMMA_NONE, FILTERS_RESAMPLE); for (int i = 0; i < 2; i++) s_area[i].fb = NULL; }
    r.width = w; r.height = h; if (display_get_width() != w || display_get_height() != h) { display_change(r, DEPTH_16_BPP, 3, GAMMA_NONE, FILTERS_RESAMPLE); for (int i = 0; i < 2; i++) s_area[i].fb = NULL; }
    s_wt = w; s_ht = h; free(s_rasc); s_rasc = memalign(64, w * h * 2); if (s_rasc) data_cache_hit_writeback_invalidate(s_rasc, w * h * 2);
}
static int area_nova(const Ret *r) {                                             /* guarda as duas areas mais recentes */
    for (int i = 0; i < s_na; i++) if (s_area[i].x == r->x && s_area[i].y == r->y) { s_area[i].w = r->w; s_area[i].h = r->h; return i; }
    int i = s_na < 2 ? s_na++ : s_dn == 0; s_area[i] = (Area){ r->x, r->y, r->w, r->h, NULL }; return i;
}
#if defined(TELA64_PALAVRAS) && !defined(TELA64_SEM_RSP)
static bool s_pac_voa; static void pac_espera(void);
#endif
/* no modo de 368 pontos os jogos pedem 384 de largura, mas a TV do PS1 so mostra 366 deles: o resto guarda sobra. A saida de video le a largura daqui */
static int visivel(int w) { return w > 366 && w <= 400 ? 366 : w; }
static COLD void quadro_abre(int ar) {
    if (s_aberto) return;
#if defined(TELA64_PALAVRAS) && !defined(TELA64_SEM_RSP)
    if (s_pac_voa) pac_espera();                                                /* dai em diante o jogo remonta a lista do quadro passado */
#endif
    Area *q = &s_area[ar]; if (q->w != s_wt || q->h != s_ht || !s_wa) abre_tela(q->w, q->h);
    listas_pega();
    while (!(s_fb = display_try_get())) ocioso();
    s_fb->width = s_wt;
    if (s_sync[s_fi]) while (!rspq_syncpoint_check(s_sync[s_fi])) ocioso();
    s_us = 0; s_aberto = true; s_da = ar; for (int i = 0; i < 2; i++) if (s_area[i].fb == s_fb) s_area[i].fb = NULL;
    s_arena_pos = 0; s_frame++; tela64_info.pacotes = 0; s_w = s_wstart = (uint32_t *)s_list[s_fi]; s_wend = (uint32_t *)(s_list[s_fi] + LIST_SIZE - 1024); s_wready = (uint8_t *)s_w; list_reserve(512);
    rdpq_attach(s_fb, s_z ? s_z() : NULL);
    const Ret *c = &s_amb.clip; bool cobre = s_ambnovo && s_amb.limpa && c->x <= q->x && c->y <= q->y && c->x + c->w >= q->x + q->w && c->y + c->h >= q->y + q->h;
    bool guarda = s_conserva && !cobre && q->fb; if (guarda) { rdpq_set_mode_copy(false); rdpq_tex_blit(q->fb, 0, 0, NULL); }
    s_alvo = false; s_bx = q->x; s_by = q->y; s_orx = q->x; s_ory = q->y; s_ofx = s_ofy = 0; s_tpage = 0; s_fora = false; s_jan = 0; s_jw = s_jh = 8; s_ju = s_jv = 0; s_soma = 0; s_soma_px = 0; s_cx0 = q->x; s_cy0 = q->y;
    s_scx0 = 0; s_scy0 = 0; s_scx1 = s_wt; s_scy1 = s_ht; rdp_state_begin(); for (int i = 0; i < 16; i++) s_tlut[i].mem = NULL; s_tlut256 = NULL;
    set_blend(0, 0, 0); set_comb(K_FLAT); s_st_prim = 1; set_prim(0); if (!guarda) emit_fill(0, 0, s_wt, s_ht);
}
static COLD void quadro_fecha(void) {
    if (!s_aberto) return;
    room(); alvo(false); if (s_apaga) { s_scx0 = s_scy0 = 0; s_scx1 = s_wt; s_scy1 = s_ht; W2(OP(C_SCISSOR), (s_wt << 14) | (s_ht << 2)); set_blend(0, 0, 0); set_comb(K_FLAT); set_prim(0); emit_fill(0, 0, s_wt, s_ht); }
    W2(OP(C_SYNC_PIPE), 0); list_submit(); s_area[s_da].fb = s_fb; tela64_info.us = TICKS_TO_US(s_us);
    s_fb->width = visivel(s_wt); rdpq_detach_show(); s_sync[s_fi] = rspq_syncpoint_new(); s_fi = (s_fi + 1) % NFRAMES; s_w = NULL; s_aberto = false;
}
static uint32_t janela_cod(const Ret *t) { return t->w && t->h ? (~(t->w - 1) & 255) >> 3 | ((~(t->h - 1) & 255) >> 3) << 5 | (t->x & 255) >> 3 << 10 | (t->y & 255) >> 3 << 15 : 0; }
static COLD void ambiente_aplica(void) {
    if (!s_ambnovo) return;
    const Ambiente *a = &s_amb; int ar = area_de(a->clip.x, a->clip.y, a->clip.w, 1);
    if (ar < 0 && s_na < 2 && a->clip.w >= 200 && a->clip.h >= 200) ar = area_nova(&a->clip);      /* desenhou antes de dizer qual e a tela */
    if (ar < 0) ar = s_na > 1 ? !s_dn : 0;                                     /* desenho fora da tela: a tela do quadro e a que nao esta no ar */
    if (!s_na) area_nova(&(Ret){ 0, 0, 320, 240 });
    if (s_aberto && ar != s_da && area_de(a->clip.x, a->clip.y, a->clip.w, 1) >= 0) quadro_fecha();
    quadro_abre(ar); s_ambnovo = false; room();
    s_orx = a->ox; s_ory = a->oy; s_ofx = s_orx - (s_alvo ? s_ax : s_bx); s_ofy = s_ory - (s_alvo ? 0 : s_by); s_tpage = a->pagina & 0x9FF; janela(janela_cod(&a->janela)); corte(a->clip.x, a->clip.y, a->clip.x + a->clip.w, a->clip.y + a->clip.h);
    if (a->limpa) { uint32_t w[3] = { 2 << 24 | a->b << 16 | a->g << 8 | a->r, (uint32_t)a->clip.y << 16 | (a->clip.x & 0xFFFF), (uint32_t)a->clip.h << 16 | (a->clip.w & 0xFFFF) }; estados(w, 3); }
}
void tela64_ambiente(const Ambiente *a) { if (s_ambnovo && s_amb.limpa) ambiente_aplica(); s_amb = *a; s_ambnovo = true; }
#ifdef TELA64_PALAVRAS
/* lista montada por codigo traduzido (translate.py): as palavras tem o valor que tinham no PS1, e nao a ordem de campos do C do N64. Uma primitiva por vez e acertada numa area curta */
static inline uint32_t p_cor(uint32_t v) { v = (v & 0x00FF00FF) << 8 | (v >> 8 & 0x00FF00FF); return v << 16 | v >> 16; }      /* __builtin_bswap32 vira uma chamada no VR4300 */
#define P_COR(v) p_cor(v)
#define P_XY(v) ((v) << 16 | (v) >> 16)
#define P_UV(v) ((uint32_t)__builtin_bswap16(v) << 16 | (v) >> 16)
static QUENTE int palavras(const uint32_t *s, int len) {
    int c = s[0] >> 24, k = c >> 5;
    if (k == 7) { int n = 1; while (n < len && s[n] >> 29 == 7) n++; estados(s, n); return n; }      /* SetDrawEnv poe os estados e o retangulo que limpa a tela no mesmo pacote */
    if (c == 2 && len > 3) { estados(s, 3); return 3; }
    if (!c) return 1;
    if (k < 1 || k > 3) { estados(s, len); return len; }
#ifndef TELA64_SEM_RSP
    if (k == 1 && !s_fora && tela64_copia && rapido(pac_copia(s))) return 1 + (3 + (c >> 3 & 1)) * (1 + (c >> 2 & 1) + (c >> 4 & 1)) - (c >> 4 & 1);
#endif
    SOLTO uint32_t d[36]; if (len > 36) len = 36; d[0] = P_COR(s[0]);
    if (k == 1) { int g = c >> 4 & 1, t = c >> 2 & 1, n = 3 + (c >> 3 & 1), j = 1; for (int i = 0; i < n; i++) { if (g && i) d[j] = P_COR(s[j]), j++; d[j] = P_XY(s[j]); j++; if (t) d[j] = P_UV(s[j]), j++; } }
    else if (k == 2) { int g = c >> 4 & 1; for (int i = 1; i < len; i++) d[i] = !(g && !(i & 1)) || ((c & 8) && (s[i] & 0xF000F000) == 0x50005000) ? P_XY(s[i]) : P_COR(s[i]); }
    else { int j = 1; d[j] = P_XY(s[j]); j++; if (c & 4) d[j] = P_UV(s[j]), j++; if (!(c & 24)) d[j] = P_XY(s[j]); }
    return pacote(d, len);
}
#endif
static QUENTE void anda(const uint32_t *p) {
    int left = 65536;
    while (--left) {
        uint32_t tag = *p, next = tag & 0xFFFFFF; int len = tag >> 24;
        if (len) {
            tela64_info.pacotes++;
#ifdef TELA64_EXTRA                                        /* pacote proprio do projeto (tamanho 0x40): funcao que recebe as palavras dele */
            if (len == 0x40) TELA64_EXTRA(p + 1); else
#endif
            
#ifdef TELA64_PALAVRAS
            for (int i = 0; i < len;) {
#ifndef TELA64_SEM_RSP
                uint32_t c = p[1 + i] >> 24; if (__builtin_expect(c >> 5 == 1 && !s_fora && !tela64_copia, 1) && rapido(p + 1 + i)) { i += 1 + (3 + (c >> 3 & 1)) * (1 + (c >> 2 & 1) + (c >> 4 & 1)) - (c >> 4 & 1); continue; }
#endif
                i += palavras(p + 1 + i, len - i);
            }
        }
#else
            if (len & TELA64_ESTADO) estados(p + 1, len & 0x7F); else for (int i = 0; i < len;) i += pacote(p + 1 + i, len - i); }
#endif
        if (next == 0xFFFFFF) break;
        p = (const uint32_t *)(next | 0x80000000u);
    }
}
void tela64_lista(const uint32_t *ot) { if (!s_na && !s_ambnovo) { s_amb = (Ambiente){ .clip = { 0, 0, 320, 240 } }; s_ambnovo = true; } ambiente_aplica(); if (!s_aberto) { s_ambnovo = true; bool l = s_amb.limpa; s_amb.limpa = false; ambiente_aplica(); s_amb.limpa = l; } ocioso(); uint32_t t = TICKS_READ(); anda(ot); s_us += TICKS_READ() - t;
#if defined(TELA64_PALAVRAS) && !defined(TELA64_SEM_RSP)
    if (s_pac_novo) { s_pac_novo = false; s_pac_sinc = rspq_syncpoint_new(); rspq_flush(); s_pac_voa = true; }
#endif
}
/* o jogo confirma a tela que ja estava no ar enquanto monta a outra: o quadro em montagem ainda nao e para ver (ele vai redesenhar por cima; acontece em troca de camera) */
void tela64_mostra(const Ret *d) {
    if (s_aberto && s_dn >= 0 && s_da != s_dn && d->w && s_area[s_dn].fb && s_area[s_dn].x == d->x && s_area[s_dn].y == d->y) return;
    quadro_fecha(); if (d->w && d->h) s_dn = area_nova(d);
}
void tela64_vsync(void) { if (s_aberto && s_da == s_dn) quadro_fecha(); }
/* larga a tela para outro modulo usar (filme). O proximo desenho abre tudo de novo */
void tela64_solta(void) { quadro_fecha(); rspq_wait(); if (s_wa) display_close(); s_wa = s_ha = s_wt = s_ht = 0; free(s_rasc); s_rasc = NULL; for (int i = 0; i < NFRAMES; i++) { free(s_list[i]); free(s_arena[i]); s_list[i] = s_arena[i] = NULL; } for (int i = 0; i < 2; i++) s_area[i].fb = NULL; s_sync[0] = s_sync[1] = 0; }
bool tela64_aberta(void) { return s_aberto; }
bool tela64_e_tela(const Ret *r) { return area_de(r->x, r->y, r->w, r->h) >= 0; }
void tela64_apaga(bool a) { s_apaga = a; }
void tela64_conserva(bool a) { s_conserva = a; }
void tela64_espera(void) {
#if defined(TELA64_PALAVRAS) && !defined(TELA64_SEM_RSP)
    if (s_pac_voa) pac_espera();
#endif
    if (s_rsp_voa) rsp_espera(); if (!s_aberto) rspq_wait(); }

/* ------------------------------------------------------------------ memoria de video (1024x512, na organizacao que o jogo espera) */
/* a regiao esta numa tela: devolve a imagem ja terminada e tira o canto dela de r */
static COLD const uint16_t *le_tela(Ret *r, int *passo) {
    int ar = area_de(r->x, r->y, r->w, r->h); if (ar < 0) return NULL;
    Area *q = &s_area[ar]; surface_t *f = s_aberto && ar == s_da ? s_fb : q->fb; if (!f || f->stride / 2 != q->w) return NULL;
    if (s_aberto) list_flush(); rspq_wait(); r->x -= q->x; r->y -= q->y; *passo = f->stride / 2; return UncachedAddr(f->buffer);
}
/* gravou por cima de uma tela: o RDP pinta o mesmo pedaco nela */
static const Ret *s_origem;                             /* a cor vem de outra tela ou de outro canto da mesma: o RDP copia sozinho */
static COLD void pinta_tela(const Ret *r, bool cor, uint8_t cr, uint8_t cg, uint8_t cb) {
    int ar = area_de(r->x, r->y, 1, 1); if (ar < 0 || (s_aberto && ar != s_da)) return;
    bool abriu = !s_aberto; if (abriu) { bool a = s_ambnovo; s_ambnovo = false; quadro_abre(ar); s_ambnovo = a; } room(); alvo(false);
    int c[4] = { s_scx0, s_scy0, s_scx1, s_scy1 }, x0 = r->x - s_bx, y0 = r->y - s_by; bool fora = s_fora; s_scx0 = s_scy0 = 0; s_scx1 = s_wt; s_scy1 = s_ht; s_fora = false; W2(OP(C_SCISSOR), (s_wt << 14) | (s_ht << 2));
    set_blend(0, 0, 0); set_comb(K_FLAT); set_prim(cor ? (uint32_t)cr << 16 | cg << 8 | cb : 0); emit_fill(x0, y0, x0 + r->w, y0 + r->h);
    if (!cor && !s_origem) for (int y = r->y; y < r->y + r->h;) { int h = 256 - (y & 255); if (h > r->y + r->h - y) h = r->y + r->h - y; for (int x = r->x; x < r->x + r->w;) { int w = 128 - (x & 63), tp = 0x100 | (x >> 6 & 15) | (y >> 8 & 1) << 4; if (w > r->x + r->w - x) w = r->x + r->w - x; s_naotela = true; ret_tex(x - s_bx, y - s_by, w, h, x & 63, y & 255, 1, 1, tp, 0, 0, 1, 128, 128, 128); s_naotela = false; x += w; } y += h; }
    if (s_origem) { int ox = s_origem->x, oy = s_origem->y; for (int y = 0; y < r->h;) { int h = 256 - ((oy + y) & 255); if (h > r->h - y) h = r->h - y; for (int x = 0; x < r->w;) { int sx = ox + x, sy = oy + y, w = 128 - (sx & 63); if (w > r->w - x) w = r->w - x; ret_tex(x0 + x, y0 + y, w, h, sx & 63, sy & 255, 1, 1, 0x100 | (sx >> 6 & 15) | (sy >> 8 & 1) << 4, 0, 0, 1, 128, 128, 128); x += w; } y += h; } }
    s_scx0 = c[0]; s_scy0 = c[1]; s_scx1 = c[2]; s_scy1 = c[3]; s_fora = fora; room(); W2(OP(C_SCISSOR) | (c[0] << 14) | (c[1] << 2), (c[2] << 14) | (c[3] << 2));
}
/* imagem que cai inteira dentro de uma tela: o RSP converte e grava, direto na tela em montagem */
DEFINE_RSP_UCODE(rsp_tela64);
static bool carrega_rsp(const Ret *r, const void *sp, TmModo m) {
    static uint32_t id; int x = r->x, y = r->y, w = r->w, h = r->h;
    if (m == TM_DISCO || w * h < 2048 || w > 512 || (w | x) & 7 || (uintptr_t)sp & 1 || x < 0 || y < 0 || x + w > 1024 || y + h > 512) return false;
    int ar = area_de(x, y, w, h); if (ar < 0 || (s_aberto && ar != s_da) || y + h > s_area[ar].y + s_area[ar].h || (x - s_area[ar].x) & 3) return false;
    if (!s_aberto) { bool a = s_ambnovo; s_ambnovo = false; quadro_abre(ar); s_ambnovo = a; }
    if (!id) id = rspq_overlay_register(&rsp_tela64);
    s_bulk = w * h >= 4096; gfx_tex_write_begin(x, y, w, h); s_bulk = false; CT(7, w * h);
    room(); list_flush(); data_cache_writeback_invalidate_all(); s_suja = false;
    rdpq_fence();                                                               /* o que ja foi mandado pintar fica por baixo da imagem */
    uint32_t de = PhysicalAddr(sp), tela = PhysicalAddr(s_fb->buffer) + (y - s_by) * s_fb->stride + (x - s_bx) * 2, vr = PhysicalAddr(&texmem[y][x]);
    for (int k = 0; k < h; k += 24) {                                           /* em pedacos: entre um e outro o som pode passar na frente */
        int n = h - k < 24 ? h - k : 24; rspq_write(id, 0, de + k * w * 2, tela + k * s_fb->stride, vr + k * 2048, (m == TM_PALAVRA ? 0x80000000u : 0) | n << 16 | w * 2, s_fb->stride);
    }
    s_rsp_sinc = rspq_syncpoint_new(); int q[4] = { x, y, x + w, y + h }; for (int i = 0; i < 4; i++) if (!s_rsp_voa || (i < 2 ? q[i] < s_rsp_r[i] : q[i] > s_rsp_r[i])) s_rsp_r[i] = q[i];
    s_rsp_voa = true; rspq_flush(); s_tm.w = 0;
    return true;
}
static void carrega(const Ret *r, const void *sp, TmModo m);
void tela64_carrega(const Ret *r, const void *sp, TmModo m) { if (carrega_rsp(r, sp, m)) rsp_espera(); else carrega(r, sp, m); }
/* como o LoadImage do PS1: volta na hora, e os dados so podem ser mexidos depois de tela64_espera (DrawSync) */
/* Imagem pequena espera aqui mesmo: no PS1 ela ja teria ido quando o jogo voltasse a mexer nos dados, e ha jogo que conta com isso (tiras do MDEC) */
#define SOLTA_MIN 32768
void tela64_carrega_solta(const Ret *r, const void *sp, TmModo m) { if (!carrega_rsp(r, sp, m)) carrega(r, sp, m); else if (r->w * r->h < SOLTA_MIN) rsp_espera(); }
void tela64_dados(void) { if (s_rsp_voa) rsp_espera(); }
static void carrega(const Ret *r, const void *sp, TmModo m) {
    int x = r->x & 1023, y = r->y & 511, w = r->w, h = r->h; if (w <= 0 || h <= 0) return; if (x + w > 1024) w = 1024 - x;
    CT(5, w * h); s_suja = true; s_bulk = w * h >= 4096; gfx_tex_write_begin(x, y, w, h); s_bulk = false; const uint8_t *s = sp; const uint16_t *v = sp;
    for (int j = 0; j < h; j++) {
        uint16_t *d = texmem[(y + j) & 511] + x;
        if (!((uintptr_t)d & 3) && !((uintptr_t)(m == TM_DISCO ? s : (const uint8_t *)v) & 3) && !(w & 1)) {      /* o caso comum: 2 ou 4 pontos por vez */
            const uint32_t *q = m == TM_DISCO ? (const uint32_t *)s : (const uint32_t *)v; uint32_t *o = (uint32_t *)d; int k = w / 2;
            if (m == TM_PALAVRA) { if (!(((uintptr_t)q | (uintptr_t)o) & 7)) for (; k > 1; k -= 2, q += 2, o += 2) { uint64_t t = *(const uint64_t *)q; *(uint64_t *)o = (t >> 16 & 0x0000FFFF0000FFFFull) | (t & 0x0000FFFF0000FFFFull) << 16; } for (; k; k--) { uint32_t t = *q++; *o++ = t >> 16 | t << 16; } }
            else if (m == TM_DISCO) for (; k; k--) { uint32_t t = *q++; *o++ = (t >> 8 & 0x00FF00FF) | (t & 0x00FF00FF) << 8; } else for (; k; k--) *o++ = *q++;
            s += r->w * 2; v += r->w; continue;
        }
        if (m == TM_DISCO) { for (int i = 0; i < w; i++) d[i] = s[i * 2] | s[i * 2 + 1] << 8; s += r->w * 2; } else { for (int i = 0; i < w; i++) d[i] = m == TM_PALAVRA ? *(const uint16_t *)((uintptr_t)(v + i) ^ 2) : v[i]; v += r->w; }
    }
    pinta_tela(r, false, 0, 0, 0);
}
void tela64_guarda(const Ret *rr, void *dp, TmModo m) {
    Ret r = *rr; int passo = 0; const uint16_t *f = le_tela(&r, &passo); if (!f) gfx_tex_read_begin(r.x & 1023, r.y & 511, r.w, r.h); uint8_t *o = dp; uint16_t *v = dp; int n = 0;
    for (int j = 0; j < r.h; j++) for (int i = 0; i < r.w; i++, n++) {
        uint16_t c = f ? j + r.y < s_ht ? f[(r.y + j) * passo + r.x + i] : 0 : texmem[(r.y + j) & 511][(r.x + i) & 1023]; if (f) c = c >> 11 | (c >> 1 & 0x3E0) | (c << 9 & 0x7C00);
        if (m == TM_DISCO) { o[n * 2] = c; o[n * 2 + 1] = c >> 8; } else if (m == TM_PALAVRA) *(uint16_t *)((uintptr_t)(v + n) ^ 2) = c; else v[n] = c;
    }
}
void tela64_move(const Ret *rr, int x, int y) {
    Ret r = *rr; int passo = 0; x &= 1023; y &= 511;
    int de = area_de(r.x, r.y, r.w, r.h), pa = area_de(x, y, r.w, r.h);
    if (de >= 0 && de == pa && r.x == x && r.y == y) return;
    bool cruza = de == pa && r.x < x + r.w && x < r.x + r.w && r.y < y + r.h && y < r.y + r.h;
    if (de >= 0 && pa >= 0 && !cruza && s_aberto && pa == s_da && (de == s_da || (s_area[de].fb && s_area[de].fb->stride / 2 == s_area[de].w)) && r.y + r.h <= s_area[de].y + s_area[de].h) {
        Ret d = { x, y, r.w, r.h }; s_origem = &r; pinta_tela(&d, false, 0, 0, 0); s_origem = NULL; return;
    }
    s_suja = true; const uint16_t *f = le_tela(&r, &passo);
    if (f) {                                                                    /* pedaco da tela que vira textura: fica na cor do N64 */
        int w = r.w, h = r.h; if (x + w > 1024) w = 1024 - x; if (y + h > 512) h = 512 - y; if (r.y + h > s_ht) h = s_ht - r.y; if (w <= 0 || h <= 0) return;
        gfx_tex_write_begin(x, y, w, h); marca_rdp(x, y, x + w, y + h); for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) texmem[y + j][x + i] = f[(r.y + j) * passo + r.x + i] | 1;
    } else {
        gfx_tex_read_begin(r.x & 1023, r.y & 511, r.w, r.h); gfx_tex_write_begin(x, y, r.w, r.h);
        for (int j = 0; j < r.h; j++) { uint16_t *d = texmem[(y + j) & 511], *s = texmem[(r.y + j) & 511]; for (int i = 0; i < r.w; i++) d[(x + i) & 1023] = s[(r.x + i) & 1023]; }
    }
    Ret d = { x, y, r.w, r.h }; pinta_tela(&d, false, 0, 0, 0);
}
void tela64_pinta(const Ret *r, uint8_t cr, uint8_t cg, uint8_t cb) {
    uint16_t c = cr >> 3 | (cg >> 3) << 5 | (cb >> 3) << 10; s_suja = true; gfx_tex_write_begin(r->x & 1023, r->y & 511, r->w, r->h);
    for (int j = 0; j < r->h; j++) { uint16_t *d = texmem[(r->y + j) & 511]; for (int i = 0; i < r->w; i++) d[(r->x + i) & 1023] = c; }
    pinta_tela(r, true, cr, cg, cb);
}
void tela64_init(void) {
    listas_pega();
    rdpq_init(); gfx_init(); gfx_texmem_reset();
#ifndef TELA64_SEM_RSP
    s_ovl = rspq_overlay_register(&rsp_poli64);
#endif
}

/* 24 bits: cada linha tem 3 bytes por ponto, um atras do outro. Vira 15 bits no mesmo lugar, e o quadro sai pelo caminho de sempre */
void tela64_mostra24(const Ret *d) {
    static uint16_t b[1024], o[640]; int w = d->w > 640 ? 640 : d->w, n = (w * 3 + 1) / 2; if ((d->x & 1023) + n > 1024) n = 1024 - (d->x & 1023);
    for (int j = 0; j < d->h; j++) {
        Ret r = { d->x, d->y + j, n, 1 }; tela64_guarda(&r, b, TM_VALOR);
        for (int i = 0, k = 0; i < w; i++, k += 3) { uint32_t p = k >> 1; if (p + 1 >= (uint32_t)n && k & 1) break; uint32_t c = k & 1 ? (b[p] >> 8) | (uint32_t)b[p + 1] << 8 : b[p] | (uint32_t)(b[p + 1] & 255) << 16; o[i] = (c >> 3 & 31) | (c >> 11 & 31) << 5 | (c >> 19 & 31) << 10; }
        r.w = w; tela64_carrega(&r, o, TM_VALOR);
    }
    tela64_mostra(d);
}
