/* malha64: ver malha64.h e o README */
#include <malloc.h>
#include <math.h>
#include <string.h>
#include "malha64.h"
typedef struct { uint16_t n, r_; int16_t *i; } Tira;
typedef struct { uint16_t osso, n; uint32_t onde; } Carga;       /* osso = nossos: costura, em SEG_PONTOS */
typedef struct M64Copia { struct M64Copia *prox; uint32_t quadro; T3DVertPacked *v; } M64Copia;
typedef struct { uint8_t osso, fim; uint16_t r_; float peso, v[3]; } Influencia;        /* v ja vezes peso / 4096 */
typedef struct { uint16_t nv, nt; T3DVertPacked *v; Tira *t; Carga *c; } Leva;         /* v: endereco, ou distancia do comeco dos pontos quando o objeto muda de forma */
#define QUADROS 3
#define SEG_PONTOS 1
#define SEG_OSSOS 2
typedef struct M64Grupo { int16_t tex; uint8_t modo, abr; uint16_t nl, r_; Leva *l; } M64Grupo;          /* modo: 1 luz, 2 dupla face, 4 semitransparente */
typedef struct M64Tex { uint16_t w, h; uint8_t fmt, r_; uint16_t linha; void *d; uint16_t *pal; } M64Tex;
#define HOT __attribute__((optimize("O3", "no-math-errno")))
struct Malha64Info malha64_info;
static T3DViewport s_vp; static T3DMat4FP *s_mat; static int s_nmat, s_pos, s_q; static uint32_t s_quadro = QUADROS; static float s_esc = 1, s_perto, s_longe, s_fx, s_fy, s_kx, s_ky, s_n[4], s_iey = 1; static M64Camera s_cam;
typedef struct { struct { float d[3]; uint8_t c[4]; } l[3]; int n; uint8_t amb[3]; } Luzes; static Luzes s_l;
#define s_luz s_l.l
#define s_nluz s_l.n
#define s_amb s_l.amb


void malha64_init(int n) { t3d_init((T3DInitParams){}); s_nmat = n; s_mat = malloc_uncached(sizeof(T3DMat4FP) * n * QUADROS); s_vp = t3d_viewport_create_buffered(QUADROS); }

/* ---------------------------------------------------------------- arquivo */
static void grava_grupo(const Malha64 *m, const M64Obj *o, const M64Grupo *g, int *ult, int *modo) {
    int md = g->modo | g->abr << 4 | (g->tex >= 0) << 8;
    if (md != *modo) {
        *modo = md; rdpq_sync_pipe(); rdpq_mode_begin();
        bool soma = g->modo & 4;      /* a forca da cor vem na transparencia, ver puro() no malha.py */
        if (soma) rdpq_mode_combiner(g->tex >= 0 ? RDPQ_COMBINER1((TEX0, 0, SHADE, 0), (TEX0, 0, SHADE, 0)) : RDPQ_COMBINER1((0, 0, 0, SHADE), (0, 0, 0, SHADE)));
        else rdpq_mode_combiner(g->tex >= 0 ? RDPQ_COMBINER1((TEX0, 0, SHADE, 0), (0, 0, 0, TEX0)) : RDPQ_COMBINER1((0, 0, 0, SHADE), (0, 0, 0, 1)));
        rdpq_mode_alphacompare(g->tex >= 0);
        if (g->modo & 4) { t3d_fog_set_enabled(false); rdpq_mode_fog(0); rdpq_mode_blender(RDPQ_BLENDER_MULTIPLY); rdpq_mode_zbuf(true, false); } else { rdpq_mode_blender(0); rdpq_mode_zbuf(true, true); }
        rdpq_mode_end();
        t3d_state_set_drawflags(T3D_FLAG_SHADED | T3D_FLAG_DEPTH | (g->tex >= 0 ? T3D_FLAG_TEXTURED : 0) | (g->modo & 1 ? 0 : T3D_FLAG_NO_LIGHT) | (g->modo & 2 ? 0 : T3D_FLAG_CULL_FRONT));
    }
    if (g->tex >= 0 && g->tex != *ult) {
        const M64Tex *t = &m->t[g->tex]; const M64Tex *a = *ult >= 0 ? &m->t[*ult] : NULL; *ult = g->tex; surface_t s = surface_make(t->d, t->fmt == 0 ? FMT_CI4 : t->fmt == 1 ? FMT_CI8 : t->fmt == 2 ? FMT_RGBA16 : FMT_RGBA32, t->w, t->h, t->linha);
        if (!a || !a->pal != !t->pal) rdpq_mode_tlut(t->pal ? TLUT_RGBA16 : TLUT_NONE);
        if (t->pal && (!a || a->pal != t->pal)) rdpq_tex_upload_tlut(t->pal, 0, t->fmt ? 256 : 16);
        rdpq_tex_upload(TILE0, &s, NULL);
    }
    for (int i = 0; i < g->nl; i++) { const Leva *l = &g->l[i];
        if (o->tipo == 2) for (int k = 0, n = 0; n < l->nv; n += l->c[k++].n) { t3d_matrix_set(t3d_segment_address(SEG_OSSOS, (T3DMat4FP *)0 + l->c[k].osso), false); t3d_vert_load(l->c[k].osso == o->nossos ? t3d_segment_address(SEG_PONTOS, (void *)l->c[k].onde) : l->v + n / 2, n, l->c[k].n); }
        else t3d_vert_load(o->tipo ? t3d_segment_address(SEG_PONTOS, l->v) : l->v, 0, l->nv);
        for (int k = 0; k < l->nt; k++) t3d_tri_draw_strip(l->t[k].i, l->t[k].n);
        t3d_tri_sync(); }
}
Malha64 *malha64_abre(const char *nome) {
    int tam; Malha64 *m = asset_load(nome, &tam); uint8_t *b = (uint8_t *)m; assertf(!memcmp(m->id, "M644", 4), "%s nao e um .m64", nome);
    #define PT(p) ((p) = (void *)(b + (uint32_t)(p)))
    PT(m->o); PT(m->t); for (int i = 0; i < m->ntex; i++) { PT(m->t[i].d); if (m->t[i].pal) PT(m->t[i].pal); }
    for (int i = 0; i < m->nobj; i++) { M64Obj *o = &m->o[i]; PT(o->g); if (o->tipo == 1 || o->nv) { PT(o->v); PT(o->mapa); PT(o->meios); } if (o->tipo == 2) PT(o->esfera); for (int j = 0; j < m->o[i].ngrupos; j++) { M64Grupo *g = &m->o[i].g[j]; PT(g->l); for (int k = 0; k < g->nl; k++) { Leva *l = &g->l[k]; if (o->tipo != 1) PT(l->v); if (o->tipo == 2) PT(l->c); PT(l->t); for (int n = 0; n < l->nt; n++) { PT(l->t[n].i); t3d_indexbuffer_convert(l->t[n].i, l->t[n].n); } } } }
    data_cache_hit_writeback(b, tam);
    for (int i = 0; i < m->nobj; i++) { M64Obj *o = &m->o[i]; rspq_block_begin(); int ult = -1, modo = -1; for (int j = 0; j < o->ngrupos; j++) grava_grupo(m, o, &o->g[j], &ult, &modo); o->b = rspq_block_end(); }
    return m;
}
void malha64_fecha(Malha64 *m) { for (int i = 0; i < m->nobj; i++) { rspq_block_free(m->o[i].b); for (M64Copia *c = m->o[i].copias, *p; c; c = p) { p = c->prox; free(c->v); free(c); } } free(m); }

/* ---------------------------------------------------------------- quadro */
static bool s_neb;
void malha64_comeca(const M64Camera *c) {
    s_cam = *c; s_q = (s_q + 1) % QUADROS; s_quadro++; s_pos = 0; malha64_info = (struct Malha64Info){ 0 };
    s_esc = c->longe > 8192 ? 8192 / c->longe : 1; float n = s_perto = c->perto * s_esc, f = s_longe = c->longe * s_esc;     /* a matriz do RSP tem 16 bits de inteiro */
    s_vp.offset[0] = c->x; s_vp.offset[1] = c->y; s_vp.size[0] = c->pw ? c->pw : c->w; s_vp.size[1] = c->ph ? c->ph : c->h; T3DMat4 p; memset(&p, 0, sizeof p);
    /* x na tela = ox + x * dist / z, como no GTE; o y do PS1 cresce para baixo */
    p.m[0][0] = s_fx = 2.0f * c->dist / c->w; s_iey = c->ey ? 1 / c->ey : 1; s_fy = 2.0f * c->dist / c->h; p.m[1][1] = -s_fy / s_iey; p.m[2][0] = s_kx = 2.0f * c->ox / c->w - 1; p.m[2][1] = -(s_ky = 2.0f * c->oy / c->h - 1); p.m[2][2] = (f + n) / (f - n); p.m[2][3] = 1; p.m[3][2] = -2 * f * n / (f - n);
    for (int i = 0; i < 4; i++) { float a = i < 2 ? s_fx : s_fy, b = (i < 2 ? s_kx : s_ky) + (i & 1 ? 1 : -1); s_n[i] = sqrtf(a * a + b * b); }
    T3DMat4 id; t3d_mat4_identity(&id); t3d_viewport_set_w_normalize(&s_vp, n, f); s_vp.matCamera = id; t3d_viewport_set_projection_matrix(&s_vp, &p);
    rdpq_mode_begin(); rdpq_set_mode_standard(); rdpq_mode_antialias(AA_STANDARD); rdpq_mode_zbuf(true, true); rdpq_mode_persp(true); rdpq_mode_filter(c->suave ? FILTER_BILINEAR : FILTER_POINT); rdpq_mode_dithering(DITHER_SQUARE_INVSQUARE); rdpq_mode_end();
    t3d_viewport_attach(&s_vp); t3d_state_set_vertex_fx(T3D_VERTEX_FX_UV_OFFSET, c->suave ? -16 : 0, c->suave ? -16 : 0); malha64_neblina(0, 0, RGBA32(0, 0, 0, 0)); s_nluz = -1; t3d_matrix_push_pos(1);
}
void malha64_termina(void) { if (s_neb) malha64_neblina(0, 0, RGBA32(0, 0, 0, 0)); t3d_matrix_pop(1); t3d_tri_sync(); t3d_state_set_vertex_fx(T3D_VERTEX_FX_NONE, 0, 0); rdpq_sync_pipe(); rdpq_mode_zbuf(false, false); rdpq_mode_persp(false); }
void malha64_neblina(float a, float b, color_t cor) {
    s_neb = a != 0 || b != 0; if (!s_neb) { t3d_fog_set_enabled(false); rdpq_mode_fog(0); return; }
    rdpq_set_fog_color(cor); t3d_fog_set_range(-a * s_esc, -b * s_esc);     /* sinal: no Tiny3D a camera olha para -z, no PS1 para +z */
}
static int cor8(float v) { return v < 0 ? 0 : v > 255 ? 255 : (int)(v + 0.5f); }
static void luzes(const short l[3][3], const short c[3][3], int r, int g, int b) {
    int k = 0;
    for (int i = 0; i < 3; i++) {
        float x = l[i][0], y = l[i][1], z = l[i][2], n = sqrtf(x * x + y * y + z * z); if (n < 1 || !(c[0][i] | c[1][i] | c[2][i])) continue;
        float e = n * (255.0f / 4096 / 4096); s_luz[k].d[0] = x / n; s_luz[k].d[1] = y / n; s_luz[k].d[2] = z / n; for (int j = 0; j < 3; j++) s_luz[k].c[j] = cor8(c[j][i] * e); s_luz[k].c[3] = 0; k++;
    }
    s_nluz = k; s_amb[0] = r; s_amb[1] = g; s_amb[2] = b;
}
void malha64_luz(const MATRIX *l, const MATRIX *c, int r, int g, int b) { luzes(l->m, c->m, r, g, b); }
/* poe as luzes no RSP; g: rotacao que leva a direcao da luz para a camera (NULL = ja esta) */
static void poe_luz(const short g[3][3]) {
    uint8_t a[4] = { s_amb[0], s_amb[1], s_amb[2], 255 }; t3d_light_set_ambient(a);
    for (int i = 0; i < s_nluz; i++) {
        const float *d = s_luz[i].d; T3DVec3 v = {{ d[0], d[1], d[2] }}; if (g) for (int k = 0; k < 3; k++) v.v[k] = (g[k][0] * d[0] + g[k][1] * d[1] + g[k][2] * d[2]) * (k == 1 ? s_iey : 1);
        t3d_light_set_directional(i, s_luz[i].c, &v);
    }
    t3d_light_set_count(s_nluz);
}
/* os seis lados do que a camera ve contra uma esfera: um bit por lado em que ela esta toda fora */
static int fora(const short r[3][3], const int32_t t[3], const int16_t e[3], float raio0) {
    float k = s_esc / 4096, c[3], raio = 0;
    for (int i = 0; i < 3; i++) c[i] = (r[i][0] * e[0] + r[i][1] * e[1] + r[i][2] * e[2]) * k + t[i] * s_esc;
    for (int j = 0; j < 3; j++) { float q = 0; for (int i = 0; i < 3; i++) q += (float)r[i][j] * r[i][j]; if (q > raio) raio = q; } raio = sqrtf(raio) * k * raio0;      /* a matriz pode ter escala */
    float z = c[2], x = c[0] * s_fx + s_kx * z, y = c[1] * s_fy + s_ky * z;
    return (z + raio < s_perto) | (z - raio > s_longe) << 1 | (x - z > raio * s_n[0]) << 2 | (-x - z > raio * s_n[1]) << 3 | (y - z > raio * s_n[2]) << 4 | (-y - z > raio * s_n[3]) << 5;
}
static T3DMat4FP *matrizes(int n) { assertf(s_pos + n <= s_nmat, "malha64: mais de %d matrizes num quadro", s_nmat); T3DMat4FP *f = &s_mat[s_q * s_nmat + s_pos]; s_pos += n; return f; }
static HOT void poe_matriz(T3DMat4FP *f, const short r[3][3], const int32_t t[3], int casas) {        /* r NULL: identidade */
    static const short um[3][3] = { { 4096, 0, 0 }, { 0, 4096, 0 }, { 0, 0, 4096 } }; const int k = s_esc * 16384, ky = r ? (int)(s_esc * s_iey * 16384) : k, c = 10 + casas; const bool um_ = s_esc == 1; if (!r) r = um;
    typedef uint32_t __attribute__((may_alias)) U32; U32 *w = (U32 *)f;        /* 16.16: em cada linha, 4 inteiros e depois 4 fracoes */
    #define META(l, x, y, z, h) do { int x_ = x, y_ = y, z_ = z; w[l * 4] = (x_ & 0xFFFF0000) | (uint32_t)y_ >> 16; w[l * 4 + 1] = (z_ & 0xFFFF0000) | h; w[l * 4 + 2] = (uint32_t)x_ << 16 | (y_ & 0xFFFF); w[l * 4 + 3] = (uint32_t)z_ << 16; } while (0)
    for (int j = 0; j < 3; j++) META(j, r[0][j] * k >> c, r[1][j] * ky >> c, r[2][j] * k >> c, 0);
    int y = t[1] * (s_esc * s_iey * 65536); if (um_) META(3, t[0] << 16, y, t[2] << 16, 1); else META(3, (int)(t[0] * (s_esc * 65536)), y, (int)(t[2] * (s_esc * 65536)), 1);
}
static void manda(const M64Obj *o) {
    if (s_neb) { t3d_fog_set_enabled(true); rdpq_mode_fog(RDPQ_FOG_STANDARD); }      /* a parte transparente do objeto anterior desligou */
    rspq_block_run(o->b); malha64_info.triangulos += o->ntri;
}
static bool desenha(const Malha64 *m, int obj, const M64Forma *fo, const short r[3][3], const int32_t t[3]) {
    const M64Obj *o = &m->o[obj]; malha64_info.objetos++; assertf(o->tipo != 2, "malha64: objeto %d tem ossos, use malha64_desenha_ossos", obj);
    if (fora(r, t, fo ? fo->c : o->c, fo ? fo->raio : o->raio)) { malha64_info.fora++; return false; }
    T3DMat4FP *f = matrizes(1); poe_matriz(f, r, t, o->casas); t3d_matrix_set(f, false); if (o->tipo) t3d_segment_set(SEG_PONTOS, fo ? fo->v[fo->q] : o->v); manda(o); return true;
}
/* normal de tamanho 4096 -> 5.6.5 com sinal */
static inline uint16_t n565(int x, int y, int z) {
    x = (x * 31 + 4096) >> 13; y = (y * 63 + 4096) >> 13; z = (z * 31 + 4096) >> 13; x = x > 15 ? 15 : x < -16 ? -16 : x; y = y > 31 ? 31 : y < -32 ? -32 : y; z = z > 15 ? 15 : z < -16 ? -16 : z; return (x & 31) << 11 | (y & 63) << 5 | (z & 31);
}
/* copia livre dos pontos de costura: quem desenha o mesmo boneco duas vezes no quadro usa duas */
static M64Copia *copia(M64Obj *o) {
    for (M64Copia *c = o->copias; c; c = c->prox) if (s_quadro - c->quadro >= QUADROS) { c->quadro = s_quadro; return c; }
    M64Copia *c = malloc(sizeof *c); c->v = memalign(16, o->nv * 16); memcpy(c->v, o->v, o->nv * 16); c->prox = o->copias; o->copias = c; c->quadro = s_quadro; return c;
}
typedef struct __attribute__((packed, aligned(4), may_alias)) { uint64_t q; } Oito;        /* SVECTOR so garante 4 bytes de alinhamento */
/* pontos que misturam ossos: soma de peso * (osso x ponto), no espaco da camera e contada a partir de org. Devolve as casas de fracao usadas */
static void escreve(const M64Obj *o, T3DVertPacked *v, const SVECTOR *p, const uint16_t *nm, int base);
static HOT int costura(const M64Obj *o, const MATRIX *a, T3DVertPacked *v, int32_t org[3]) {
    int np = o->npontos, nn = o->nnormais, no = o->nossos; float mt[no][12] __attribute__((uninitialized)); SVECTOR s[np] __attribute__((uninitialized)); uint16_t nm[nn + 1] __attribute__((uninitialized));
    const Influencia *q = (const Influencia *)o->meios; const int32_t t0[3] = { a[q->osso].t[0], a[q->osso].t[1], a[q->osso].t[2] };      /* origem: um osso que com certeza existe */
    float mx = 1; for (int i = 0; i < 3; i++) org[i] = t0[i];
    for (int i = 0; i < no; i++) {
        float *m = mt[i], c = 0; int l = 0; if ((uint16_t)o->esfera[i][3] == 0xFFFF) continue;
        for (int j = 0; j < 3; j++, m += 4) { float y = j == 1 ? s_iey : 1; m[0] = a[i].m[j][0] * y; m[1] = a[i].m[j][1] * y; m[2] = a[i].m[j][2] * y; m[3] = (a[i].t[j] - t0[j]) * y; c += m[0] * m[0] + m[1] * m[1] + m[2] * m[2]; int d = a[i].t[j] - t0[j]; if (d < 0) d = -d; if (d > l) l = d; }
        const int16_t *e = o->esfera[i]; float r = l + sqrtf(c) * (1 / 4096.f) * (abs(e[0]) + abs(e[1]) + abs(e[2]) + (uint16_t)e[3]); if (r > mx) mx = r;       /* nenhum ponto passa disto */
    }
    int e = 0; while (e < 4 && mx * (2 << e) < 32767) e++; float k = 1 << e; if (mx > 32767) { static bool foi; if (!foi) debugf("malha64: costura longe demais do corpo\n"); foi = true; }
    #define GIRA(mais) const float *m = mt[q->osso], i = q->v[0], j = q->v[1], l = q->v[2]; x += m[0] * i + m[1] * j + m[2] * l mais(3); y += m[4] * i + m[5] * j + m[6] * l mais(7); z += m[8] * i + m[9] * j + m[10] * l mais(11)
    #define ANDA(k) + m[k] * w
    #define NADA(k)
    for (int n = 0; n < np; n++) {
        float x = 0, y = 0, z = 0; do { float w = q->peso; GIRA(ANDA); } while (!q++->fim);
        int a_ = x * k, b = y * k, c = z * k; ((Oito *)&s[n])->q = (uint64_t)(uint32_t)(a_ << 16 | (b & 0xFFFF)) << 32 | (uint32_t)c << 16;
    }
    /* normal de um osso so ja sai com tamanho 1; de matriz com escala ou de mistura, tem de acertar */
    for (int i = 0; i < no; i++) { float *m = mt[i]; if ((uint16_t)o->esfera[i][3] == 0xFFFF) continue; float r = m[0] * m[0] + m[4] * m[4] + m[8] * m[8], f = r > 0 ? 4096 / sqrtf(r) : 0; if (f < 0.99f || f > 1.01f) for (int j = 0; j < 12; j++) m[j] *= f; }
    for (int n = 0; n < nn; n++) {
        float x = 0, y = 0, z = 0; bool so = q->fim; do { GIRA(NADA); } while (!q++->fim);
        float f = 15.4f / 4096; if (!so) { float r = x * x + y * y + z * z; f = r > 0 ? 15.4f / sqrtf(r) : 0; }
        int a_ = x * f, b = y * (f * 2), c = z * f; nm[n] = (a_ & 31) << 11 | (b & 63) << 5 | (c & 31);
    }
    escreve(o, v, s, nn ? nm : NULL, 0); return e;
}
bool malha64_desenha_ossos(const Malha64 *m, int obj, const MATRIX *a, const MATRIX *camera) {
    const M64Obj *o = &m->o[obj]; malha64_info.objetos++; assertf(o->tipo == 2, "malha64: objeto %d nao tem ossos", obj); int fo = 63; int32_t t[3];
    #define T(i) (t[0] = a[i].t[0], t[1] = a[i].t[1], t[2] = a[i].t[2], t)
    for (int i = 0; i < o->nossos && fo; i++) if ((uint16_t)o->esfera[i][3] != 0xFFFF) fo &= fora(a[i].m, T(i), o->esfera[i], (uint16_t)o->esfera[i][3]);
    if (fo) { malha64_info.fora++; return false; }                                      /* todos os ossos do lado de fora do mesmo lado */
    if (s_nluz >= 0) poe_luz(camera ? camera->m : NULL);
    T3DMat4FP *f = matrizes(o->nossos + (o->nv != 0)); for (int i = 0; i < o->nossos; i++) poe_matriz(&f[i], a[i].m, T(i), o->casas);
    if (o->nv) { M64Copia *c = copia((M64Obj *)o); int e = costura(o, a, c->v, t); poe_matriz(&f[o->nossos], NULL, t, e); t3d_segment_set(SEG_PONTOS, c->v); }
    t3d_segment_set(SEG_OSSOS, f); manda(o); return true;
}
/* ---------------------------------------------------------------- forma */
M64Forma *malha64_forma(const Malha64 *m, int obj) {
    const M64Obj *o = &m->o[obj]; assertf(o->tipo == 1, "malha64: objeto %d nao muda de forma (converta com --forma)", obj); M64Forma *f = calloc(1, sizeof *f); f->m = m; f->obj = obj; f->raio = o->raio; memcpy(f->c, o->c, sizeof f->c);
    for (int i = 0; i < QUADROS; i++) { f->v[i] = memalign(16, o->nv * 16); memcpy(f->v[i], o->v, o->nv * 16); data_cache_hit_writeback(f->v[i], o->nv * 16); }
    f->t = malloc(sizeof(SVECTOR) * (o->npontos + o->nmeios + o->nnormais + o->nmeiosn + 1)); return f;
}
void malha64_forma_fecha(M64Forma *f) { for (int i = 0; i < QUADROS; i++) free(f->v[i]); free(f->t); free(f); }
/* os pontos que o conversor criou ao cortar faces: sempre o meio de dois que ja existem */
static const SVECTOR *meios(SVECTOR *t, const SVECTOR *p, int n, uint16_t (*q)[2], int nq) {
    if (!nq) return p;
    if (t != p) memcpy(t, p, n * sizeof *t);
    for (int i = 0; i < nq; i++) { const SVECTOR *a = &t[q[i][0]], *b = &t[q[i][1]]; t[n + i] = (SVECTOR){ (a->vx + b->vx) >> 1, (a->vy + b->vy) >> 1, (a->vz + b->vz) >> 1 }; } return t;
}
/* dois pontos em 32 bytes: x y z normal | x y z normal | cores | posicoes na textura. As contas vao aos pares, com leitura e escrita de 64 bits.
 * nm: normais ja em 5.6.5; NULL = fica a que esta (base: volta a do arquivo) */
static void escreve(const M64Obj *o, T3DVertPacked *v, const SVECTOR *p, const uint16_t *nm, int base) {
    typedef uint64_t __attribute__((may_alias)) U64; U64 *d = (U64 *)v; const U64 *b = (const U64 *)o->v; const uint16_t (*w)[2] = (const uint16_t (*)[2])o->mapa; const Oito *P = (const Oito *)p;
    #define PAR(normal) for (int k = 0; k < o->nv; k += 2, d += 4, b += 4, w += 2) for (int j = 0; j < 2; j++) d[j] = (P[w[j][0]].q & ~0xFFFFULL) | (normal)
    if (nm) PAR(w[j][1] == 0xFFFF ? 0 : nm[w[j][1]]); else if (base) PAR(b[j] & 0xFFFF); else PAR(d[j] & 0xFFFF);
    data_cache_hit_writeback(v, o->nv * 16);
}
void malha64_poe(M64Forma *f, const SVECTOR *p, const SVECTOR *n) {
    const M64Obj *o = &f->m->o[f->obj]; int mn[3] = { 32767, 32767, 32767 }, mx[3] = { -32768, -32768, -32768 }; f->q = (f->q + 1) % QUADROS;
    #define LIM(i, c) do { int x = p[k].c; if (x < mn[i]) mn[i] = x; if (x > mx[i]) mx[i] = x; } while (0)
    for (int k = 0; k < o->npontos; k++) { LIM(0, vx); LIM(1, vy); LIM(2, vz); }
    float s = 0; for (int i = 0; i < 3; i++) { float d = (mx[i] - mn[i]) * 0.5f; f->c[i] = (mx[i] + mn[i]) >> 1; s += d * d; } f->raio = (uint32_t)sqrtf(s) + 2;
    p = meios(f->t, p, o->npontos, o->meios, o->nmeios); uint16_t *nm = NULL; uint16_t nml[n ? o->nnormais + o->nmeiosn + 1 : 1] __attribute__((uninitialized));
    if (n) {        /* 4096 = 1 -> 5.6.5 com sinal, uma vez por normal */
        n = meios(f->t + o->npontos + o->nmeios, n, o->nnormais, o->meios + o->nmeios, o->nmeiosn); nm = nml;
        for (int k = 0; k < o->nnormais + o->nmeiosn; k++) nm[k] = n565(n[k].vx, n[k].vy, n[k].vz);
    }
    int base = !nm && f->mexeu >> f->q & 1; f->mexeu = (f->mexeu & ~(1 << f->q)) | (nm != NULL) << f->q;      /* esta copia guarda normais que nao sao as do arquivo? */
    escreve(o, f->v[f->q], p, nm, base);
}
void malha64_mistura(SVECTOR *s, const SVECTOR *a, const SVECTOR *b, int t, int n) { for (; n--; s++, a++, b++) { s->vx = a->vx + ((b->vx - a->vx) * t >> 12); s->vy = a->vy + ((b->vy - a->vy) * t >> 12); s->vz = a->vz + ((b->vz - a->vz) * t >> 12); } }
void malha64_mime(SVECTOR *s, const SVECTOR *base, const SVECTOR *const *dif, const long *peso, int nd, int n) {
    if (s != base) memcpy(s, base, n * sizeof *s);
    for (int i = 0; i < nd; i++) { int w = peso[i]; const SVECTOR *d = dif[i]; if (w) for (int k = 0; k < n; k++) { s[k].vx += d[k].vx * w >> 12; s[k].vy += d[k].vy * w >> 12; s[k].vz += d[k].vz * w >> 12; } }
}
static bool direta(const Malha64 *m, int obj, const M64Forma *f, const MATRIX *a, const MATRIX *camera) { int32_t t[3] = { a->t[0], a->t[1], a->t[2] }; if (s_nluz >= 0) poe_luz(camera ? camera->m : NULL); return desenha(m, obj, f, a->m, t); }
static bool do_gte(const Malha64 *m, int obj, const M64Forma *f) {
    MATRIX r, l, c; ReadRotMatrix(&r); ReadLightMatrix(&l); ReadColorMatrix(&c); int32_t t[3] = { r.t[0], r.t[1], r.t[2] };
    Luzes antes = s_l;        /* a luz de malha64_luz continua valendo para quem vier depois */
    luzes(l.m, c.m, (int32_t)l.t[0] >> 4, (int32_t)l.t[1] >> 4, (int32_t)l.t[2] >> 4); poe_luz(r.m); s_l = antes; return desenha(m, obj, f, r.m, t);      /* no PS1 a direcao da luz vem no espaco do objeto */
}
bool malha64_desenha(const Malha64 *m, int obj, const MATRIX *a, const MATRIX *camera) { return direta(m, obj, NULL, a, camera); }
bool malha64_desenha_gte(const Malha64 *m, int obj) { return do_gte(m, obj, NULL); }
bool malha64_desenha_forma(const M64Forma *f, const MATRIX *a, const MATRIX *camera) { return direta(f->m, f->obj, f, a, camera); }
bool malha64_desenha_forma_gte(const M64Forma *f) { return do_gte(f->m, f->obj, f); }
