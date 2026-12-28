/* gte64_lote: transforma e projeta varios pontos de uma vez. Usa a matriz, a posicao, a tela e o H que ja estao carregados (gte_SetRotMatrix, SetTransMatrix,
 * SetGeomOffset, SetGeomScreen) e da os mesmos numeros que gte_rtps, sem passar pela area de trabalho a cada ponto. Serve para malha: um ponto usado por varias
 * faces e calculado uma vez so. */
#ifndef GTE64_LOTE_H
#define GTE64_LOTE_H
#include "gte64.h"
typedef struct { int16_t x, y; uint16_t z; uint8_t estouro, resto; } G64Ponto;      /* x, y na tela; z como em gte_stsz; estouro: 1 = o PS1 avisaria (ponto perto demais ou fora da faixa) */
/* v: pontos de 3 int16 (x, y, z), um a cada "passo" bytes (8 para SVECTOR) */
void gte64_lote(G64Ponto *o, const void *v, int n, int passo);
/* o dobro da area de cada triangulo na tela (gte_nclip): positivo = de frente. t: tres indices por triangulo. Devolve quantos estao de frente e poe os numeros deles em "frente" */
int gte64_frente(const G64Ponto *p, const uint16_t *t, int n, uint16_t *frente);
#endif
