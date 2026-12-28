/* Um "jogo" que so conhece a libgpu do PS1: dois ambientes, OT, troca de tela. A troca de cena com A; sozinha a cada 3 segundos. Antes, confere a memoria de video. */
#include <libdragon.h>
#include <string.h>
#include "psyq_gpu.h"
#include "tela64.h"
static u_long s_ot[2][256]; static int s_i;
static void poe(int b, void *p) { addPrim(&s_ot[b][255 - s_i], p); s_i++; }
#define POE(p) poe(b, p)
#include "cena.h"
static int bons, ruins; static void ve(bool ok, const char *o) { if (ok) bons++; else { ruins++; debugf("FALHOU: %s\n", o); } }
static void memoria(void) {
    static u_char a[64 * 32 * 2], c[64 * 32 * 2]; RECT r; for (int i = 0; i < sizeof a; i++) a[i] = i * 37 >> 3;
    setRECT(&r, 700, 300, 64, 32); LoadImage(&r, (u_long *)a); StoreImage(&r, (u_long *)c); ve(!memcmp(a, c, sizeof a), "LoadImage e StoreImage"); MoveImage(&r, 801, 333); r.x = 801; r.y = 333; memset(c, 0, sizeof c); StoreImage(&r, (u_long *)c); ve(!memcmp(a, c, sizeof a), "MoveImage");
    ClearImage(&r, 80, 160, 240); StoreImage(&r, (u_long *)c); ve(c[0] == ((10 | 20 << 5 | 30 << 10) & 255) && c[4095] == (10 | 20 << 5 | 30 << 10) >> 8, "ClearImage"); u_short v[4] = { 1, 2, 3, 0x1234 }; setRECT(&r, 700, 300, 4, 1); LoadImage16(&r, v); StoreImage(&r, (u_long *)c); ve(c[6] == 0x34 && c[7] == 0x12, "LoadImage16");
}
#ifdef FOTO
u_char foto[320 * 240 * 2];          /* o quadro mostrado, lido de volta: para comparar com o PS1 ponto a ponto */
#endif
int main(void) {
    debug_init_isviewer(); debug_init_usblog(); joypad_init(); ResetGraph(0); memoria(); texturas(); debugf("memoria de video: %d certos, %d errados\n", bons, ruins);
    DRAWENV de[2]; DISPENV di[2]; for (int i = 0; i < 2; i++) { SetDefDrawEnv(&de[i], 0, i * 256, 320, 240); SetDefDispEnv(&di[i], 0, (1 - i) * 256, 320, 240); de[i].isbg = 1; setRGB0(&de[i], 16, 24, 40); }
    int k = 0, t = 0, b = 0; uint32_t us = 0;
#ifdef FOTO
    k = FOTO;
#endif
    for (;;) {
        ClearOTagR(s_ot[b], 256); s_i = 0; int n = cena(k, b, de[b].clip.x, de[b].clip.y);
        DrawSync(0); VSync(0); PutDispEnv(&di[b]); us += tela64_info.us; PutDrawEnv(&de[b]); DrawOTag(&s_ot[b][255]); SetDispMask(1); b ^= 1;
#ifdef FOTO
        if (++t == 30) { VSync(0); PutDispEnv(&di[b]); RECT r = de[b ^ 1].clip; StoreImage(&r, (u_long *)foto); debugf("foto\n"); for (;;) {} }
        continue;
#endif
        joypad_poll(); if (++t == 60) debugf("cena %d: %d primitivas, %lu us por quadro\n", k, n, us / 60); if (t == 180 || joypad_get_buttons_pressed(JOYPAD_PORT_1).a) { k = (k + 1) % CENAS; t = 0; us = 0; }
    }
}
