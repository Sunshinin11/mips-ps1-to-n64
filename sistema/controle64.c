#include <libdragon.h>
#include <string.h>
#include "controle64.h"
#define FOLGA 38                        /* da alavanca ate contar como direcional */
const CtlMapa ctl_padrao = { .a = PS_CRU, .b = PS_QUA, .c_baixo = PS_CIR, .c_esq = PS_TRI, .c_cima = PS_SEL, .c_dir = PS_L2, .l = PS_L1, .r = PS_R1, .z = PS_R2, .start = PS_START };
static CtlMapa M[4]; static uint32_t s_fim[4]; static bool s_vib[4], s_quer[4];
void ctl_init(void) { joypad_init(); for (int i = 0; i < 4; i++) if (!M[i].start) M[i] = ctl_padrao; }
void ctl_mapa(int p, const CtlMapa *m) { if (p >= 0 && p < 4) M[p] = m ? *m : ctl_padrao; }
void ctl_passo(void) {
    joypad_poll();
    for (int i = 0; i < 4; i++) {
        if (s_quer[i] && (int32_t)(get_ticks_ms() - s_fim[i]) >= 0) s_quer[i] = false;
        if (s_quer[i] == s_vib[i]) continue;                /* so fala com o acessorio quando o estado muda */
        s_vib[i] = s_quer[i]; if (joypad_get_rumble_supported(i)) joypad_set_rumble_active(i, s_vib[i]);
    }
}
void ctl_vibra(int p, int ms) { if (p < 0 || p > 3) return; s_quer[p] = ms > 0; s_fim[p] = get_ticks_ms() + (ms > 0 ? ms : 0); }
bool ctl_ligado(int p) { return p >= 0 && p < 4 && joypad_is_connected(p); }
uint16_t ctl_botoes(int p) {
    if (!ctl_ligado(p)) return 0;
    joypad_inputs_t in = joypad_get_inputs(p); const CtlMapa *m = &M[p]; int f = m->analogico ? 999 : FOLGA; uint32_t b = 0;
    if (in.btn.d_up || in.stick_y > f) b |= PS_CIMA;
    if (in.btn.d_down || in.stick_y < -f) b |= PS_BAIXO;
    if (in.btn.d_left || in.stick_x < -f) b |= PS_ESQ;
    if (in.btn.d_right || in.stick_x > f) b |= PS_DIR;
    if (!(~b & (PS_CIMA | PS_BAIXO))) b &= ~(PS_CIMA | PS_BAIXO);       /* o direcional do PS1 nao aperta dois lados opostos */
    if (!(~b & (PS_ESQ | PS_DIR))) b &= ~(PS_ESQ | PS_DIR);
    if (in.btn.a) b |= m->a;
    if (in.btn.b) b |= m->b;
    if (in.btn.z) b |= m->z;
    if (in.btn.l) b |= m->l;
    if (in.btn.r) b |= m->r;
    if (in.btn.start) b |= m->start;
    if (in.btn.c_up) b |= m->c_cima;
    if (in.btn.c_down) b |= m->c_baixo;
    if (in.btn.c_left) b |= m->c_esq;
    if (in.btn.c_right) b |= m->c_dir;
    return b;
}
static uint8_t eixo(int v) { v = 128 + v * 127 / 80; return v < 0 ? 0 : v > 255 ? 255 : v; }       /* a alavanca do N64 chega perto de 80 */
int ctl_pacote(int p, uint8_t o[8]) {
    memset(o, 0xFF, 8); if (!ctl_ligado(p)) return 4;
    uint16_t b = ~ctl_botoes(p); bool an = M[p].analogico; o[0] = 0; o[1] = an ? 0x73 : 0x41; o[2] = b >> 8; o[3] = b;
    if (!an) return 4;
    joypad_inputs_t in = joypad_get_inputs(p); o[4] = o[5] = 128; o[6] = eixo(in.stick_x); o[7] = eixo(-in.stick_y); return 8;
}
