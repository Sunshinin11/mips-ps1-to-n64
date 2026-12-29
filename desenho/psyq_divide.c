/* psyq_divide: ver psyq_divide.h */
#include "psyq_divide.h"
typedef struct { SVECTOR v; DVECTOR s; u_char u, w; CVECTOR c; } P;
typedef struct { int tex, gour, code, larg, alt; u_short clut, tpage; char *o; u_long *ot; } Div;
static void poe(P *p, const SVECTOR *v, const u_long *u, const CVECTOR *c) { long d, f; p->v = *v; if (u) { const u_char *b = (const u_char *)u; p->u = b[0]; p->w = b[1]; } p->c = *c; RotTransPers(&p->v, (long *)&p->s, &d, &f); }
static void meio(P *o, const P *a, const P *b) {
    long d, f; o->v.vx = (a->v.vx + b->v.vx) >> 1; o->v.vy = (a->v.vy + b->v.vy) >> 1; o->v.vz = (a->v.vz + b->v.vz) >> 1; o->u = (a->u + b->u) >> 1; o->w = (a->w + b->w) >> 1;
    o->c.r = (a->c.r + b->c.r) >> 1; o->c.g = (a->c.g + b->c.g) >> 1; o->c.b = (a->c.b + b->c.b) >> 1; o->c.cd = a->c.cd; RotTransPers(&o->v, (long *)&o->s, &d, &f);
}
static void sai(Div *d, const P *const *p, int n) {
    int i, x0 = 9999, x1 = -9999, y0 = 9999, y1 = -9999, st = 4 + d->tex * 4 + d->gour * 4, tam = 4 + n * st + (d->gour ? 0 : 4);
    for (i = 0; i < n; i++) { int x = p[i]->s.vx, y = p[i]->s.vy; if (x < x0) x0 = x; if (x > x1) x1 = x; if (y < y0) y0 = y; if (y > y1) y1 = y; }
    if (x1 < 0 || y1 < 0 || x0 > d->larg || y0 > d->alt) return;
    if ((p[1]->s.vx - p[0]->s.vx) * (p[2]->s.vy - p[0]->s.vy) - (p[2]->s.vx - p[0]->s.vx) * (p[1]->s.vy - p[0]->s.vy) <= 0) return;
    char *o = d->o; *(CVECTOR *)(o + 4) = p[0]->c;
    for (i = 0; i < n; i++) {
        char *q = o + 8 + i * st; *(DVECTOR *)q = p[i]->s; if (d->tex) { q[4] = p[i]->u; q[5] = p[i]->w; *(u_short *)(q + 6) = i == 0 ? d->clut : i == 1 ? d->tpage : 0; }
        if (d->gour && i) *(CVECTOR *)(q - 4) = p[i]->c;
    }
    setcode(o, d->code); setlen(o, tam / 4 - 1); addPrim(d->ot, o); d->o += tam;
}
static void tri(Div *d, const P *a, const P *b, const P *c, int n) {
    P x, y, z; if (n <= 0) { const P *p[3]; p[0] = a; p[1] = b; p[2] = c; sai(d, p, 3); return; }
    meio(&x, a, b); meio(&y, b, c); meio(&z, c, a); tri(d, a, &x, &z, n - 1); tri(d, &x, b, &y, n - 1); tri(d, &z, &y, c, n - 1); tri(d, &x, &y, &z, n - 1);
}
static void qua(Div *d, const P *a, const P *b, const P *c, const P *e, int n) {
    P x, y, z, w, m; if (n <= 0) { const P *p[4]; p[0] = a; p[1] = b; p[2] = c; p[3] = e; sai(d, p, 4); return; }
    meio(&x, a, b); meio(&y, a, c); meio(&z, b, e); meio(&w, c, e); meio(&m, &y, &z); qua(d, a, &x, &y, &m, n - 1); qua(d, &x, b, &m, &z, n - 1); qua(d, &y, &m, c, &w, n - 1); qua(d, &m, &z, &w, e, n - 1);
}
#define ABRE(t, g, op) Div d = { t, g, op | (ka->cd & 3), dv->pih, dv->piv, dv->clut, dv->tpage, (char *)s, ot }; P p[4];
#define TRES(ua, ub, uc) poe(&p[0], a, ua, ka); poe(&p[1], b, ub, kb); poe(&p[2], c, uc, kc);
#define FIM3 tri(&d, &p[0], &p[1], &p[2], dv->ndiv); return (u_long *)d.o;
#define FIM4(ue) poe(&p[3], e, ue, ke); qua(&d, &p[0], &p[1], &p[2], &p[3], dv->ndiv); return (u_long *)d.o;
#define SEM ((u_long *)0)
u_long *DivideF3(SVECTOR *a, SVECTOR *b, SVECTOR *c, CVECTOR *ka, POLY_F3 *s, u_long *ot, DIVPOLYGON3 *dv) { CVECTOR *kb = ka, *kc = ka; ABRE(0, 0, 0x20) TRES(SEM, SEM, SEM) FIM3 }
u_long *DivideFT3(SVECTOR *a, SVECTOR *b, SVECTOR *c, u_long *ua, u_long *ub, u_long *uc, CVECTOR *ka, POLY_FT3 *s, u_long *ot, DIVPOLYGON3 *dv) { CVECTOR *kb = ka, *kc = ka; ABRE(1, 0, 0x24) TRES(ua, ub, uc) FIM3 }
u_long *DivideG3(SVECTOR *a, SVECTOR *b, SVECTOR *c, CVECTOR *ka, CVECTOR *kb, CVECTOR *kc, POLY_G3 *s, u_long *ot, DIVPOLYGON3 *dv) { ABRE(0, 1, 0x30) TRES(SEM, SEM, SEM) FIM3 }
u_long *DivideGT3(SVECTOR *a, SVECTOR *b, SVECTOR *c, u_long *ua, u_long *ub, u_long *uc, CVECTOR *ka, CVECTOR *kb, CVECTOR *kc, POLY_GT3 *s, u_long *ot, DIVPOLYGON3 *dv) { ABRE(1, 1, 0x34) TRES(ua, ub, uc) FIM3 }
u_long *DivideF4(SVECTOR *a, SVECTOR *b, SVECTOR *c, SVECTOR *e, CVECTOR *ka, POLY_F4 *s, u_long *ot, DIVPOLYGON4 *dv) { CVECTOR *kb = ka, *kc = ka, *ke = ka; ABRE(0, 0, 0x28) TRES(SEM, SEM, SEM) FIM4(SEM) }
u_long *DivideFT4(SVECTOR *a, SVECTOR *b, SVECTOR *c, SVECTOR *e, u_long *ua, u_long *ub, u_long *uc, u_long *ue, CVECTOR *ka, POLY_FT4 *s, u_long *ot, DIVPOLYGON4 *dv) { CVECTOR *kb = ka, *kc = ka, *ke = ka; ABRE(1, 0, 0x2C) TRES(ua, ub, uc) FIM4(ue) }
u_long *DivideG4(SVECTOR *a, SVECTOR *b, SVECTOR *c, SVECTOR *e, CVECTOR *ka, CVECTOR *kb, CVECTOR *kc, CVECTOR *ke, POLY_G4 *s, u_long *ot, DIVPOLYGON4 *dv) { ABRE(0, 1, 0x38) TRES(SEM, SEM, SEM) FIM4(SEM) }
u_long *DivideGT4(SVECTOR *a, SVECTOR *b, SVECTOR *c, SVECTOR *e, u_long *ua, u_long *ub, u_long *uc, u_long *ue, CVECTOR *ka, CVECTOR *kb, CVECTOR *kc, CVECTOR *ke, POLY_GT4 *s, u_long *ot, DIVPOLYGON4 *dv) { ABRE(1, 1, 0x3C) TRES(ua, ub, uc) FIM4(ue) }
u_long *RCpolyF3(void *s, DIVPOLYGON3 *d) { return DivideF3(&d->r0.v, &d->r1.v, &d->r2.v, &d->rgbc, s, d->ot, d); }
u_long *RCpolyFT3(void *s, DIVPOLYGON3 *d) { return DivideFT3(&d->r0.v, &d->r1.v, &d->r2.v, (u_long *)d->r0.uv, (u_long *)d->r1.uv, (u_long *)d->r2.uv, &d->rgbc, s, d->ot, d); }
u_long *RCpolyG3(void *s, DIVPOLYGON3 *d) { return DivideG3(&d->r0.v, &d->r1.v, &d->r2.v, &d->r0.c, &d->r1.c, &d->r2.c, s, d->ot, d); }
u_long *RCpolyGT3(void *s, DIVPOLYGON3 *d) { return DivideGT3(&d->r0.v, &d->r1.v, &d->r2.v, (u_long *)d->r0.uv, (u_long *)d->r1.uv, (u_long *)d->r2.uv, &d->r0.c, &d->r1.c, &d->r2.c, s, d->ot, d); }
u_long *RCpolyF4(void *s, DIVPOLYGON4 *d) { return DivideF4(&d->r0.v, &d->r1.v, &d->r2.v, &d->r3.v, &d->rgbc, s, d->ot, d); }
u_long *RCpolyFT4(void *s, DIVPOLYGON4 *d) { return DivideFT4(&d->r0.v, &d->r1.v, &d->r2.v, &d->r3.v, (u_long *)d->r0.uv, (u_long *)d->r1.uv, (u_long *)d->r2.uv, (u_long *)d->r3.uv, &d->rgbc, s, d->ot, d); }
u_long *RCpolyG4(void *s, DIVPOLYGON4 *d) { return DivideG4(&d->r0.v, &d->r1.v, &d->r2.v, &d->r3.v, &d->r0.c, &d->r1.c, &d->r2.c, &d->r3.c, s, d->ot, d); }
u_long *RCpolyGT4(void *s, DIVPOLYGON4 *d) { return DivideGT4(&d->r0.v, &d->r1.v, &d->r2.v, &d->r3.v, (u_long *)d->r0.uv, (u_long *)d->r1.uv, (u_long *)d->r2.uv, (u_long *)d->r3.uv, &d->r0.c, &d->r1.c, &d->r2.c, &d->r3.c, s, d->ot, d); }
