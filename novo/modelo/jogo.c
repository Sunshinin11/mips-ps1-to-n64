/* Um comeco de jogo escrito so com os nomes do PS1: tela dupla, lista de primitivas, controle e uma conta 3D. Troque pelo codigo decompilado do seu jogo
 * (renomeie o main dele para jogo_main) e apague este arquivo. */
#include <sys/types.h>
#include <libgte.h>
#include <libgpu.h>
#include <libetc.h>
#include <libpad.h>
#define OT 256
typedef struct { DRAWENV draw; DISPENV disp; u_long ot[OT]; POLY_G4 face[6]; TILE cursor; } QUADRO;
static QUADRO q[2]; static u_char pad[2][34]; void port_quadro(void);
static SVECTOR v[8] = { { -100, -100, -100 }, { 100, -100, -100 }, { -100, 100, -100 }, { 100, 100, -100 }, { -100, -100, 100 }, { 100, -100, 100 }, { -100, 100, 100 }, { 100, 100, 100 } };
static const int f[6][4] = { { 0, 1, 2, 3 }, { 5, 4, 7, 6 }, { 4, 0, 6, 2 }, { 1, 5, 3, 7 }, { 4, 5, 0, 1 }, { 2, 3, 6, 7 } };
int jogo_main(void) {
    int b = 0, i, x = 160, y = 200; SVECTOR ang = { 0, 0, 0 }; VECTOR t = { 0, 0, 600 }; MATRIX m; long p, fl, z;
    ResetGraph(0); InitGeom(); SetGeomOffset(160, 110); SetGeomScreen(320); FntLoad(960, 256); FntOpen(16, 16, 288, 32, 0, 128); PadInitDirect(pad[0], pad[1]); PadStartCom();
    for (i = 0; i < 2; i++) { SetDefDrawEnv(&q[i].draw, 0, i * 240, 320, 240); SetDefDispEnv(&q[i].disp, 0, (1 - i) * 240, 320, 240); q[i].draw.isbg = 1; setRGB0(&q[i].draw, 20, 30, 60); }
    SetDispMask(1);
    for (;;) {
        QUADRO *d = &q[b]; u_short bt; port_quadro();
        bt = pad[0][0] ? 0 : ~(pad[0][2] << 8 | pad[0][3]);
        if (bt & PADLleft) x -= 3; if (bt & PADLright) x += 3; if (bt & PADLup) y -= 3; if (bt & PADLdown) y += 3;
        ClearOTagR(d->ot, OT); ang.vx += 16; ang.vy += 24; RotMatrix(&ang, &m); TransMatrix(&m, &t); SetRotMatrix(&m); SetTransMatrix(&m);
        for (i = 0; i < 6; i++) {
            POLY_G4 *g = &d->face[i]; setPolyG4(g);
            if (RotAverageNclip4(&v[f[i][0]], &v[f[i][1]], &v[f[i][2]], &v[f[i][3]], (long *)&g->x0, (long *)&g->x1, (long *)&g->x2, (long *)&g->x3, &p, &z, &fl) <= 0) continue;
            setRGB0(g, 255, i * 40, 60); setRGB1(g, 200, i * 40, 120); setRGB2(g, 120, 60, i * 40); setRGB3(g, 60, 120, 255); addPrim(&d->ot[z & (OT - 1)], g);
        }
        setTile(&d->cursor); setXY0(&d->cursor, x, y); setWH(&d->cursor, 8, 8); setRGB0(&d->cursor, bt & PADRdown ? 255 : 90, 220, 90); addPrim(&d->ot[0], &d->cursor);
        FntPrint("CONTROLE %04X\nANGULO %d %d", bt, ang.vx & 4095, ang.vy & 4095);
        DrawSync(0); VSync(0); PutDispEnv(&d->disp); PutDrawEnv(&d->draw); DrawOTag(&d->ot[OT - 1]); FntFlush(-1); b ^= 1;
    }
}
