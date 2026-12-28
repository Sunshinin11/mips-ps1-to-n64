/* malha64: ver malha64.h e o README */
#include <malloc.h>
#include <math.h>
#include <string.h>
#include "malha64.h"
typedef struct { uint16_t n, r_; int16_t *i; } Tira;
typedef struct { uint16_t nv, nt; T3DVertPacked *v; Tira *t; } Leva;
typedef struct M64Grupo { int16_t tex; uint8_t modo, abr; uint16_t nl, r_; Leva *l; } M64Grupo;          /* modo: 1 luz, 2 dupla face, 4 semitransparente */
typedef struct M64Tex { uint16_t w, h; uint8_t fmt, r_; uint16_t linha; void *d; uint16_t *pal; } M64Tex;
struct Malha64Info malha64_info;
static T3DViewport s_vp; static T3DMat4FP *s_mat; static int s_nmat, s_pos, s_q; static float s_esc = 1, s_perto, s_longe, s_fx, s_fy, s_kx, s_ky; static M64Camera s_cam; static uint8_t s_amb[3];
static struct { float d[3]; uint8_t c[4]; } s_luz[3]; static int s_nluz;
#define QUADROS 3

void malha64_init(int n) { t3d_init((T3DInitParams){}); s_nmat = n; s_mat = malloc_uncached(sizeof(T3DMat4FP) * n * QUADROS); s_vp = t3d_viewport_create_buffered(QUADROS); }

/* ---------------------------------------------------------------- arquivo */
static void grava_grupo(const Malha64 *m, const M64Grupo *g, int *ult, int *modo) {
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
    for (int i = 0; i < g->nl; i++) { const Leva *l = &g->l[i]; t3d_vert_load(l->v, 0, l->nv); for (int k = 0; k < l->nt; k++) t3d_tri_draw_strip(l->t[k].i, l->t[k].n); t3d_tri_sync(); }
}
Malha64 *malha64_abre(const char *nome) {
    int tam; Malha64 *m = asset_load(nome, &tam); uint8_t *b = (uint8_t *)m; assertf(!memcmp(m->id, "M641", 4), "%s nao e um .m64", nome);
    #define PT(p) ((p) = (void *)(b + (uint32_t)(p)))
    PT(m->o); PT(m->t); for (int i = 0; i < m->ntex; i++) { PT(m->t[i].d); if (m->t[i].pal) PT(m->t[i].pal); }
    for (int i = 0; i < m->nobj; i++) { PT(m->o[i].g); for (int j = 0; j < m->o[i].ngrupos; j++) { M64Grupo *g = &m->o[i].g[j]; PT(g->l); for (int k = 0; k < g->nl; k++) { Leva *l = &g->l[k]; PT(l->v); PT(l->t); for (int n = 0; n < l->nt; n++) { PT(l->t[n].i); t3d_indexbuffer_convert(l->t[n].i, l->t[n].n); } } } }
    data_cache_hit_writeback(b, tam);
    for (int i = 0; i < m->nobj; i++) { M64Obj *o = &m->o[i]; rspq_block_begin(); int ult = -1, modo = -1; for (int j = 0; j < o->ngrupos; j++) grava_grupo(m, &o->g[j], &ult, &modo); o->b = rspq_block_end(); }
    return m;
}
void malha64_fecha(Malha64 *m) { for (int i = 0; i < m->nobj; i++) rspq_block_free(m->o[i].b); free(m); }

/* ---------------------------------------------------------------- quadro */
static bool s_neb;
void malha64_comeca(const M64Camera *c) {
    s_cam = *c; s_q = (s_q + 1) % QUADROS; s_pos = 0; malha64_info = (struct Malha64Info){ 0 };
    s_esc = c->longe > 8192 ? 8192 / c->longe : 1; float n = s_perto = c->perto * s_esc, f = s_longe = c->longe * s_esc;     /* a matriz do RSP tem 16 bits de inteiro */
    s_vp.offset[0] = s_vp.offset[1] = 0; s_vp.size[0] = c->w; s_vp.size[1] = c->h; T3DMat4 p; memset(&p, 0, sizeof p);
    /* x na tela = ox + x * dist / z, como no GTE; o y do PS1 cresce para baixo */
    p.m[0][0] = s_fx = 2.0f * c->dist / c->w; p.m[1][1] = -(s_fy = 2.0f * c->dist / c->h); p.m[2][0] = s_kx = 2.0f * c->ox / c->w - 1; p.m[2][1] = -(s_ky = 2.0f * c->oy / c->h - 1); p.m[2][2] = (f + n) / (f - n); p.m[2][3] = 1; p.m[3][2] = -2 * f * n / (f - n);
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
        const float *d = s_luz[i].d; T3DVec3 v = {{ d[0], d[1], d[2] }}; if (g) for (int k = 0; k < 3; k++) v.v[k] = g[k][0] * d[0] + g[k][1] * d[1] + g[k][2] * d[2];
        t3d_light_set_directional(i, s_luz[i].c, &v);
    }
    t3d_light_set_count(s_nluz);
}
static bool desenha(const Malha64 *m, int obj, const short r[3][3], const int32_t t[3]) {
    const M64Obj *o = &m->o[obj]; malha64_info.objetos++; float k = s_esc / 4096, c[3], raio = 0;
    for (int i = 0; i < 3; i++) c[i] = (r[i][0] * o->c[0] + r[i][1] * o->c[1] + r[i][2] * o->c[2]) * k + t[i] * s_esc;
    for (int j = 0; j < 3; j++) { float q = 0; for (int i = 0; i < 3; i++) q += (float)r[i][j] * r[i][j]; if (q > raio) raio = q; } raio = sqrtf(raio) * k * o->raio;      /* a matriz pode ter escala */
    /* esfera contra os seis lados do que a camera ve */
    float z = c[2], x = c[0] * s_fx + s_kx * z, y = c[1] * s_fy + s_ky * z;
    if (z + raio < s_perto || z - raio > s_longe || x - z > raio * sqrtf(s_fx * s_fx + (s_kx - 1) * (s_kx - 1)) || -x - z > raio * sqrtf(s_fx * s_fx + (s_kx + 1) * (s_kx + 1)) || y - z > raio * sqrtf(s_fy * s_fy + (s_ky - 1) * (s_ky - 1)) || -y - z > raio * sqrtf(s_fy * s_fy + (s_ky + 1) * (s_ky + 1))) { malha64_info.fora++; return false; }
    assertf(s_pos < s_nmat, "malha64: mais de %d objetos num quadro", s_nmat); T3DMat4FP *f = &s_mat[s_q * s_nmat + s_pos++]; T3DMat4 a; float e = k / (1 << o->casas);
    for (int j = 0; j < 3; j++) { for (int i = 0; i < 3; i++) a.m[j][i] = r[i][j] * e; a.m[j][3] = 0; } for (int i = 0; i < 3; i++) a.m[3][i] = t[i] * s_esc; a.m[3][3] = 1;
    t3d_mat4_to_fixed_3x4(f, &a); t3d_matrix_set(f, false); if (s_neb) { t3d_fog_set_enabled(true); rdpq_mode_fog(RDPQ_FOG_STANDARD); }     /* a parte transparente do objeto anterior desligou */
    rspq_block_run(o->b); malha64_info.triangulos += o->ntri; return true;
}
bool malha64_desenha(const Malha64 *m, int obj, const MATRIX *a, const MATRIX *camera) { int32_t t[3] = { a->t[0], a->t[1], a->t[2] }; if (s_nluz >= 0) poe_luz(camera ? camera->m : NULL); return desenha(m, obj, a->m, t); }
bool malha64_desenha_gte(const Malha64 *m, int obj) {
    MATRIX r, l, c; ReadRotMatrix(&r); ReadLightMatrix(&l); ReadColorMatrix(&c); int32_t t[3] = { r.t[0], r.t[1], r.t[2] };
    luzes(l.m, c.m, (int32_t)l.t[0] >> 4, (int32_t)l.t[1] >> 4, (int32_t)l.t[2] >> 4); poe_luz(r.m); return desenha(m, obj, r.m, t);      /* no PS1 a direcao da luz vem no espaco do objeto */
}
