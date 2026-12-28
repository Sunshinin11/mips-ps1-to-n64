/* cenas de teste: so chamadas da libgpu, como um jogo de PS1 faria. Texturas inventadas aqui. O mesmo arquivo compila no computador, para comparar com um
 * rasterizador do PS1. O jogo de teste define POE(p): poe a primitiva na lista. */
static u_char s_disco[256 * 256 * 2];                                       /* dados "do disco": byte menor primeiro */
static void d16(int i, int v) { s_disco[i * 2] = v; s_disco[i * 2 + 1] = v >> 8; }
#define COR(r, g, b) ((r) | (g) << 5 | (b) << 10)
#define TELA_X 0
static void texturas(void) {
    RECT r;
    for (int y = 0; y < 256; y++) for (int x = 0; x < 256; x += 2) {              /* pagina de 4 bits em (640,0): bola, xadrez, listras e um degrade */
        int c[2]; for (int k = 0; k < 2; k++) { int X = x + k, a = X & 63, b = y & 63, d = (a - 32) * (a - 32) + (b - 32) * (b - 32), t = (X >> 6 & 1) | (y >> 6 & 1) << 1; c[k] = t == 0 ? (d < 900 ? 1 + d * 14 / 900 : 0) : t == 1 ? ((a ^ b) & 8 ? 3 : 12) : t == 2 ? (a + b) >> 3 & 15 : a >> 2; }
        s_disco[y * 128 + x / 2] = c[0] | c[1] << 4;
    }
    setRECT(&r, 640, 0, 64, 256); LoadImage(&r, (u_long *)s_disco);
    for (int y = 0; y < 256; y++) for (int x = 0; x < 256; x++) { int d = (x - 128) * (x - 128) + (y - 128) * (y - 128); s_disco[y * 256 + x] = d < 128 * 128 ? 1 + ((d >> 6) + ((x ^ y) & 16 ? 40 : 0)) % 255 : 0; }
    setRECT(&r, 704, 0, 128, 256); LoadImage(&r, (u_long *)s_disco);                /* pagina de 8 bits */
    for (int y = 0; y < 64; y++) for (int x = 0; x < 64; x++) d16(y * 64 + x, (x - 32) * (x - 32) + (y - 32) * (y - 32) > 1000 ? 0 : COR(x / 2, y / 2, 31 - x / 2) | (x > 32 ? 0x8000 : 0));
    setRECT(&r, 832, 0, 64, 64); LoadImage(&r, (u_long *)s_disco);                  /* 16 bits */
    for (int p = 0; p < 4; p++) for (int i = 0; i < 16; i++) d16(p * 16 + i, i == 0 ? 0 : (p == 0 ? COR(31 - i, 31 - i, 8 + i) : p == 1 ? COR(i * 2, 4, 31 - i * 2) : p == 2 ? COR(i, i * 2, i) | 0x8000 : COR(31, i * 2, 0) | (i & 1 ? 0x8000 : 0)));
    setRECT(&r, 640, 480, 64, 1); LoadImage(&r, (u_long *)s_disco);
    for (int i = 0; i < 256; i++) d16(i, i ? COR(i >> 3, 31 - (i >> 3), (i * 3 >> 3) & 31) : 0);
    setRECT(&r, 640, 481, 256, 1); LoadImage(&r, (u_long *)s_disco);
}
#define CL(n) getClut(640 + (n) * 16, 480)
#define CL8 getClut(640, 481)
#define TP4(abr) getTPage(0, abr, 640, 0)
#define TP8(abr) getTPage(1, abr, 704, 0)
#define TP16(abr) getTPage(2, abr, 832, 0)
#define MAXP 160
static union { POLY_FT4 ft4; POLY_FT3 ft3; POLY_F4 f4; POLY_F3 f3; POLY_G4 g4; POLY_G3 g3; POLY_GT4 gt4; POLY_GT3 gt3; SPRT s; SPRT_8 s8; SPRT_16 s16; TILE t; TILE_16 t16; TILE_8 t8; TILE_1 t1; LINE_F2 l2; LINE_G2 lg2; LINE_F3 l3; LINE_G4 lg4; DR_MODE m; DR_AREA a; DR_OFFSET o; DR_TWIN w; DR_MOVE mv; DR_TPAGE tp; } s_p[2][MAXP] __attribute__((aligned(8)));
#define NOVA (&s_p[b][n++])
#define PAG(tpg) do { DR_TPAGE *q = &NOVA->tp; SetDrawTPage(q, 0, 0, tpg); POE(q); } while (0)
/* b: qual dos dois conjuntos de primitivas; tela: canto da area de desenho */
static int cena(int k, int b, int tx, int ty) {
    int n = 0;
    if (k == 0) {                                                                   /* figuras e retangulos */
        PAG(TP4(0));
        for (int i = 0; i < 4; i++) { SPRT *s = &NOVA->s; setSprt(s); setXY0(s, 8 + i * 70, 8); setUV0(s, i & 1 ? 64 : 0, i & 2 ? 64 : 0); setWH(s, 64, 64); s->clut = CL(i); setRGB0(s, 128, 128, 128); POE(s); }
        for (int i = 0; i < 4; i++) { SPRT *s = &NOVA->s; setSprt(s); setXY0(s, 8 + i * 50, 80); setUV0(s, 3 + i * 5, 7); setWH(s, 45 - i * 3, 30); s->clut = CL(0); setRGB0(s, 255 - i * 60, 60 + i * 60, 128); POE(s); }
        for (int i = 0; i < 8; i++) { SPRT_16 *s = &NOVA->s16; setSprt16(s); setXY0(s, 220 + (i & 3) * 20, 80 + (i >> 2) * 20); setUV0(s, i * 16, 64); s->clut = CL(i & 3); setShadeTex(s, 1); POE(s); SPRT_8 *e = &NOVA->s8; setSprt8(e); setXY0(e, 300, 80 + i * 9); setUV0(e, i * 8, 0); e->clut = CL(1); setRGB0(e, 128, 128, 128); POE(e); }
        PAG(TP8(0)); { SPRT *s = &NOVA->s; setSprt(s); setXY0(s, 8, 120); setUV0(s, 64, 64); setWH(s, 100, 100); s->clut = CL8; setRGB0(s, 128, 128, 128); POE(s); }
        PAG(TP16(0)); { SPRT *s = &NOVA->s; setSprt(s); setXY0(s, 116, 130); setUV0(s, 0, 0); setWH(s, 64, 64); setRGB0(s, 128, 128, 128); POE(s); }
        for (int i = 0; i < 6; i++) { TILE *t = &NOVA->t; setTile(t); setXY0(t, 190 + i * 20, 130 + i * 6); setWH(t, 30, 24); setRGB0(t, i * 40, 200 - i * 30, 80 + i * 20); POE(t); }
        { TILE_16 *t = &NOVA->t16; setTile16(t); setXY0(t, 200, 200); setRGB0(t, 255, 255, 0); POE(t); TILE_8 *u = &NOVA->t8; setTile8(u); setXY0(u, 230, 204); setRGB0(u, 0, 255, 255); POE(u); TILE_1 *v = &NOVA->t1; setTile1(v); setXY0(v, 250, 208); setRGB0(v, 255, 255, 255); POE(v); }
    } else if (k == 1) {                                                            /* poligonos */
        { POLY_F3 *p = &NOVA->f3; setPolyF3(p); setXY3(p, 10, 10, 70, 30, 30, 70); setRGB0(p, 200, 40, 40); POE(p); } { POLY_G3 *p = &NOVA->g3; setPolyG3(p); setXY3(p, 80, 10, 140, 40, 90, 75); setRGB0(p, 255, 0, 0); setRGB1(p, 0, 255, 0); setRGB2(p, 0, 0, 255); POE(p); }
        { POLY_F4 *p = &NOVA->f4; setPolyF4(p); setXY4(p, 150, 20, 210, 10, 160, 70, 220, 60); setRGB0(p, 40, 90, 200); POE(p); } { POLY_G4 *p = &NOVA->g4; setPolyG4(p); setXYWH(p, 230, 10, 80, 60); setRGB0(p, 255, 0, 0); setRGB1(p, 255, 255, 0); setRGB2(p, 0, 0, 255); setRGB3(p, 0, 255, 255); POE(p); }
        { POLY_FT4 *p = &NOVA->ft4; setPolyFT4(p); setXYWH(p, 10, 80, 64, 64); setUVWH(p, 0, 0, 64, 64); setRGB0(p, 128, 128, 128); p->tpage = TP4(0); p->clut = CL(0); POE(p); } { POLY_FT4 *p = &NOVA->ft4; setPolyFT4(p); setXYWH(p, 80, 80, 40, 60); setUV4(p, 63, 64, 0, 64, 63, 127, 0, 127); setRGB0(p, 128, 128, 128); p->tpage = TP4(0); p->clut = CL(1); POE(p); }
        { POLY_FT4 *p = &NOVA->ft4; setPolyFT4(p); setXY4(p, 160, 80, 215, 95, 140, 135, 200, 150); setUVWH(p, 64, 0, 63, 63); setRGB0(p, 128, 128, 128); p->tpage = TP4(0); p->clut = CL(3); POE(p); } { POLY_FT3 *p = &NOVA->ft3; setPolyFT3(p); setXY3(p, 225, 80, 310, 90, 240, 150); setUV3(p, 0, 0, 255, 0, 0, 255); setRGB0(p, 128, 128, 128); p->tpage = TP8(0); p->clut = CL8; POE(p); }
        { POLY_GT4 *p = &NOVA->gt4; setPolyGT4(p); setXY4(p, 10, 160, 100, 150, 20, 230, 110, 225); setUVWH(p, 64, 64, 127, 127); setRGB0(p, 128, 128, 128); setRGB1(p, 255, 40, 40); setRGB2(p, 20, 20, 20); setRGB3(p, 40, 255, 40); p->tpage = TP8(0); p->clut = CL8; POE(p); } { POLY_GT3 *p = &NOVA->gt3; setPolyGT3(p); setXY3(p, 120, 160, 200, 170, 130, 230); setUV3(p, 0, 0, 63, 0, 0, 63); setRGB0(p, 255, 255, 255); setRGB1(p, 30, 30, 30); setRGB2(p, 128, 30, 128); p->tpage = TP4(0); p->clut = CL(2); POE(p); }
        for (int i = 0; i < 6; i++) { LINE_F2 *l = &NOVA->l2; setLineF2(l); setXY2(l, 210, 160, 210 + i * 18, 230 - i * 14); setRGB0(l, 255, i * 50, 0); POE(l); } { LINE_G4 *l = &NOVA->lg4; setLineG4(l); setXY4(l, 215, 235, 250, 200, 280, 234, 312, 160); setRGB0(l, 255, 0, 0); setRGB1(l, 0, 255, 0); setRGB2(l, 0, 0, 255); setRGB3(l, 255, 255, 255); POE(l); }
    } else if (k == 2) {                                                            /* transparencias: os quatro modos, sobre um fundo colorido */
        for (int i = 0; i < 8; i++) { TILE *t = &NOVA->t; setTile(t); setXY0(t, i * 40, 0); setWH(t, 40, 240); setRGB0(t, i & 1 ? 200 : 40, i & 2 ? 180 : 30, i & 4 ? 220 : 60); POE(t); }
        for (int a = 0; a < 4; a++) {
            int y = 4 + a * 58; PAG(TP4(a)); { TILE *t = &NOVA->t; setTile(t); setSemiTrans(t, 1); setXY0(t, 10, y); setWH(t, 60, 50); setRGB0(t, 100, 60, 20); POE(t); } { SPRT *s = &NOVA->s; setSprt(s); setSemiTrans(s, 1); setXY0(s, 80, y); setUV0(s, 0, 0); setWH(s, 64, 54); s->clut = CL(2); setRGB0(s, 128, 128, 128); POE(s); } { SPRT *s = &NOVA->s; setSprt(s); setSemiTrans(s, 1); setXY0(s, 150, y); setUV0(s, 64, 0); setWH(s, 60, 54); s->clut = CL(3); setRGB0(s, 128, 128, 128); POE(s); }
            { POLY_G4 *p = &NOVA->g4; setPolyG4(p); setSemiTrans(p, 1); setXY4(p, 220, y, 300, y + 6, 225, y + 48, 310, y + 52); setRGB0(p, 120, 0, 0); setRGB1(p, 0, 120, 0); setRGB2(p, 0, 0, 120); setRGB3(p, 10, 10, 10); POE(p); }
        }
    } else if (k == 3) {                                                            /* estado: recorte, deslocamento, janela de textura, desenho fora da tela e copia */
        RECT r; DR_AREA *a; DR_OFFSET *o; DR_TWIN *w; u_short of[2];
        a = &NOVA->a; setRECT(&r, tx + 20, ty + 20, 80, 60); SetDrawArea(a, &r); POE(a); { TILE *t = &NOVA->t; setTile(t); setXY0(t, 0, 0); setWH(t, 320, 240); setRGB0(t, 90, 30, 90); POE(t); } { POLY_F3 *p = &NOVA->f3; setPolyF3(p); setXY3(p, 0, 0, 130, 40, 40, 110); setRGB0(p, 200, 200, 40); POE(p); }
        a = &NOVA->a; setRECT(&r, tx, ty, 320, 240); SetDrawArea(a, &r); POE(a); o = &NOVA->o; of[0] = tx + 120; of[1] = ty + 20; SetDrawOffset(o, of); POE(o); PAG(TP4(0)); { SPRT *s = &NOVA->s; setSprt(s); setXY0(s, 0, 0); setUV0(s, 0, 0); setWH(s, 64, 64); s->clut = CL(0); setRGB0(s, 128, 128, 128); POE(s); } o = &NOVA->o; of[0] = tx; of[1] = ty; SetDrawOffset(o, of); POE(o);
        w = &NOVA->w; setRECT(&r, 64, 0, 32, 32); SetTexWindow(w, &r); POE(w); { POLY_FT4 *p = &NOVA->ft4; setPolyFT4(p); setXYWH(p, 200, 20, 100, 80); setUVWH(p, 0, 0, 100, 80); setRGB0(p, 128, 128, 128); p->tpage = TP4(0); p->clut = CL(1); POE(p); } w = &NOVA->w; setRECT(&r, 0, 0, 0, 0); SetTexWindow(w, &r); POE(w);
        /* pinta fora da tela, em (896,256), e usa como textura de 16 bits */
        a = &NOVA->a; setRECT(&r, 896, 256, 64, 64); SetDrawArea(a, &r); POE(a); o = &NOVA->o; of[0] = 896; of[1] = 256; SetDrawOffset(o, of); POE(o); { POLY_G4 *p = &NOVA->g4; setPolyG4(p); setXYWH(p, 0, 0, 64, 64); setRGB0(p, 255, 0, 0); setRGB1(p, 0, 255, 0); setRGB2(p, 0, 0, 255); setRGB3(p, 255, 255, 255); POE(p); } { TILE *t = &NOVA->t; setTile(t); setXY0(t, 20, 20); setWH(t, 20, 20); setRGB0(t, 40, 40, 40); POE(t); }
        a = &NOVA->a; setRECT(&r, tx, ty, 320, 240); SetDrawArea(a, &r); POE(a); o = &NOVA->o; of[0] = tx; of[1] = ty; SetDrawOffset(o, of); POE(o); { POLY_FT4 *p = &NOVA->ft4; setPolyFT4(p); setXY4(p, 20, 110, 110, 100, 30, 200, 120, 190); setUVWH(p, 0, 0, 63, 63); setRGB0(p, 128, 128, 128); p->tpage = getTPage(2, 0, 896, 256); p->clut = 0; POE(p); }
        /* copia um pedaco da tela para a memoria de video e desenha de volta, ampliado */
        { DR_MOVE *m = &NOVA->mv; setRECT(&r, tx + 120, ty + 20, 64, 64); SetDrawMove(m, &r, 960, 256); POE(m); } { POLY_FT4 *p = &NOVA->ft4; setPolyFT4(p); setXYWH(p, 150, 110, 128, 128); setUVWH(p, 0, 0, 64, 64); setRGB0(p, 128, 128, 128); p->tpage = getTPage(2, 0, 960, 256); p->clut = 0; POE(p); }
    }
    return n;
}
#define CENAS 4
