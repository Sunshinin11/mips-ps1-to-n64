/* ponte64: ver ponte64.h */
#include "ponte64_nat.h"
#include <stdio.h>
#include <stdlib.h>
#include "disco64.h"
#include "controle64.h"
#include "cartao64.h"
#include "ram64.h"
#include "tela64.h"
#ifdef KIT_LOGO
#include "logo64.h"
#endif
#include "som64.h"
#include "seq64.h"
#include "xa64.h"
#define FRACA __attribute__((weak))
/* modulos que o projeto pode nao ter ligado: o endereco fica zero e a chamada nao sai */
#pragma weak som_init
#pragma weak som_ram_pega
#pragma weak som_passo
#pragma weak som_banco_falta
#pragma weak som_enche
#pragma weak xa64_init
#pragma weak xa64_setor
#pragma weak SsSeqCalledTbyT
#pragma weak SsSeqOpen
#pragma weak SsSepOpen
#pragma weak SsSeqClose
#pragma weak SsSepClose
#pragma weak SsSeqPlayPtoP
#pragma weak SsGetCurrentPoint
#pragma weak SsSetCurrentPoint
#pragma weak StCdInterrupt
#pragma weak seq_passo
extern PtModulo ponte_modulos[]; extern void *const ps1aot_importa[]; extern char _gp[]; extern const uint32_t *const ponte_residentes[]; extern const char ponte_exe[]; extern const uint32_t ponte_entrada, ponte_pilha;
extern uint32_t ps1aot_host_sp __attribute__((section(".bss")));
static PonteCfg C; typeof(ponte_info) ponte_info; void (*ponte_quadro)(void);
#define N(nome) void pt_##nome(Ps1Cpu *c)
/* ---------------------------------------------------------------- dados: a memoria do jogo guarda palavras na ordem do N64; bytes e meias palavras ficam em endereco trocado */
void pt_traz(void *d, uint32_t a, const char *f, int tam, int n) {
    uint8_t *o = d; for (; n > 0; n--, o += tam, a += tam) { int p = 0; for (const char *q = f; *q; q++) if (*q == 'w') { p = (p + 3) & ~3; *(uint32_t *)(o + p) = a & 3 ? ps1_r8(a + p) | ps1_r8(a + p + 1) << 8 | ps1_r8(a + p + 2) << 16 | (uint32_t)ps1_r8(a + p + 3) << 24 : ps1_r32(a + p); p += 4; }
        else if (*q == 'h') { p = (p + 1) & ~1; *(uint16_t *)(o + p) = a & 1 ? ps1_r8(a + p) | ps1_r8(a + p + 1) << 8 : ps1_r16(a + p); p += 2; } else { o[p] = ps1_r8(a + p); p++; } }
}
void pt_leva(uint32_t a, const void *d, const char *f, int tam, int n) {
    const uint8_t *o = d; for (; n > 0; n--, o += tam, a += tam) { int p = 0; for (const char *q = f; *q; q++) if (*q == 'w') { p = (p + 3) & ~3; uint32_t v = *(const uint32_t *)(o + p); if (a & 3) for (int k = 0; k < 4; k++) ps1_w8(a + p + k, v >> k * 8); else ps1_w32(a + p, v); p += 4; }
        else if (*q == 'h') { p = (p + 1) & ~1; uint16_t v = *(const uint16_t *)(o + p); if (a & 1) ps1_w8(a + p, v), ps1_w8(a + p + 1, v >> 8); else ps1_w16(a + p, v); p += 2; } else { ps1_w8(a + p, o[p]); p++; } }
}
/* o VR4300 nao tem instrucao de trocar bytes, e __builtin_bswap32 vira uma chamada por palavra: aqui vao duas palavras por vez, nos registradores de 64 bits */
static inline uint32_t vira32(uint32_t v) { v = (v & 0x00FF00FF) << 8 | (v >> 8 & 0x00FF00FF); return v << 16 | v >> 16; }
static void troca(uint32_t a, uint32_t n) {
    uint32_t *p = (uint32_t *)a; n = (n + 3) / 4; if (n && a & 4) { *p = vira32(*p); p++; n--; }
    uint64_t m = 0x00FF00FF00FF00FFull, w = 0x0000FFFF0000FFFFull, *q = (uint64_t *)p; __asm__("" : "+r"(m), "+r"(w));
    #define DUAS(k) { uint64_t v = q[k]; v = (v & m) << 8 | (v >> 8 & m); q[k] = (v & w) << 16 | (v >> 16 & w); }
    for (; n > 7; n -= 8, q += 4) { DUAS(0) DUAS(1) DUAS(2) DUAS(3) } for (; n > 1; n -= 2, q++) DUAS(0) if (n) *(uint32_t *)q = vira32(*(uint32_t *)q);
}
/* alinhado: troca no proprio lugar e destroca no fim, sem copia. Senao, copia */
void *pt_cru(PtCru *c, uint32_t a, int n) { if ((int)n >= 64) tela64_dados();
    c->a = a; c->n = n; c->t = NULL; if (!a || n <= 0) { c->n = 0; return (void *)a; }
    if (!(a & 3)) { troca(a, n); return (void *)a; }
    c->t = malloc(n); assertf(c->t, "ponte: sem memoria para %d bytes", n); for (int i = 0; i < n; i++) c->t[i] = ps1_r8(a + i); return c->t;
}
void pt_cru_fim(PtCru *c, bool sai) { if (!c->n) return; if (!c->t) { troca(c->a, c->n); return; } if (sai) for (uint32_t i = 0; i < c->n; i++) ps1_w8(c->a + i, c->t[i]); free(c->t); }
const char *pt_texto(uint32_t a, char *b, int max) { if (!a) return NULL; int i = 0; while (i < max - 1 && (b[i] = ps1_r8(a + i))) i++; b[i] = 0; return b; }
/* respostas que o jogo le por ponteiro ficam em memoria do N64, que ele tambem enxerga */
static uint32_t lugar(int n) { static uint8_t m[2048] __attribute__((aligned(8))); static int p; n = (n + 7) & ~7; if (n > (int)sizeof m) return 0; if (p + n > (int)sizeof m) p = 0; p += n; return (uint32_t)(m + p - n); }
uint32_t pt_devolve(const void *d, const char *f, int tam) { if (!d) return 0; uint32_t a = lugar(tam); if (a) pt_leva(a, d, f, tam, 1); return a; }
uint32_t pt_devolve_texto(const char *t) { if (!t) return 0; int n = strlen(t) + 1; uint32_t a = lugar(n); if (a) for (int i = 0; i < n; i++) ps1_w8(a + i, t[i]); return a; }
int pt_vh(uint32_t a) { if (!a || ps1_r8(a) != 'p' || ps1_r8(a + 3) != 'V') return 32; return 0x820 + (ps1_r8(a + 18) | ps1_r8(a + 19) << 8) * 512 + 512; }
int pt_vbh(uint32_t a) { int h = pt_vh(a), n = 0; if (h == 32) return 0; for (int i = 1; i < 256; i++) n += ps1_r8(a + h - 512 + i * 2) | ps1_r8(a + h - 511 + i * 2) << 8; return n * 8; }
int pt_vb(int b, int n) { int f = som_banco_falta ? som_banco_falta(b) : 0; return n < f ? n : f; }
/* ---------------------------------------------------------------- do C para o jogo. Os avisos rodam em pilha propria, como as interrupcoes do PS1 */
static uint8_t s_pil[24576] __attribute__((aligned(16))); static int s_fundo; static bool s_bomba;
/* a primeira palavra da funcao tem de apontar para codigo traduzido; se nao, para aqui e diz qual falta, em vez de sair pela memoria */
static void traduzida(uint32_t f) { uint32_t w = ps1_r32(f); if (w >= 0x80200000 && w < 0x80800000) return; ponte_liga(); w = ps1_r32(f); assertf(w >= 0x80200000 && w < 0x80800000, "ponte: a funcao %08lx do jogo nao foi traduzida; ponha o endereco em \"functions\"", f); }
uint32_t ponte_chama(uint32_t f, uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3) {
    if (!f) return 0; traduzida(f); Ps1Cpu g = ps1aot_cpu; uint32_t sp = g.gpr[29], de = (uint32_t)s_pil, ate = de + sizeof s_pil; sp = sp > de && sp < ate ? (sp - 32) & ~7 : ate - 64;
    assertf(sp > de + 1024, "ponte: avisos demais, um dentro do outro"); uint32_t r = ps1aot_call(f, sp, a0, a1, a2, a3); ps1aot_cpu = g; ponte_info.avisos++; return r;
}
/* avisos: os modulos guardam ponteiros de C. Cada funcao do jogo ganha uma vaga, e a vaga e uma funcao de verdade.
 * Os que saem do meio de uma troca de dados esperam a funcao da biblioteca acabar (fila); os de setor e de evento valem na hora */
#define VAGAS 24
static struct { uint32_t f; } V_v[VAGAS], V_V[VAGAS], V_C[VAGAS], V_c[VAGAS], V_m[VAGAS], V_t[VAGAS], V_r[VAGAS], V_M[VAGAS];
static struct { uint32_t f, a[3]; uint8_t r[8]; bool tem; } s_fila[64]; static int s_fi, s_fn;
static void poe(uint32_t f, uint32_t a, uint32_t b, uint32_t d, const uint8_t *r) { if (!f) return; if (s_fn == 64) { debugf("ponte: fila de avisos cheia\n"); return; } typeof(&s_fila[0]) q = &s_fila[(s_fi + s_fn++) & 63]; q->f = f; q->a[0] = a; q->a[1] = b; q->a[2] = d; q->tem = r; if (r) memcpy(q->r, r, 8); }
static uint32_t res8(const uint8_t *r) { if (!r) return 0; uint32_t a = lugar(8); for (int i = 0; i < 8; i++) ps1_w8(a + i, r[i]); return a; }
static void esvazia(void) { while (s_fn) { typeof(s_fila[0]) q = s_fila[s_fi]; s_fi = (s_fi + 1) & 63; s_fn--; s_fundo++; ponte_chama(q.f, q.a[0], q.tem ? res8(q.r) : q.a[1], q.a[2], 0); s_fundo--; } }
static int setor_do_jogo(int k, uint8_t i, uint8_t *r, uint32_t *d) { static uint32_t b[640]; int n = 585; memcpy(b, d, n * 4); troca((uint32_t)b, n * 4); return ponte_chama(V_r[k].f, i, res8(r), (uint32_t)b, 0); }
#define V1(k) static void v_##k(void) { poe(V_v[k].f, 0, 0, 0, NULL); } static long V_##k(void) { return ponte_chama(V_V[k].f, 0, 0, 0, 0); } static void C_##k(uint8_t i, uint8_t *r) { ponte_chama(V_C[k].f, i, res8(r), 0, 0); } \
    static void c_##k(uint8_t i, uint8_t *r) { static const uint8_t z[8]; poe(V_c[k].f, i, 0, 0, r ? r : z); } static void m_##k(int16_t a, int16_t b, int16_t d) { poe(V_m[k].f, a, b, d, NULL); } static void t_##k(uint32_t a, long b) { poe(V_t[k].f, a, b, 0, NULL); } \
    static int r_##k(uint8_t i, uint8_t *r, uint32_t *d) { return setor_do_jogo(k, i, r, d); } static void M_##k(unsigned long a, unsigned long b) { poe(V_M[k].f, a, b, 0, NULL); }
#define TODAS(X) X(0) X(1) X(2) X(3) X(4) X(5) X(6) X(7) X(8) X(9) X(10) X(11) X(12) X(13) X(14) X(15) X(16) X(17) X(18) X(19) X(20) X(21) X(22) X(23)
TODAS(V1)
#define L_(t) static void *const F_##t[VAGAS] = { TODAS(L_##t) };
#define L_v(k) (void *)v_##k,
#define L_V(k) (void *)V_##k,
#define L_C(k) (void *)C_##k,
#define L_c(k) (void *)c_##k,
#define L_m(k) (void *)m_##k,
#define L_t(k) (void *)t_##k,
#define L_r(k) (void *)r_##k,
#define L_M(k) (void *)M_##k,
L_(v) L_(V) L_(C) L_(c) L_(m) L_(t) L_(r) L_(M)
static void *acha(char t, void *const **F) {
#define T_(x, k) case k: *F = F_##x; return (void *)V_##x;
    switch (t) { T_(v, 'v') T_(V, 'V') T_(C, 'C') T_(c, 'c') T_(m, 'm') T_(t, 't') T_(r, 'r') T_(M, 'M') } return NULL;
}
void *pt_volta(char t, uint32_t f) { void *const *F; uint32_t *v = acha(t, &F); if (!f) return NULL; for (int i = 0; i < VAGAS; i++) if (v[i] == f || !v[i]) { v[i] = f; return F[i]; } assertf(0, "ponte: mais de %d funcoes de aviso do tipo %c", VAGAS, t); return NULL; }
uint32_t pt_quem(char t, void *f) { void *const *F; uint32_t *v = acha(t, &F); for (int i = 0; f && i < VAGAS; i++) if (F[i] == f) return v[i]; return 0; }
/* ---------------------------------------------------------------- modulos do jogo (overlays): o codigo traduzido fica na ROM (ponte/modulos.py) e entra na memoria quando o jogo carrega o modulo.
 * A primeira palavra de cada funcao, na memoria do jogo, passa a apontar para ele */
extern uint8_t *tarefa64_pilha(int i, int *t) __attribute__((weak));
static bool confere(const PtModulo *m) { int e = 0; while (e < m->na && ps1_r32(m->ass[e * 2]) == m->ass[e * 2 + 1]) e++; return e == m->na; }
/* o jogo ja escreveu outra coisa em cima dos modulos i do mapa: some daqui o que ninguem mais usa. Uma funcao dele ainda pode estar no meio (outra linha, ou a que mandou carregar): a volta dela estaria numa pilha */
static void acha_uso(uint32_t *velhos, int n, const uint32_t *p, const uint32_t *z) {
    uint32_t a = ~0u, b = 0; for (int i = 0; i < n; i++) if (velhos[i]) { PtModulo *m = &ponte_modulos[velhos[i] - 1]; uint32_t c = (uint32_t)m->cod; if (c < a) a = c; if (c + m->t > b) b = c + m->t; }
    for (; p < z; p++) if (*p - a < b - a) for (int i = 0; i < n; i++) if (velhos[i]) { PtModulo *m = &ponte_modulos[velhos[i] - 1]; if (*p - (uint32_t)m->cod < m->t) velhos[i] = 0; }
}
static void solta_modulos(void) {
    uint32_t v[16]; int n = 0; for (int i = 0; ponte_modulos[i].nome && n < 16; i++) if (ponte_modulos[i].cod && !ponte_modulos[i].fixo && !confere(&ponte_modulos[i])) v[n++] = i + 1;
    if (!n) return;
    for (int i = 0; i < n; i++) { PtModulo *m = &ponte_modulos[v[i] - 1]; for (int k = 0; k < m->n; k++) if (ps1_r32(m->tab[k * 2]) == m->tab[k * 2 + 1]) ps1_w32(m->tab[k * 2], m->orig[k]); }
    uint8_t *q; int t; uint32_t aqui = (uint32_t)__builtin_frame_address(0) & ~7u, topo = 0x80000000u + get_memory_size();
    acha_uso(v, n, (uint32_t *)0x80000000, (uint32_t *)0x80200000); acha_uso(v, n, (uint32_t *)(aqui > topo - 0x10000 ? aqui : topo - 0x10000), (uint32_t *)topo); acha_uso(v, n, (uint32_t *)&ps1aot_cpu, (uint32_t *)(&ps1aot_cpu + 1));
    if (tarefa64_pilha) for (int i = 1; (q = tarefa64_pilha(i, &t)) || t; i++) if (q) acha_uso(v, n, (uint32_t *)q, (uint32_t *)(q + t));
    for (int i = 0; i < n; i++) if (v[i]) { PtModulo *m = &ponte_modulos[v[i] - 1]; free(m->cod); m->cod = NULL; m->tab = NULL; ponte_info.soltos++; }
}
static void carrega_modulo(PtModulo *m) {
    solta_modulos(); char b[64]; int n; snprintf(b, sizeof b, "/m/%s.mod", m->nome); int h = dfs_open(b); assertf(h >= 0, "ponte: %s nao esta na ROM: ponha $(KIT_DADOS) nas dependencias do .dfs", b); dfs_close(h);
    snprintf(b, sizeof b, "rom:/m/%s.mod", m->nome); uint32_t *q = asset_load(b, &n); assertf(q && q[0] == 0x4D4F4431, "ponte: %s estragado", b); uint32_t base = (uint32_t)(q + 4), *r = (uint32_t *)(base + q[1]);
    for (uint32_t k = 0; k < q[3]; k++) {
        uint32_t o = *r++, *w = (uint32_t *)(base + (o & ~3u));
        if ((o & 3) == 0) *w += base; else if ((o & 3) == 1) *w = (*w & 0xFC000000) | ((*w + (base >> 2)) & 0x3FFFFFF);
        else { uint32_t x = *r++, s = (uint32_t)ps1aot_importa[x & 0xFFFFFF]; switch (x >> 24) { case 2: *w += s; break; case 4: *w = (*w & 0xFC000000) | ((*w + (s >> 2)) & 0x3FFFFFF); break; case 5: *w |= (s + 0x8000) >> 16; break; case 6: *w |= s & 0xFFFF; break; case 7: *w = (*w & 0xFFFF0000) | ((*w + s - (uint32_t)_gp) & 0xFFFF); break; } }
    }
    data_cache_hit_writeback(q, q[1] + 16); inst_cache_hit_invalidate(q, q[1] + 16); m->tab = (uint32_t *)(base + q[2]); m->t = q[1] + 16; m->cod = (uint8_t *)q; ponte_info.carregados++;
}
/* liga o que esta na memoria do jogo. So roda quando ele chama uma funcao ainda nao ligada: ha jogo que soma o proprio codigo depois de carregar, e ate ali a memoria tem de estar como veio do disco */
void ponte_liga(void) {
    static uint32_t *pri; static int np; if (!pri) { while (ponte_modulos[np].nome) np++; pri = malloc(np * 8 + 8); for (int i = 0; i < np; i++) { bool ok = ponte_modulos[i].n && ponte_modulos[i].na; pri[i * 2] = ok ? ponte_modulos[i].ass[0] : 0; pri[i * 2 + 1] = ok ? ponte_modulos[i].ass[1] : 0; } }
    for (int i = 0; i < np; i++) {                                                  /* a primeira palavra da assinatura de cada modulo, juntas */
        if (pri[i * 2] && ps1_r32(pri[i * 2]) != pri[i * 2 + 1]) continue;
        PtModulo *m = &ponte_modulos[i]; int n = m->n, k = 0; if (!n || !confere(m)) continue;
        if (!m->cod) carrega_modulo(m);
        const uint32_t *t = m->tab, *o = m->orig;
        if (ps1_r32(t[0]) == t[1] && ps1_r32(t[(n - 1) * 2]) == t[n * 2 - 1] && ps1_r32(t[n / 2 * 2]) == t[n / 2 * 2 + 1]) continue;       /* ja esta ligado */
        for (int f = 0; f < n; f++) if (ps1_r32(t[f * 2]) == o[f]) { ps1_w32(t[f * 2], t[f * 2 + 1]); k++; }
        if (k) { ponte_info.modulos++; debugf("ponte: modulo %s: %d de %d funcoes, em %p\n", m->nome, k, n, m->cod + (m->fixo ? 0 : 16)); }
    }
}
/* ---------------------------------------------------------------- o que no PS1 acontecia sozinho, por interrupcao: anda sempre que o jogo chama a biblioteca ou espera parado num laco */
volatile uint32_t ponte_vb;
#define s_vb ponte_vb
static uint32_t s_visto, s_ult; static uint32_t s_vcb[8]; static void vi(void) { s_vb++; ps1aot_pede_aviso(); } static void controles(void);
/* Ritmo ("ritmo" no JSON): quando o jogo atrasa, em vez de ficar em camera lenta ele roda a logica do quadro inteira e pula as funcoes que so desenham, a lista
 * e a troca de tela. O relogio do jogo (s_visto) pode ficar um pouco atras do de verdade (s_vb): cada quadro recebe as telas dele, e o que faltou e entregue
 * assim que o jogo se poe a esperar, sem esperar de verdade. */
extern const uint32_t ponte_contador[]; extern const int ponte_ritmo, ponte_seguidos; uint32_t ponte_pula = 2, ponte_pulou; static uint32_t s_este; static int s_quota, s_seg; static bool s_espera;
#define ATRASO_MAX 14
#define PULADO() ((ponte_pulou ? ponte_pulou : s_este) & 1)
static void ritmo_quadro(void) {
    s_este = ponte_pulou; ponte_pulou = 0; if (!ponte_ritmo) return;
    int atraso = s_vb - s_visto; s_quota = ponte_ritmo; bool p = atraso >= ponte_ritmo && s_seg < ponte_seguidos && !tela64_aberta();
    s_seg = p ? s_seg + 1 : 0; ponte_pula = 2 | p;
}
static bool s_pesa;      /* o aviso de tela custa mais de meia tela */
static uint32_t telas_agora(void) {
    uint32_t n = s_vb - s_visto; if (!ponte_ritmo || !n) return n;
    uint32_t m = s_espera ? 1 : n < (uint32_t)s_quota ? n : (uint32_t)s_quota; if (!s_espera) s_quota -= m;
    return n - m > ATRASO_MAX ? n - ATRASO_MAX : m;
}
#ifdef PONTE_MEDE                 /* para onde vai o tempo: esperando a tela, avisos de tela, lista de desenho, espera do desenho; o resto e o jogo */
static uint32_t s_med[4];
#define MEDE(i, ...) do { uint32_t t_ = TICKS_READ(); __VA_ARGS__; s_med[i] += TICKS_READ() - t_; } while (0)
#else
#define MEDE(i, ...) do { __VA_ARGS__; } while (0)
#endif
/* a rotina de aviso era de um programa que ja saiu da memoria (um carregador, por exemplo)? No PS1 o programa seguinte limpa a tabela de interrupcoes ao comecar */
static bool foi_embora(uint32_t f) {
    uint32_t w = ps1_r32(f); if (w >= 0x80200000 && w < 0x80800000) return false; ponte_liga(); w = ps1_r32(f); if (w >= 0x80200000 && w < 0x80800000) return false;
    for (const PtModulo *m = ponte_modulos; m->nome; m++) if (m->n && m->tab && f >= m->tab[0] && f <= m->tab[m->n * 2 - 2] && confere(m)) return false;      /* a imagem esta ai: falta traduzir a funcao, e traduzida() diz qual */
    debugf("ponte: a rotina de aviso %08lx saiu da memoria com o programa dela\n", f); return true;
}
static void bomba(void) {
    if (s_bomba) return;
    /* aviso de tela que desenha (animacao de carga) pode custar mais que uma tela. No PS1 ele perdia a vez e o programa seguia; aqui, enquanto o jogo nao esta so esperando, o programa ganha o mesmo tempo que os avisos gastaram */
    static uint32_t fim, gasto; if (s_pesa && !s_espera && TICKS_DISTANCE(fim, TICKS_READ()) < (int32_t)gasto) return;
    uint32_t ini = TICKS_READ();
    s_bomba = true; uint32_t n = telas_agora(); static uint32_t som_vb; if (ponte_ritmo && som_vb != s_vb) { som_vb = s_vb; if (som_passo) som_passo(0); } esvazia();
    if (n) {
#ifdef PONTE_MEDE                                                                 /* make com -DPONTE_MEDE: quadros que o jogo entregou, no log, a cada 5 segundos */
        static uint32_t mv, mq, md; if (s_vb - mv >= 300) { debugf("ponte: %lu quadros (%lu desenhados) em %lu telas\n", ponte_info.quadros - mq, ponte_info.desenhados - md, s_vb - mv); debugf("ponte: de cada 100 de tempo, espera %lu, avisos %lu, lista %lu, fim do desenho %lu\n", s_med[0] / ((s_vb - mv) * (TICKS_PER_SECOND / 6000)), s_med[1] / ((s_vb - mv) * (TICKS_PER_SECOND / 6000)), s_med[2] / ((s_vb - mv) * (TICKS_PER_SECOND / 6000)), s_med[3] / ((s_vb - mv) * (TICKS_PER_SECOND / 6000))); memset(s_med, 0, sizeof s_med); md = ponte_info.desenhados; mv = s_vb; mq = ponte_info.quadros; }
#endif
#ifdef PONTE_OLHA                 /* make com -DPONTE_OLHA=0x8003C734,0x80073060: o valor dessas palavras do jogo, no log, sempre que uma muda */
        { static const uint32_t e[] = { PONTE_OLHA }; static uint32_t v[sizeof e / sizeof *e]; static bool ja; bool m = !ja; for (unsigned k = 0; k < sizeof e / sizeof *e; k++) { uint32_t w = ps1_r32(e[k]); m |= w != v[k]; v[k] = w; }
          ja = true; if (m) { debugf("olha %lu:", s_vb); for (unsigned k = 0; k < sizeof e / sizeof *e; k++) debugf(" %lx", v[k]); debugf("\n"); } }
#endif
        bios64_passo();      /* contador que ja venceu avisa antes de a tela nova rearma-lo */
        s_visto += n; if (n > 8) n = 8; controles(); if (som_passo && !ponte_ritmo) som_passo(0); if (SsSeqCalledTbyT && seq_passo) SsSeqCalledTbyT();
        for (; n; n--) { ponte_info.telas++; for (const uint32_t *q = ponte_contador; *q; q++) ps1_w32(*q, s_visto - n + 1);      /* a conta de telas da libetc */
            if (ponte_quadro) ponte_quadro(); DeliverEvent(0xF0000001, 2); if (!s_pesa || n == 1) { uint32_t t0 = TICKS_READ(); MEDE(1, for (int k = 0; k < 8; k++) if (s_vcb[k] && foi_embora(s_vcb[k])) s_vcb[k] = 0; else if (s_vcb[k]) ponte_chama(s_vcb[k], 0, 0, 0, 0)); s_pesa = TICKS_DISTANCE(t0, TICKS_READ()) > TICKS_PER_SECOND / 120; } int q = C.setores ? C.setores : 3; ds64_passo(q); cd64_passo(C.setores); }
    } else if (som_enche) som_enche();
    uint32_t t1 = TICKS_READ(); bios64_passo(); if (TICKS_DISTANCE(t1, TICKS_READ()) > TICKS_PER_SECOND / 120) s_pesa = true; esvazia(); s_bomba = false; fim = TICKS_READ(); gasto = TICKS_DISTANCE(ini, fim);
}
/* a tela virou no meio de uma conta do jogo: os avisos entram ali mesmo, como a interrupcao do PS1 (runtime/ps1aot_rt.S). As contas 3D guardam registradores numa area fixa, que um aviso tambem pode usar */
extern uint32_t gte64_salva[24] __attribute__((weak));
static bool s_critica;       /* entre EnterCriticalSection e ExitCriticalSection nenhum aviso entra a forca */
void ps1aot_aviso(uint32_t *r) { if (s_fundo || s_bomba || s_critica) return; if (gte64_salva) memcpy(r, gte64_salva, 96); bomba(); if (gte64_salva) memcpy(gte64_salva, r, 96); }
extern uint32_t ps1aot_solta[];
void ps1aot_gira(void) {
    /* parada de proposito dentro de um aviso: no PS1 so uma falha de tempo leva ate ali, e nada mais tiraria o jogo dela */
    if (s_bomba) { static bool dito; if (!dito) debugf("ponte: o jogo parou de proposito dentro de um aviso (%08lx); volta e segue\n", ps1aot_cpu.gpr[29]); dito = true; ps1aot_solta[0] = 1; return; }
    if (s_fundo) return; s_espera = true; MEDE(0, bomba()); s_espera = false; }      /* ps1aot.py: o jogo esta num laco que so le memoria, esperando um aviso mudar alguma coisa */
void pt_entra(Ps1Cpu *c, uint32_t *a, int n) { s_fundo++; for (int i = 0; i < n; i++) a[i] = i < 4 ? c->gpr[4 + i] : ps1_r32(c->gpr[29] + i * 4); }
void pt_sai(Ps1Cpu *c, uint32_t r, bool tem) { s_fundo--; if (!s_fundo) { uint32_t v = c->gpr[2]; bomba(); c->gpr[2] = v; } if (tem) c->gpr[2] = r; }
#define A(n) uint32_t a[n]; pt_entra(c, a, n)
#define SAI(r) pt_sai(c, (uint32_t)(r), true)
#define NADA pt_sai(c, 0, false)
/* ---------------------------------------------------------------- tela */
static uint32_t s_dcb, s_env[23], s_dis[5]; static int s_dbg, s_rev, s_fil; static uint32_t s_pos; 
static Ret ret(uint32_t a) { return (Ret){ (int16_t)ps1_r16(a), (int16_t)ps1_r16(a + 2), (int16_t)ps1_r16(a + 4), (int16_t)ps1_r16(a + 6) }; }
static void copia(uint32_t *d, uint32_t a, int n) { for (int i = 0; i < n; i++) d[i] = ps1_r32(a + i * 4); }
/* ha jogo que, a cada tela, cancela o desenho e manda a mesma lista de novo enquanto calcula a cena seguinte. No PS1 quem redesenha e o aparelho, de graca;
 * aqui seria a CPU, para chegar na mesma imagem: a repeticao, dentro de um aviso e sem nada mudado no meio, fica de fora */
static uint32_t s_repete; static bool s_cancelou;
#define MUDOU() (s_repete = 0)
static void ambiente(uint32_t e) {
    MUDOU();
    copia(s_env, e, 23); Ambiente a = { .clip = ret(e), .ox = ps1_r16(e + 8), .oy = ps1_r16(e + 10), .janela = ret(e + 12), .pagina = ps1_r16(e + 20), .limpa = ps1_r8(e + 24), .r = ps1_r8(e + 25), .g = ps1_r8(e + 26), .b = ps1_r8(e + 27) }; tela64_ambiente(&a);
}
/* estes dois a Sony limita ao tamanho da memoria de video, que so o ResetGraph dela sabe. Os numeros do pacote sao os do original */
static int beira(int v, int m) { return v < 0 ? 0 : v > m ? m : v; }
static uint32_t ponta(int op, int x, int y) { return (uint32_t)op << 24 | beira((int16_t)y, 511) << 10 | beira((int16_t)x, 1023); }
static void area(uint32_t p, const Ret *r) { ps1_w32(p + 4, ponta(0xE3, r->x, r->y)); ps1_w32(p + 8, ponta(0xE4, r->x + r->w - 1, r->y + r->h - 1)); }
static bool repetida(uint32_t p) { bool r = s_bomba && s_cancelou && p == s_repete; s_cancelou = false; s_repete = s_bomba ? p : 0; return r; }
static void lista(uint32_t p) { MEDE(2, tela64_lista((const uint32_t *)p)); poe(s_dcb, 0, 0, 0, NULL); }
N(SetDrawArea) { A(2); Ret r = ret(a[1]); ps1_w8(a[0] + 3, 2); area(a[0], &r); NADA; }
N(SetDrawEnv) {
    A(2); uint32_t p = a[0], e = a[1]; Ret r = ret(e), t = ret(e + 12); int n = 6; area(p, &r); int ox = (int16_t)ps1_r16(e + 8), oy = (int16_t)ps1_r16(e + 10);
    ps1_w32(p + 12, 0xE5000000u | (oy & 2047) << 11 | (ox & 2047)); ps1_w32(p + 16, 0xE1000000u | (ps1_r8(e + 22) ? 0x200 : 0) | (ps1_r8(e + 23) ? 0x400 : 0) | (ps1_r16(e + 20) & 0x9FF));
    ps1_w32(p + 20, 0xE2000000u | (-t.w & 255) >> 3 | (-t.h & 255) >> 3 << 5 | (t.x & 255) >> 3 << 10 | (t.y & 255) >> 3 << 15); ps1_w32(p + 24, 0xE6000000u);
    if (ps1_r8(e + 24)) { ps1_w32(p + 28, 0x60000000u | ps1_r8(e + 27) << 16 | ps1_r8(e + 26) << 8 | ps1_r8(e + 25)); ps1_w32(p + 32, (uint32_t)(r.y - oy) << 16 | ((r.x - ox) & 0xFFFF)); ps1_w32(p + 36, (uint32_t)beira(r.h, 511) << 16 | beira(r.w, 1023)); n = 9; }
    ps1_w8(p + 3, n); NADA;
}
N(ResetGraph) { A(1); s_fn = 0; s_cancelou = (a[0] & 7) == 1; if ((a[0] & 7) != 1) s_dcb = 0; SAI(0); } N(SetGraphDebug) { A(1); int v = s_dbg; s_dbg = a[0]; SAI(v); } N(GetGraphDebug) { A(1); SAI(s_dbg); } N(GetGraphType) { A(1); SAI(0); }
N(SetGraphReverse) { A(1); int v = s_rev; s_rev = a[0]; SAI(v); } N(SetGraphQueue) { A(1); int v = s_fil; s_fil = a[0]; SAI(v); } N(SetDispMask) { A(1); tela64_apaga(!a[0]); NADA; }
N(DrawSync) { A(1); if (!a[0]) MEDE(3, tela64_espera()); SAI(0); } N(DrawSyncCallback) { A(1); uint32_t v = s_dcb; s_dcb = a[0]; SAI(v); }
N(ClearImage) { A(4); MUDOU(); Ret r = ret(a[0]); tela64_pinta(&r, a[1], a[2], a[3]); SAI(0); } N(ClearImage2) { pt_ClearImage(c); }
N(LoadImage) { A(2); MUDOU(); Ret r = ret(a[0]); if (PULADO() && r.w >= 256 && r.h >= 200 && tela64_e_tela(&r)) { SAI(0); return; } tela64_carrega_solta(&r, (void *)a[1], TM_PALAVRA); poe(s_dcb, 0, 0, 0, NULL); SAI(0); } N(LoadImage2) { pt_LoadImage(c); }
N(StoreImage) { A(2); Ret r = ret(a[0]); tela64_guarda(&r, (void *)a[1], TM_PALAVRA); SAI(0); } N(StoreImage2) { pt_StoreImage(c); }
N(MoveImage) { A(3); MUDOU(); Ret r = ret(a[0]); tela64_move(&r, a[1], a[2]); SAI(0); } N(MoveImage2) { pt_MoveImage(c); }
N(ClearOTag) { A(2); uint32_t *o = (uint32_t *)a[0]; int n = a[1]; for (int i = 0; i < n - 1; i++) o[i] = (uint32_t)&o[i + 1] & 0xFFFFFF; if (n > 0) o[n - 1] = 0xFFFFFF; SAI(a[0]); }
N(ClearOTagR) { A(2); uint32_t *o = (uint32_t *)a[0]; for (int i = (int)a[1] - 1; i > 0; i--) o[i] = (uint32_t)&o[i - 1] & 0xFFFFFF; o[0] = 0xFFFFFF; SAI(a[0]); }
N(DrawOTag) { A(1); if (repetida(a[0]) || PULADO()) poe(s_dcb, 0, 0, 0, NULL); else lista(a[0]); NADA; } N(DrawOTag2) { pt_DrawOTag(c); } N(DrawOTagIO) { pt_DrawOTag(c); } N(DrawPrim) { A(1); uint32_t t = ps1_r32(a[0]); ps1_w32(a[0], t | 0xFFFFFF); tela64_copia = true; lista(a[0]); tela64_copia = false; ps1_w32(a[0], t); NADA; }
N(DrawOTagEnv) { A(2); ambiente(a[1]); if (PULADO()) poe(s_dcb, 0, 0, 0, NULL); else lista(a[0]); NADA; } N(PutDrawEnv) { A(1); ambiente(a[0]); SAI(a[0]); } N(GetDrawEnv) { A(1); for (int i = 0; i < 23; i++) ps1_w32(a[0] + i * 4, s_env[i]); SAI(a[0]); } N(GetDrawEnv2) { pt_GetDrawEnv(c); }
N(PutDispEnv) { A(1); MUDOU(); Ret r = ret(a[0]); copia(s_dis, a[0], 5); if (ps1_r8(a[0] + 17)) tela64_mostra24(&r); else tela64_mostra(&r); ponte_info.quadros++; ritmo_quadro(); if (!(s_este & 1)) ponte_info.desenhados++; SAI(a[0]); } N(GetDispEnv) { A(1); for (int i = 0; i < 5; i++) ps1_w32(a[0] + i * 4, s_dis[i]); SAI(a[0]); }
N(GetODE) { A(1); SAI(s_vb & 1); } N(IsIdleGPU) { A(1); SAI(0); } N(BreakDraw) { A(1); SAI(0); } N(ContinueDraw) { A(2); if (a[0]) lista(a[0]); if (a[1]) lista(a[1]); NADA; }
/* ---------------------------------------------------------------- quadro */
N(VSync) {
    A(1); int m = a[0]; if (m < 0) { SAI(ponte_ritmo ? s_visto : s_vb); return; } if (m == 1) { SAI(TICKS_DISTANCE(s_pos, TICKS_READ()) / (TICKS_PER_SECOND / 15734)); return; }
    tela64_vsync(); volatile uint32_t *rel = ponte_ritmo ? (volatile uint32_t *)&s_visto : &s_vb; uint32_t alvo = m ? s_ult + m : *rel + 1, h; s_fundo--; s_espera = true; MEDE(0, do { bomba(); if (som_enche) som_enche(); } while ((int32_t)(*rel - alvo) < 0)); s_espera = false; s_fundo++; h = TICKS_DISTANCE(s_pos, TICKS_READ()) / (TICKS_PER_SECOND / 15734); s_pos = TICKS_READ(); s_ult = *rel; SAI(h);
}
N(VSyncCallbacks) { A(2); uint32_t v = 0; if (a[0] < 8) { v = s_vcb[a[0]]; s_vcb[a[0]] = a[1]; } SAI(v); } N(VSyncCallback) { A(1); uint32_t v = s_vcb[4]; s_vcb[4] = a[0]; SAI(v); }
extern int DecDCTinCallback(void (*f)(void)), DecDCToutCallback(void (*f)(void)) FRACA; extern void *CdDataCallback(void (*f)(void)) FRACA; static uint32_t s_dma[7];
N(DMACallback) { A(2); uint32_t v = 0, k = a[0]; if (k < 7) { v = s_dma[k]; s_dma[k] = a[1]; void *f = pt_volta('v', a[1]); if (k == 0) DecDCTinCallback(f); if (k == 1 && DecDCToutCallback) DecDCToutCallback(f); if (k == 2) s_dcb = a[1]; if (k == 3 && CdDataCallback) CdDataCallback(f); } SAI(v); }
/* ---------------------------------------------------------------- linhas de execucao: a pilha do jogo e a que ele pediu; a do C e uma do N64 */
static struct { uint32_t pc, sp; } s_th[8]; static int s_eu;
static long linha(void) { int i = s_eu; s_fundo = 0; traduzida(s_th[i].pc); ps1aot_call(s_th[i].pc, s_th[i].sp, 0, 0, 0, 0); debugf("ponte: a linha %d voltou da propria funcao\n", i); s_eu = 0; return 0; }
N(OpenTh) { A(3); long h = OpenTh(linha, 0, 0); if (h != -1) { s_th[h & 7].pc = a[0]; s_th[h & 7].sp = a[1]; } SAI(h); } N(CloseTh) { A(1); SAI(CloseTh(a[0])); }
N(ChangeTh) {
    A(1); int i = a[0] & 0xFFFF, eu = s_eu; if (i == eu) { SAI(1); return; } uint32_t h = ps1aot_host_sp; Ps1Cpu g = *c; int f = s_fundo; ponte_liga(); s_eu = i & 7; ps1aot_host_sp = 0;
    int r = ChangeTh(a[0]); s_eu = eu; ps1aot_host_sp = h; *c = g; s_fundo = f; SAI(r);
}
N(GetGp) { A(1); SAI(0); } N(GetSp) { A(1); SAI(c->gpr[29]); } N(SetSp) { A(1); SAI(c->gpr[29]); }
/* ---------------------------------------------------------------- controle: os modulos escrevem em memoria do N64 e o jogo recebe a copia */
static uint32_t s_pa[2], s_act[2]; static uint8_t s_pb[2][40], s_av[2][8]; static int s_an[2];
static void controles(void) { for (int i = 0; i < 2; i++) for (int k = 0; k < s_an[i]; k++) s_av[i][k] = ps1_r8(s_act[i] + k); pad64_passo(); for (int i = 0; i < 2; i++) if (s_pa[i]) for (int k = 0; k < 34; k++) if (k < 8 || s_pb[i][1] >> 4 == 8) ps1_w8(s_pa[i] + k, s_pb[i][k]); }
static void pads(uint32_t x, uint32_t y) { s_pa[0] = x; s_pa[1] = y; memset(s_pb, 0xFF, sizeof s_pb); }
N(PadInitDirect) { A(2); pads(a[0], a[1]); PadInitDirect(s_pb[0], s_pb[1]); NADA; } N(InitPAD) { A(4); pads(a[0], a[2]); PadInitDirect(s_pb[0], s_pb[1]); SAI(1); }
N(PadInitMtap) { A(2); pads(a[0], a[1]); PadInitMtap(s_pb[0], s_pb[1]); NADA; } N(InitTAP) { A(4); pads(a[0], a[2]); PadInitMtap(s_pb[0], s_pb[1]); SAI(1); } N(InitGUN) { A(4); pads(a[0], a[2]); PadInitDirect(s_pb[0], s_pb[1]); NADA; } N(PadInitGun) { A(2); NADA; }
N(PadSetAct) { A(3); int p = a[0] >> 4 & 1; s_act[p] = a[1]; s_an[p] = a[1] ? (a[2] > 6 ? 6 : a[2]) : 0; PadSetAct(a[0], a[1] ? s_av[p] : NULL, s_an[p]); NADA; }
/* ---------------------------------------------------------------- disco e video */
static uint32_t le_arquivo(uint32_t nome, uint32_t d, uint32_t nb, bool ds) {
    char b[128]; CdlFILE f; if (!CdSearchFile(&f, pt_texto(nome, b, sizeof b))) return 0; if (!nb || nb > f.size) nb = f.size; int s = (nb + 2047) / 2048; PtCru q; void *p = pt_cru(&q, d, s * 2048); disco_setores(CdPosToInt(&f.pos), s, p); pt_cru_fim(&q, true); return nb;
}
N(CdReadFile) { A(3); SAI(le_arquivo(a[0], a[1], a[2], false)); } N(DsReadFile) { A(3); SAI(le_arquivo(a[0], a[1], a[2], true)); }
static uint32_t s_fim_q; static void quadro_pronto(void) { poe(s_fim_q, 0, 0, 0, NULL); }
N(StSetRing) { A(2); StSetRing((void *)a[0], a[1]); NADA; } N(StSetStream) { A(5); s_fim_q = a[3]; StSetStream(a[0], a[1], a[2], (void (*)())quadro_pronto, NULL); NADA; }
/* o anel guarda os dados como no disco; o quadro que sai para o jogo e trocado para a ordem dele */
N(StGetNext) { A(2); unsigned long *d, *h; uint32_t r = StGetNext(&d, &h); if (!r) { const StHEADER *q = (const StHEADER *)h; troca((uint32_t)d, q->nSectors * 2016); ps1_w32(a[0], (uint32_t)d); if (a[1]) ps1_w32(a[1], pt_devolve(q, "hhhhwwhhwwbbbb", sizeof *q)); } SAI(r); }
N(StFreeRing) { A(1); SAI(StFreeRing((unsigned long *)a[0])); }
/* ---------------------------------------------------------------- imagem comprimida: a entrada so diz o tamanho depois de aberta */
extern void mdec64_lista_ps1(const void *buf, int modo), mdec64_tira_ps1(void *d, int pal), mdec64_protege(const void *d, int n);
int pt_tira(uint32_t a, int n) { mdec64_protege((void *)(a & ~3), n + 4); return n; }
static void vlc(uint32_t *a) {      /* alinhada e sem entrada e saida se cruzando: direto na memoria do jogo. Senao, por uma copia */
    uint32_t pal = ps1_r16(a[0]), n = pal * 8 + 64, z = pal * 4 + 4; if (a[0] >= 0x80000000 && a[0] < 0x80200000 && a[0] + n > 0x80200000) n = 0x80200000 - a[0];
    if (a[0] < a[1] && a[0] + n > a[1]) n = (a[1] - a[0]) & ~3;       /* o tamanho da entrada e estimado por cima; ela nunca passa do comeco da saida */
    extern int mdec64_vlc_ps1(const void *bs, void *buf);
    bool junto = (a[0] | a[1]) & 3 || (a[0] < a[1] + z && a[1] < a[0] + n); if (!junto) { a[0] = mdec64_vlc_ps1((void *)a[0], (void *)a[1]); return; }
    uint8_t *b = malloc(n); assertf(b, "ponte: sem memoria para a imagem (%lu KB)", (unsigned long)n / 1024);
    { if (a[0] & 3) for (uint32_t i = 0; i < n; i++) b[i] = ps1_r8(a[0] + i); else { memcpy(b, (void *)a[0], n & ~3); troca((uint32_t)b, n & ~3); } }
    uint32_t *o = (uint32_t *)(a[1] & ~3); int r = DecDCTvlc(b, o); for (uint32_t i = 1; i < z / 4; i++) o[i] = o[i] >> 16 | o[i] << 16;       /* o cabecalho (tamanho, 0x3800) ja esta na ordem do PS1 */
    free(b); a[0] = r;
}
N(DecDCTvlc) { A(2); vlc(a); SAI(a[0]); } N(DecDCTvlc2) { A(3); vlc(a); SAI(a[0]); } N(DecDCTin) { A(2); mdec64_lista_ps1((void *)a[0], a[1]); NADA; }
N(DecDCTout) { A(2); mdec64_protege((void *)(a[0] & ~3), a[1] * 4 + 4); if (a[0] & 3) { PtCru q; void *p = pt_cru(&q, a[0], a[1] * 4); DecDCTout(p, a[1]); pt_cru_fim(&q, true); } else mdec64_tira_ps1((void *)a[0], a[1]); NADA; }
static uint32_t encspu(uint32_t p, int (*f)(ENCSPUENV *)) {
    ENCSPUENV e; pt_traz(&e, p, "wwwwwbbbb", sizeof e, 1); uint32_t s = (uint32_t)e.src, d = (uint32_t)e.dest; int n = e.size, m = n / 56 * 16 + 64; short *q = malloc(n + 64); void *o = calloc(1, m); assertf(q && o, "ponte: sem memoria"); memset(q, 0, n + 64);
    for (int i = 0; i < n / 2; i++) q[i] = ps1_r16(s + i * 2); e.src = q; e.dest = o; e.work = NULL; int r = f(&e); for (int i = 0; i < m && i < r; i++) ps1_w8(d + i, ((uint8_t *)o)[i]); free(q); free(o); return r;
}
N(EncSPU) { A(1); SAI(encspu(a[0], EncSPU)); } N(EncSPU2) { A(1); SAI(encspu(a[0], EncSPU2)); }
/* ---------------------------------------------------------------- musica em notas: o modulo le a sequencia enquanto toca, entao ele fica com uma copia na ordem do disco */
static struct { int s; uint8_t *d; uint32_t a, n; bool sep; } s_sq[16];
static uint32_t seq_tam(uint32_t a, int sep) {
    if (sep) { uint32_t p = a + 6; for (int k = 0; k < sep; k++) p += 13 + (ps1_r8(p + 9) << 24 | ps1_r8(p + 10) << 16 | ps1_r8(p + 11) << 8 | ps1_r8(p + 12)); return p - a; }
    uint32_t p = a + 15; while (p < a + 0x40000 && !(ps1_r8(p) == 0xFF && ps1_r8(p + 1) == 0x2F)) p++; return p + 4 - a;
}
static uint32_t abre_seq(uint32_t d, int vab, int sep) {
    if (ps1_r8(d) != 'p' || ps1_r8(d + 3) != 'S') return -1; int i = 0; while (i < 16 && s_sq[i].d) i++; if (i == 16 || !SsSeqOpen) return -1;
    uint32_t n = seq_tam(d, sep); uint8_t *b = malloc(n + 8); if (!b) return -1; for (uint32_t k = 0; k < n; k++) b[k] = ps1_r8(d + k); memset(b + n, 0, 8); int s = sep ? SsSepOpen((void *)b, vab, sep) : SsSeqOpen((void *)b, vab); if (s < 0) { free(b); return -1; }
    s_sq[i].s = s; s_sq[i].d = b; s_sq[i].a = d; s_sq[i].n = n; s_sq[i].sep = sep; return s;
}
static void fecha_seq(int s, bool sep) { if (sep) SsSepClose(s); else SsSeqClose(s); for (int i = 0; i < 16; i++) if (s_sq[i].d && s_sq[i].s == s && s_sq[i].sep == sep) { free(s_sq[i].d); s_sq[i].d = NULL; } }
static void *la(uint32_t a) { for (int i = 0; i < 16; i++) if (s_sq[i].d && a >= s_sq[i].a && a <= s_sq[i].a + s_sq[i].n) return s_sq[i].d + (a - s_sq[i].a); return NULL; }
N(SsSeqOpen) { A(2); SAI(abre_seq(a[0], a[1], 0)); } N(SsSeqOpenJ) { pt_SsSeqOpen(c); } N(SsSepOpen) { A(3); SAI(abre_seq(a[0], a[1], a[2])); } N(SsSepOpenJ) { pt_SsSepOpen(c); }
N(SsSeqClose) { A(1); if (SsSeqClose) fecha_seq((int16_t)a[0], false); NADA; } N(SsSepClose) { A(1); if (SsSepClose) fecha_seq((int16_t)a[0], true); NADA; }
N(SsSeqPlayPtoP) { A(6); if (SsSeqPlayPtoP) SsSeqPlayPtoP((int16_t)a[0], (int16_t)a[1], la(a[2]), la(a[3]), a[4], a[5]); NADA; } N(SsSetCurrentPoint) { A(3); void *p = la(a[2]); SAI(p && SsSetCurrentPoint ? SsSetCurrentPoint((int16_t)a[0], (int16_t)a[1], p) : 0); }
N(SsGetCurrentPoint) { A(2); uint8_t *p = SsGetCurrentPoint ? SsGetCurrentPoint((int16_t)a[0], (int16_t)a[1]) : NULL; uint32_t r = 0; for (int i = 0; i < 16; i++) if (s_sq[i].d && p >= s_sq[i].d && p <= s_sq[i].d + s_sq[i].n) r = s_sq[i].a + (p - s_sq[i].d); SAI(r); }
/* ---------------------------------------------------------------- memoria da BIOS: o monte que o jogo indicou, dentro da memoria dele */
typedef struct { uint32_t n, livre; } Bloco; static uint32_t s_h0, s_h1;
static uint32_t pega(uint32_t n) { n = ((n ? n : 1) + 7) & ~7; for (uint32_t p = s_h0; p < s_h1;) { Bloco *b = (Bloco *)p; if (b->livre) { for (Bloco *q; p + 8 + b->n < s_h1 && (q = (Bloco *)(p + 8 + b->n))->livre;) b->n += 8 + q->n; if (b->n >= n) { if (b->n >= n + 16) { *(Bloco *)(p + 8 + n) = (Bloco){ b->n - n - 8, 1 }; b->n = n; } b->livre = 0; return p + 8; } } p += 8 + b->n; } return 0; }
N(InitHeap) { A(2); s_h0 = (a[0] + 7) & ~7; s_h1 = (a[0] + a[1]) & ~7; if (s_h1 > s_h0 + 16) *(Bloco *)s_h0 = (Bloco){ s_h1 - s_h0 - 8, 1 }; else s_h1 = s_h0; NADA; }
N(malloc) { A(1); SAI(pega(a[0])); } N(free) { A(1); if (a[0]) ((Bloco *)(a[0] - 8))->livre = 1; NADA; } N(calloc) { A(2); uint32_t p = pega(a[0] * a[1]); if (p) memset((void *)p, 0, ((Bloco *)(p - 8))->n); SAI(p); }
N(realloc) { A(2); uint32_t p = a[1] || !a[0] ? pega(a[1]) : 0; if (p && a[0]) { uint32_t n = ((Bloco *)(a[0] - 8))->n; memcpy((void *)p, (void *)a[0], n < ((a[1] + 3) & ~3) ? n : (a[1] + 3) & ~3); } if (a[0] && (p || !a[1])) ((Bloco *)(a[0] - 8))->livre = 1; SAI(p); }
/* ---------------------------------------------------------------- textos da BIOS */
#define B8(p) ps1_r8(p)
static uint32_t tam(uint32_t s) { uint32_t p = s; while (B8(p)) p++; return p - s; } static void cop(uint32_t d, uint32_t s, uint32_t n) { if (!((d | s | n) & 3)) { memmove((void *)d, (void *)s, n); return; } if (d > s && d < s + n) while (n--) ps1_w8(d + n, B8(s + n)); else for (uint32_t i = 0; i < n; i++) ps1_w8(d + i, B8(s + i)); }
static int cmp(uint32_t a, uint32_t b, uint32_t n, bool z) { for (; n; n--, a++, b++) { int x = B8(a), y = B8(b); if (x != y) return x - y; if (z && !x) break; } return 0; } static bool tem(uint32_t s, int k) { for (; B8(s); s++) if (B8(s) == k) return true; return false; }
N(strlen) { A(1); SAI(a[0] ? tam(a[0]) : 0); } N(strcpy) { A(2); cop(a[0], a[1], tam(a[1]) + 1); SAI(a[0]); } N(strcat) { A(2); cop(a[0] + tam(a[0]), a[1], tam(a[1]) + 1); SAI(a[0]); } N(strcmp) { A(2); SAI(cmp(a[0], a[1], -1, true)); } N(strncmp) { A(3); SAI(cmp(a[0], a[1], a[2], true)); }
N(strncpy) { A(3); uint32_t i = 0; for (; i < a[2] && B8(a[1] + i); i++) ps1_w8(a[0] + i, B8(a[1] + i)); for (; i < a[2]; i++) ps1_w8(a[0] + i, 0); SAI(a[0]); } N(strncat) { A(3); uint32_t p = a[0] + tam(a[0]), i = 0; for (; i < a[2] && B8(a[1] + i); i++) ps1_w8(p + i, B8(a[1] + i)); ps1_w8(p + i, 0); SAI(a[0]); }
N(strchr) { A(2); uint32_t p = a[0]; while (B8(p) && B8(p) != (a[1] & 255)) p++; SAI(B8(p) == (a[1] & 255) ? p : 0); } N(strrchr) { A(2); uint32_t p = a[0], r = 0; do if (B8(p) == (a[1] & 255)) r = p; while (B8(p++)); SAI(r); }
N(strpbrk) { A(2); uint32_t p = a[0]; while (B8(p) && !tem(a[1], B8(p))) p++; SAI(B8(p) ? p : 0); } N(strspn) { A(2); uint32_t p = a[0]; while (B8(p) && tem(a[1], B8(p))) p++; SAI(p - a[0]); } N(strcspn) { A(2); uint32_t p = a[0]; while (B8(p) && !tem(a[1], B8(p))) p++; SAI(p - a[0]); }
N(strtok) { A(2); static uint32_t s; uint32_t p = a[0] ? a[0] : s, r; if (!p) { SAI(0); return; } while (B8(p) && tem(a[1], B8(p))) p++; r = B8(p) ? p : 0; while (B8(p) && !tem(a[1], B8(p))) p++; if (B8(p)) ps1_w8(p++, 0); s = p; SAI(r); }
N(strstr) { A(2); uint32_t n = tam(a[1]), p = a[0], r = 0; for (;; p++) { if (!cmp(p, a[1], n, true) || !n) { r = p; break; } if (!B8(p)) break; } SAI(r); } N(toupper) { A(1); SAI(a[0] - 'a' < 26u ? a[0] - 32 : a[0]); } N(tolower) { A(1); SAI(a[0] - 'A' < 26u ? a[0] + 32 : a[0]); }
N(memcpy) { A(3); cop(a[0], a[1], a[2]); SAI(a[0]); } N(memmove) { pt_memcpy(c); } N(bcopy) { A(3); cop(a[1], a[0], a[2]); SAI(a[1]); } static void enche(uint32_t d, int v, uint32_t n) { if (!((d | n) & 3)) memset((void *)d, v, n); else for (uint32_t i = 0; i < n; i++) ps1_w8(d + i, v); }
N(memset) { A(3); enche(a[0], a[1], a[2]); SAI(a[0]); } N(bzero) { A(2); enche(a[0], 0, a[1]); SAI(a[0]); } N(memcmp) { A(3); SAI(cmp(a[0], a[1], a[2], false)); } N(bcmp) { pt_memcmp(c); } N(memchr) { A(3); uint32_t i = 0; while (i < a[2] && B8(a[0] + i) != (a[1] & 255)) i++; SAI(i < a[2] ? a[0] + i : 0); }
extern int ps1_rand(void); extern void ps1_srand(unsigned s); N(rand) { A(1); SAI(ps1_rand()); } N(srand) { A(1); ps1_srand(a[0]); NADA; } N(abs) { A(1); SAI(abs((int)a[0])); } N(atoi) { A(1); char b[64]; SAI(a[0] ? atoi(pt_texto(a[0], b, sizeof b)) : 0); }
N(qsort) { A(4); uint32_t n = a[1], z = a[2]; s_fundo++; for (uint32_t i = 1; i < n; i++) for (uint32_t j = i; j && (int)ponte_chama(a[3], a[0] + (j - 1) * z, a[0] + j * z, 0, 0) > 0; j--) for (uint32_t k = 0; k < z; k++) { uint8_t t = B8(a[0] + (j - 1) * z + k); ps1_w8(a[0] + (j - 1) * z + k, B8(a[0] + j * z + k)); ps1_w8(a[0] + j * z + k, t); } s_fundo--; NADA; }
/* printf da BIOS: os argumentos estao nos registradores e na pilha do jogo */
N(printf) {
    A(16); char f[512], l[256], um[24]; int k = 1, n = 0; pt_texto(a[0], f, sizeof f);
    for (const char *p = f; *p && n < 200; ) { if (*p != '%') { l[n++] = *p++; continue; } int i = 0; um[i++] = *p++; while (*p && !strchr("dixXoucsp%", *p) && i < 20) { if (*p == '*') { i += snprintf(um + i, 22 - i, "%d", (int)a[k++ & 15]); p++; } else if (*p != 'l' && *p != 'h') um[i++] = *p++; else p++; }
        um[i++] = *p; um[i] = 0; if (!*p) break; char t[128]; if (*p == '%') l[n++] = '%'; else if (*p == 's') n += snprintf(l + n, sizeof l - n, um, pt_texto(a[k & 15], t, sizeof t) ? t : "<NULL>"), k++; else n += snprintf(l + n, sizeof l - n, um, a[k++ & 15]); if (n > 255) n = 255; p++; }
    l[n] = 0; debugf("%s", l); SAI(n);
}
N(puts) { A(1); char b[256]; if (a[0]) debugf("%s", pt_texto(a[0], b, sizeof b)); SAI(1); } N(EnterCriticalSection) { bool v = s_critica; s_critica = true; c->gpr[2] = !v; } N(ExitCriticalSection) { A(1); s_critica = false; NADA; } N(SwEnterCriticalSection) { s_critica = true; } N(SwExitCriticalSection) { A(1); s_critica = false; NADA; }
/* rotinas de interrupcao do proprio jogo: 0 = tela, 4 a 6 = contadores. CD, GPU, DMA e som avisam pelas funcoes da biblioteca de cada um */
extern void (*bios64_contador)(int c); static uint32_t s_icb[11], s_imask = 0x7FF;
static void contador(int c) { if (s_icb[4 + c] && s_imask >> (4 + c) & 1) ponte_chama(s_icb[4 + c], 0, 0, 0, 0); }
N(InterruptCallback) { A(2); uint32_t k = a[0], v = 0; if (k < 11) { v = s_icb[k]; s_icb[k] = a[1]; bios64_contador = contador; } if (a[1] && (k == 0 ? false : k < 4 || k > 6)) debugf("ponte: InterruptCallback(%lu): o kit nao tem essa interrupcao\n", k); if (!k) { v = s_vcb[7]; s_vcb[7] = a[1]; } SAI(v); }
N(GetIntrMask) { A(1); SAI(s_imask); } N(SetIntrMask) { A(1); uint32_t v = s_imask; s_imask = a[0]; SAI(v); }
N(putc) { A(2); if (a[1] < 3) debugf("%c", (int)a[0]); SAI(a[0] & 255); } N(putchar) { A(1); debugf("%c", (int)a[0]); SAI(a[0]); } N(exit) { A(1); assertf(0, "o jogo pediu para sair (%d)", (int)a[0]); }
N(SystemError) { A(2); assertf(0, "erro de sistema do jogo: %c %d", (int)a[0], (int)a[1]); } N(GetConf) { A(3); ps1_w32(a[0], 16); ps1_w32(a[1], 4); ps1_w32(a[2], 0x801FFF00); NADA; } N(ResetEntryInt) { A(1); SAI(0); } N(HookEntryInt) { A(1); SAI(0); } 
N(SysEnqIntRP) { A(2); SAI(0); } N(SysDeqIntRP) { A(2); SAI(0); } N(GPU_cw) { A(1); SAI(0); }       /* tratadores de interrupcao e comando solto da GPU: aqui nao ha quem os siga */
N(strtol) { A(3); char b[64], *f; long v = a[0] ? strtol(pt_texto(a[0], b, sizeof b), &f, a[2]) : 0; if (a[1]) ps1_w32(a[1], a[0] ? a[0] + (f - b) : 0); SAI(v); }
static uint32_t s_bt[96]; N(GetB0Table) { A(1); SAI((uint32_t)s_bt); } N(GetC0Table) { A(1); SAI((uint32_t)s_bt); }       /* os jogos remendam a BIOS por aqui; a tabela existe, mas ninguem a segue */
/* ---------------------------------------------------------------- executaveis: o codigo tem de estar entre as imagens do JSON; aqui ele so e posto no lugar e ligado */
static uint32_t s_exe[2];
static bool exe(uint32_t nome, uint32_t e, bool traz) {
    char b[128]; CdlFILE f; uint8_t *h; if (!CdSearchFile(&f, pt_texto(nome, b, sizeof b)) || !(h = malloc(f.size + 2048))) return false; disco_setores(CdPosToInt(&f.pos), (f.size + 2047) / 2048, h); bool ok = !memcmp(h, "PS-X EXE", 8); uint32_t x[10]; for (int i = 0; ok && i < 10; i++) { const uint8_t *q = h + 16 + i * 4; x[i] = q[0] | q[1] << 8 | q[2] << 16 | (uint32_t)q[3] << 24; if (e) ps1_w32(e + i * 4, x[i]); }
    if (ok && traz) { s_exe[0] = x[0]; s_exe[1] = x[8]; ps1aot_load(x[2], h + 2048, (x[3] + 3) & ~3); } free(h); return ok;
}
static void corre(uint32_t pc, uint32_t sp, uint32_t x, uint32_t y) { ponte_liga(); traduzida(pc); s_fundo--; ps1aot_call(pc, sp ? sp : 0x801FFF00, x, y, 0, 0); s_fundo++; }
N(LoadTest) { A(2); SAI(exe(a[0], a[1], false)); } N(Load) { A(2); SAI(exe(a[0], a[1], true)); } N(Exec) { A(3); Ps1Cpu g = *c; corre(ps1_r32(a[0]), ps1_r32(a[0] + 32) + ps1_r32(a[0] + 36), a[1], a[2]); uint32_t r = c->gpr[2]; *c = g; SAI(r); }
N(LoadExec) { A(3); if (exe(a[0], 0, true)) corre(s_exe[0], a[1] + a[2], 0, 0); else debugf("ponte: LoadExec nao achou o arquivo\n"); NADA; }
/* ---------------------------------------------------------------- partida */
void ponte_init(const PonteCfg *cfg) {
    C = *cfg; ram64_init(); ps1aot_pilha_init();
#ifdef KIT_LOGO
    logo64();
#endif
    if (som_ram_pega) som_ram_pega();       /* o maior pedaco primeiro */
    tela64_init(); tela64_apaga(true); register_VI_handler(vi); s_visto = s_vb; s_pos = TICKS_READ();
    if (som_init) { som_init(&(SomCfg){ .pasta = C.som }); if (!C.xa) { int h = dfs_open("/x/xa.tab"); if (h >= 0) { dfs_close(h); C.xa = "rom:/x"; } } if (C.xa && xa64_init) xa64_init(C.xa); }
    if (C.cartao) cartao_init(C.cartao);
    ctl_init(); if (!C.disco) C.disco = "rom:/d"; disco_init(C.disco); for (int i = 0; ponte_residentes[i]; i++) {}
}
/* contador do PS1 com aviso: vence no meio da conta do jogo, como a interrupcao de la */
static timer_link_t *s_rel; static int s_tenta;
static void venceu(int o) { if (ps1aot_pede_aviso() || ++s_tenta > 20) stop_timer(s_rel); else s_rel->set = TICKS_FROM_US(200); }        /* o jogo estava dentro do kit: a saida dele ja confere os contadores; senao, tenta de novo logo */
static void agenda(uint32_t t) { if (t < TICKS_FROM_US(100)) t = TICKS_FROM_US(100); if (!s_rel) { timer_init(); s_rel = new_timer(t, TF_CONTINUOUS | TF_DISABLED, venceu); } stop_timer(s_rel); s_tenta = 0; start_timer(s_rel, t, TF_CONTINUOUS, venceu); }
extern void (*bios64_agenda)(uint32_t ticks);
void ponte_roda(void) {
    bios64_agenda = agenda;
    const char *q = C.exe ? C.exe : ponte_exe; int n; uint8_t *e = disco_carrega(q, &n); assertf(e, "ponte: o disco nao tem %s", q); const uint8_t *h = e + 16; uint32_t x[4]; for (int i = 0; i < 4; i++) x[i] = h[i * 4] | h[i * 4 + 1] << 8 | h[i * 4 + 2] << 16 | (uint32_t)h[i * 4 + 3] << 24;
    ps1aot_load(x[2], e + 2048, (n - 2048 < (int)x[3] ? n - 2048 : (int)x[3]) & ~3); free(e); for (int i = 0; ponte_residentes[i]; i++) ps1aot_bind(ponte_residentes[i]);
    ponte_liga();      /* o executavel do disco pode ser so um carregador: o programa principal se liga quando chegar na memoria */
    ps1aot_call(ponte_entrada ? ponte_entrada : x[0], ponte_pilha, 0, 0, 0, 0); assertf(0, "ponte: a funcao principal do jogo voltou");
}
