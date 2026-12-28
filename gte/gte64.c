/* gte64: a area de trabalho e uma funcao para cada operacao da biblioteca do PS1.
 * GTE64_FLAG (padrao 1): calcula tambem o aviso de estouro (o que gte_stflg le). Com 0, o aviso fica sempre em zero e as contas ficam mais curtas. */
#include "gte64_ops.h"
#ifndef GTE64_FLAG
#define GTE64_FLAG 1
#endif
Gte64 gte64 __attribute__((aligned(16), section(".sbss")));               /* perto do $gp: o codigo traduzido chega em cada campo com uma instrucao */
const uint8_t gte64_inv[257] = {
#include "gte64_inv.inc"
};
#define X(n, o) GTE64_FUNCAO(gte64_##n, o, GTE64_FLAG)
GTE64_LISTA(X)
