/* seq64: ver seq64.h e o README */
#include <math.h>
#include <string.h>
#include "som64.h"
#include "seq64.h"
typedef struct { const uint8_t *ini, *p, *volta, *fim; int res, banco, vezes, resta, laco; int falta; float passo, passo0, resto, ritmo, ve, vd, alvo, taxa; uint8_t estado, canal, nrpn, nlsb, nq, rpn[2], rq, prog[16], vol[16], pan[16]; bool usado, toca, pausa, lendo, preso, pula; uint16_t mudos; int8_t prox; float pa, pt; const uint8_t *corte; } Seq;
typedef struct { int8_t s; uint8_t canal, prog, tom, nota, vel, pan, prior; int8_t banco; bool presa; uint32_t idade; } SVoz;
static Seq S[SEQ_MAX]; static SVoz V[SOM_VOZES]; static uint32_t s_quais = 0xFFFFFF, s_idade; static bool s_pedal, s_ini; static void (*s_marca)(int, int);
static int b16(const uint8_t *p) { return p[0] << 8 | p[1]; }
static uint32_t var(Seq *q) { uint32_t v = 0; uint8_t b; do { if (q->p >= q->fim) return 0; b = *q->p++; v = v << 7 | (b & 127); } while (b & 128); return v; }

/* decimos de tique por quadro. A libsnd arredonda as batidas por minuto e depois o passo: a musica toca um pouco fora do que esta escrito, e aqui tambem */
static float andamento(int res, int us, bool perto) { int b = 60000000 / us + (perto && 60000000 % us > us / 2), t = res * b * 10; if (t <= 0) return 1; return t < 3600 ? 1.0f / (36000 / (res * b) + 1) : t / 3600 + (t % 3600 > 1800); }
static void inicio(Seq *q) { q->p = q->volta = q->ini; q->laco = 0; q->lendo = q->preso = false; q->estado = q->nrpn = q->nq = q->rq = 0; q->falta = var(q) * 10; q->volta = q->p; }
static int abre(const uint8_t *res, const uint8_t *dados, const uint8_t *fim, int banco) {
    if (!s_ini) { s_ini = true; for (int i = 0; i < SOM_VOZES; i++) V[i].s = -1; }
    for (int i = 0; i < SEQ_MAX; i++) if (!S[i].usado) {
        Seq *q = &S[i]; memset(q, 0, sizeof *q); int t = res[2] << 16 | res[3] << 8 | res[4]; q->res = b16(res); if (!q->res || !t) return -1;
        q->passo0 = q->passo = andamento(q->res, t, true); q->ini = dados; q->fim = fim; q->banco = banco; q->ritmo = 1; q->ve = q->vd = 127; q->usado = true; q->prox = -1;
        for (int c = 0; c < 16; c++) q->prog[c] = c, q->vol[c] = 127, q->pan[c] = 64;
        return i;
    }
    return -1;
}
int seq_abre(const void *d, int banco) { const uint8_t *b = d; return memcmp(b, "pQES", 4) || b[7] != 1 ? -1 : abre(b + 8, b + 15, (const uint8_t *)UINTPTR_MAX, banco); }
int seq_abre_sep(const void *d, int banco, int n) {
    const uint8_t *b = d; if (memcmp(b, "pQES", 4) || b16(b + 4)) return -1;
    for (b += 6;; n--) { uint32_t t = (uint32_t)b16(b + 9) << 16 | b16(b + 11); if (!n) return abre(b + 2, b + 13, b + 13 + t, banco); b += 13 + t; }
}
static bool da(const SVoz *v, int s, int banco, int prog) { return v->s == s && v->banco == banco && v->prog == prog; }
static void solta(int i) { if (s_pedal) som_queda(1u << i, 31); som_solta(1u << i); V[i].presa = false; }
static void cala(int s) { for (int i = 0; i < SOM_VOZES; i++) if (V[i].s == s) { if (V[i].presa) solta(i); V[i].s = -1; } }
void seq_fecha(int s) { if (s < 0 || s >= SEQ_MAX) return; cala(s); S[s].usado = S[s].toca = false; }
void seq_toca(int s, int n) { if (s < 0 || s >= SEQ_MAX || !S[s].usado) return; cala(s); Seq *q = &S[s]; q->vezes = n; q->resta = n; q->passo = q->passo0; q->resto = 0; q->toca = true; q->pausa = false; q->pt = 0; q->corte = NULL; inicio(q); }
void seq_para(int s) { if (s < 0 || s >= SEQ_MAX) return; S[s].toca = false; cala(s); }
void seq_pausa(int s, bool sim) { if (s < 0 || s >= SEQ_MAX) return; S[s].pausa = sim; if (sim) cala(s); }
bool seq_tocando(int s) { return s >= 0 && s < SEQ_MAX && S[s].toca && !S[s].pausa; }
void seq_ritmo(int s, float x) { if (s >= 0 && s < SEQ_MAX) S[s].ritmo = x; }
void seq_vozes(uint32_t m) { s_quais = m; }
void seq_marca(void (*f)(int, int)) { s_marca = f; }

/* ---------------------------------------------------------------- notas */
/* a mesma escolha da libsnd: voz parada; senao a de menor prioridade, depois a mais baixa, depois a mais antiga */
static int escolhe(int prior) {
    int m = -1, mp = prior, me = 0x10000; uint32_t mi = 0;
    for (int i = 0; i < SOM_VOZES; i++) if (s_quais >> i & 1) {
        if (!som_estado(i)) return i;
        int p = V[i].s < 0 ? 127 : V[i].prior, e = som_envelope(i); uint32_t d = s_idade - V[i].idade;
        if (p < mp || (p == mp && (e < me || (e == me && d > mi)))) { mp = p; me = e; mi = d; m = i; }
    }
    return m;
}
static void volume(const Seq *q, int i, int c) { const SVoz *v = &V[i]; som_ajusta(i, v->banco, v->prog, v->tom, (float)(v->vel * q->vol[c] / 127), q->pan[c], q->ve / 127, q->vd / 127); }
static void nota(int s, int n, int vel) {
    Seq *q = &S[s]; int c = q->canal, pr = q->prog[c]; if (vel && q->mudos >> c & 1) return;
    if (!vel) { for (int i = 0; i < SOM_VOZES; i++) if (V[i].presa && V[i].nota == n && da(&V[i], s, q->banco, pr)) solta(i); return; }
    for (int t = 0; t < 16; t++) {
        const uint8_t *d = som_tom_dados(q->banco, pr, t); if (!d) break; if (n < d[6] || n > d[7]) continue;
        int i = escolhe(d[0]); if (i < 0) continue;
        if (som_toca_nota(i, q->banco, pr, t, n, 0, vel * q->vol[c] / 127, q->pan[c]) < 0) continue;
        V[i] = (SVoz){ s, c, pr, t, n, vel, q->pan[c], d[0], q->banco, true, ++s_idade }; if (q->ve != 127 || q->vd != 127) volume(q, i, c);
    }
}
static void refaz(int s) { for (int i = 0; i < SOM_VOZES; i++) if (V[i].s == s && som_estado(i)) volume(&S[s], i, V[i].canal); }
/* na libsnd a troca de volume ou posicao num canal pega todas as notas do mesmo programa, mesmo as de outro canal */
static void canal(int s) { Seq *q = &S[s]; for (int i = 0; i < SOM_VOZES; i++) if (da(&V[i], s, q->banco, q->prog[q->canal]) && som_estado(i)) volume(q, i, q->canal); }
void seq_volume(int s, int e, int d) { if (s < 0 || s >= SEQ_MAX) return; S[s].ve = e > 127 ? 127 : e; S[s].vd = d > 127 ? 127 : d; S[s].taxa = 0; refaz(s); }
void seq_desliza(int s, int v, float t) { if (s < 0 || s >= SEQ_MAX) return; Seq *q = &S[s]; q->alvo = v; if (t <= 0) seq_volume(s, v, v); else q->taxa = (v - (q->ve > q->vd ? q->ve : q->vd)) / t; }
/* a conta da libsnd, com os arredondamentos dela: o tom anda em degraus de 1/16 de semitom */
static void dobra(int s, int v) {
    Seq *q = &S[s]; v -= 64;
    for (int i = 0; i < SOM_VOZES; i++) if (da(&V[i], s, q->banco, q->prog[q->canal]) && som_estado(i)) {
        const uint8_t *d = som_tom_dados(V[i].banco, V[i].prog, V[i].tom); if (!d) continue;
        int st = 0, f = 0; if (v > 0) st = v * d[13] / 63, f = v * d[13] % 63 * 2; else if (v < 0) st = v * d[12] / 64 - 1, f = v * d[12] % 64 * 2 + 127;
        som_dobra(i, st + ((f + d[5]) / 8 - d[5] / 8) / 16.0f);
    }
}

/* ---------------------------------------------------------------- leitura */
/* a musica muda um atributo do instrumento; vale a partir da proxima nota. Os numeros sao os da libsnd (DE_PRIORITY = 0...) */
static void atributo(Seq *q, int t, int n, int v) {
    uint8_t *d = (uint8_t *)som_tom_dados(q->banco, q->prog[q->canal], t); if (!d) return;
    static const uint8_t onde[4] = { 0, 1, 6, 7 }; if (n < 4) { d[onde[n]] = v; return; }          /* prioridade, modo, nota minima e maxima */
    if (n == 16) { som_eco_forca(v / 127.f, v / 127.f); return; }
    if (n > 12) return;                                                     /* vibrato, portamento e tipo do eco: nao */
    unsigned a = d[16] | d[17] << 8, b = d[18] | d[19] << 8;
    switch (n) {
    case 4: case 5: a = (a & 0xFF) | (v & 127) << 8 | (n & 1) << 15; break;
    case 6: a = (a & 0xFF0F) | (v & 15) << 4; break;
    case 7: a = (a & 0xFFF0) | (v & 15); break;
    case 8: case 9: b = (b & 0x603F) | (v & 127) << 6 | (n & 1) << 15; break;
    case 10: case 11: b = (b & 0xFFE0) | (v & 31); break;
    case 12: if (v) b = (b & 0xBFFF) | (v >= 64) << 14; break;
    }
    b &= 0xDFDF;                                                            /* a libsnd esquece de devolver a queda exponencial; igual aqui */
    d[16] = a; d[17] = a >> 8; d[18] = b; d[19] = b >> 8;
}
static void controle(int s, int n, int v) {
    Seq *q = &S[s]; int c = q->canal;
    switch (n) {
    case 0: q->banco = v; break;
    case 7: q->vol[c] = v; canal(s); break;
    case 10: q->pan[c] = v; canal(s); break;
    case 11: som_volume_programa(q->banco, q->prog[c], v); canal(s); break;
    case 64: s_pedal = v >= 64; break;                                     /* no PS1 encurta a queda das notas */
    case 91: som_eco_forca(v / 127.f, v / 127.f); break;
    case 6:                                                                /* quantas vezes repetir, ou o valor do atributo escolhido por 100/101 ou 98/99 */
        if (q->lendo && !q->preso) { q->laco = v; q->preso = true; }
        else if (q->rq == 2) { q->rq = 0; if (!q->rpn[0] && !q->rpn[1]) for (int t = 0; t < 16; t++) { uint8_t *d = (uint8_t *)som_tom_dados(q->banco, q->prog[c], t); if (!d) break; d[12] = d[13] = v & 127; } }      /* alcance da dobra de tom */
        else if (q->nq == 2) { q->nq = 0; if (q->nrpn == 16) for (int t = 0; t < 16; t++) atributo(q, t, q->nlsb, v); else atributo(q, q->nrpn, q->nlsb, v); }
        break;
    case 98:
        if (q->lendo && !q->preso) { q->laco = v; q->preso = true; } else if (q->nrpn != 30 && q->nrpn != 20) { q->nlsb = v; q->nq++; }
        if (q->nrpn == 40 && s_marca) s_marca(s, v);
        break;
    case 100: q->rpn[0] = v; q->rq++; break;
    case 101: q->rpn[1] = v; q->rq++; break;
    case 99: q->nrpn = v;
        if (v == 20) { q->lendo = true; }                                   /* daqui para a frente repete; o 98 seguinte diz quantas vezes */
        else if (v == 30) { if (!q->laco) q->preso = false; else if (q->laco >= 127) q->p = NULL; else if (--q->laco) q->pula = true; else q->preso = false; }
        else q->nq++;
        break;
    case 121: s_pedal = false; q->prog[c] = c; q->vol[c] = 127; q->pan[c] = 64; break;
    }
}
/* fim da musica: se o jogo ligou outra a ela, comeca a outra */
static void acaba(int s) { Seq *q = &S[s]; int n = q->prox; q->toca = false; cala(s); if (n >= 0 && S[n].usado) seq_toca(n, S[n].vezes); }
static void evento(int s) {
    Seq *q = &S[s]; if (q->p >= q->fim || (q->corte && q->p >= q->corte)) { acaba(s); return; }
    int b = *q->p; if (b & 128) { q->p++; if (b < 0xF0) q->canal = b & 15; q->estado = b & 0xF0; }
    int a = *q->p++, v; bool antes = false;
    switch (q->estado) {
    case 0x90: nota(s, a, *q->p++); break;
    case 0x80: nota(s, a, 0); q->p++; break;
    case 0xA0: q->p++; break;
    case 0xB0: v = *q->p++; antes = a == 99 && v == 20; controle(s, a, v); break;
    case 0xC0: q->prog[q->canal] = a; break;
    case 0xE0: dobra(s, *q->p++); break;                                    /* so a metade alta conta, e so nas notas que ja soam */
    case 0xF0:
        if (a == 0x51) { int t = q->p[0] << 16 | q->p[1] << 8 | q->p[2]; q->p += 3; if (t) q->passo = andamento(q->res, t, false);        /* no meio da musica a libsnd corta em vez de arredondar */ }
        else if (a == 0x2F) { if (!q->vezes || --q->resta > 0) { int f = q->falta; inicio(q); q->falta += f; } else acaba(s); return; }
        break;
    default: q->toca = false; return;                                       /* arquivo estragado */
    }
    if (!q->p) { q->p = q->volta; return; }                                  /* volta do laco, sem espera */
    q->falta += var(q) * 10; if (antes) q->volta = q->p; if (q->pula) { q->pula = false; q->p = q->volta; }
}
void seq_passo(int n) {
    for (int s = 0; s < SEQ_MAX; s++) {
        Seq *q = &S[s]; if (!q->toca || q->pausa) continue;
        if (q->taxa) { float d = q->taxa * n / 60, m = (q->ve > q->vd ? q->ve : q->vd) + d; if (d > 0 ? m >= q->alvo : m <= q->alvo) seq_volume(s, q->alvo, q->alvo); else { q->ve += d; q->vd += d; if (q->ve < 0) q->ve = 0; if (q->vd < 0) q->vd = 0; refaz(s); } }
        if (q->pt) { q->passo += q->pt * n; if (q->pt > 0 ? q->passo >= q->pa : q->passo <= q->pa) q->passo = q->pa, q->pt = 0; }
        float a = n * q->passo * q->ritmo + q->resto; int k = (int)a; q->resto = a - k; q->falta -= k;
        for (int k = 0; q->toca && q->falta <= 0 && k < 4096; k++) evento(s);        /* o limite so pega um laco vazio */
    }
}
/* ---- o que so a libsnd completa usa */
#define BOM(s) ((s) >= 0 && (s) < SEQ_MAX && S[s].usado)
void seq_andamento(int s, int bpm, float seg) { if (!BOM(s) || bpm <= 0) return; Seq *q = &S[s]; q->pa = andamento(q->res, 60000000 / bpm, true); if (seg <= 0) q->passo = q->pa, q->pt = 0; else q->pt = (q->pa - q->passo) / (seg * 60); }
void seq_vezes(int s, int n) { if (BOM(s)) S[s].vezes = S[s].resta = n; }
void seq_depois(int s, int outra) { if (BOM(s)) S[s].prox = outra; }
void seq_mudos(int s, uint16_t m) { if (BOM(s)) S[s].mudos = m; }
uint16_t seq_quais_mudos(int s) { return BOM(s) ? S[s].mudos : 0; }
const void *seq_ponto(int s) { return BOM(s) ? S[s].p : NULL; }
void seq_vai(int s, const void *p, const void *ate) { if (!BOM(s)) return; cala(s); S[s].p = p; S[s].falta = 0; S[s].corte = ate; }
void seq_le_volume(int s, int *e, int *d) { *e = BOM(s) ? S[s].ve : 0; *d = BOM(s) ? S[s].vd : 0; }
