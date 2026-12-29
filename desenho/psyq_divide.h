/* psyq_divide: DivideF3 ... DivideGT4 da libgte. Precisa dos modulos gte e desenho */
#ifndef PSYQ_DIVIDE_H
#define PSYQ_DIVIDE_H
#include "psyq_gte.h"
#include "psyq_gpu.h"
/* dividir poligono em pedacos (libgte): cada nivel corta cada lado ao meio. Os pedacos saem projetados, ja na lista; devolve a primitiva seguinte.
 * pih e piv: tamanho da tela; pedaco todo fora dela, ou de costas, nao entra */
typedef struct { SVECTOR v; u_char uv[2]; u_short pad; CVECTOR c; DVECTOR sxy; u_long sz; } RVECTOR; typedef struct { RVECTOR r01, r12, r20, *r0, *r1, *r2; u_long *rtn; } CRVECTOR3; typedef struct { RVECTOR r01, r02, r31, r32, rc, *r0, *r1, *r2, *r3; u_long *rtn; } CRVECTOR4;
typedef struct { u_long ndiv, pih, piv; u_short clut, tpage; CVECTOR rgbc; u_long *ot; RVECTOR r0, r1, r2; CRVECTOR3 cr[5]; } DIVPOLYGON3; typedef struct { u_long ndiv, pih, piv; u_short clut, tpage; CVECTOR rgbc; u_long *ot; RVECTOR r0, r1, r2, r3; CRVECTOR4 cr[5]; } DIVPOLYGON4;
u_long *DivideF3(SVECTOR *a, SVECTOR *b, SVECTOR *c, CVECTOR *k, POLY_F3 *s, u_long *ot, DIVPOLYGON3 *d), *DivideFT3(SVECTOR *a, SVECTOR *b, SVECTOR *c, u_long *ua, u_long *ub, u_long *uc, CVECTOR *k, POLY_FT3 *s, u_long *ot, DIVPOLYGON3 *d);
u_long *DivideG3(SVECTOR *a, SVECTOR *b, SVECTOR *c, CVECTOR *ka, CVECTOR *kb, CVECTOR *kc, POLY_G3 *s, u_long *ot, DIVPOLYGON3 *d), *DivideGT3(SVECTOR *a, SVECTOR *b, SVECTOR *c, u_long *ua, u_long *ub, u_long *uc, CVECTOR *ka, CVECTOR *kb, CVECTOR *kc, POLY_GT3 *s, u_long *ot, DIVPOLYGON3 *d);
u_long *DivideF4(SVECTOR *a, SVECTOR *b, SVECTOR *c, SVECTOR *e, CVECTOR *k, POLY_F4 *s, u_long *ot, DIVPOLYGON4 *d), *DivideFT4(SVECTOR *a, SVECTOR *b, SVECTOR *c, SVECTOR *e, u_long *ua, u_long *ub, u_long *uc, u_long *ue, CVECTOR *k, POLY_FT4 *s, u_long *ot, DIVPOLYGON4 *d);
u_long *DivideG4(SVECTOR *a, SVECTOR *b, SVECTOR *c, SVECTOR *e, CVECTOR *ka, CVECTOR *kb, CVECTOR *kc, CVECTOR *ke, POLY_G4 *s, u_long *ot, DIVPOLYGON4 *d), *DivideGT4(SVECTOR *a, SVECTOR *b, SVECTOR *c, SVECTOR *e, u_long *ua, u_long *ub, u_long *uc, u_long *ue, CVECTOR *ka, CVECTOR *kb, CVECTOR *kc, CVECTOR *ke, POLY_GT4 *s, u_long *ot, DIVPOLYGON4 *d);
/* os mesmos, com os cantos ja em d->r0, r1... */
u_long *RCpolyF3(void *s, DIVPOLYGON3 *d); u_long *RCpolyFT3(void *s, DIVPOLYGON3 *d); u_long *RCpolyG3(void *s, DIVPOLYGON3 *d); u_long *RCpolyGT3(void *s, DIVPOLYGON3 *d); u_long *RCpolyF4(void *s, DIVPOLYGON4 *d); u_long *RCpolyFT4(void *s, DIVPOLYGON4 *d); u_long *RCpolyG4(void *s, DIVPOLYGON4 *d); u_long *RCpolyGT4(void *s, DIVPOLYGON4 *d); 
#endif
