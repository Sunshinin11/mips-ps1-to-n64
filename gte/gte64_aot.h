/* gte64_aot: o que gte_ops.c (gerado por translate.py) inclui. Ver "GTE no codigo traduzido" no README. */
#ifndef GTE64_PS1
#error "o codigo traduzido usa os campos na ordem do PS1: compile tudo com -DGTE64_PS1"
#endif
#include "gte64_ops.h"
uint32_t gte64_salva[24] __attribute__((section(".sbss")));                /* 0 a 2: $sp e $ra do jogo; 4 e 5: $lo e $hi; 7: topo da pilha das contas; 8 em diante: os registradores de rascunho que o jogo ainda vai ler */
/* A pilha das contas. O cache de dados tem 8 KB e cada endereco so cabe num lugar dele: se a pilha, a area de trabalho (gte64) e o scratchpad (no comeco
 * dos 8 KB) caissem juntos, um expulsaria o outro a cada conta. O topo e escolhido na partida para ficar encostado em gte64, longe do scratchpad. */
static uint64_t s_pilha[2048 + 128];                                         /* 8 KB uteis: a interrupcao da libdragon tambem guarda os registradores aqui */
static void __attribute__((constructor)) gte64_arruma(void) {
    uint32_t g = (uint32_t)&gte64 & 0x1FFF, alvo = g >= 0x600 ? g : g + 0x320, a = (uint32_t)s_pilha + 8192;
    gte64_salva[7] = (a + ((alvo - a) & 0x1FFF)) & ~15u;
}
/* os poucos campos em que escrever ou ler faz uma conta */
void gte64_f_mtc28(void) { gte64_mtc(28, gte64.d[28]); }
void gte64_f_mfc28(void) { gte64.d[28] = gte64_mfc(28); }
void gte64_f_mtc30(void) { gte64_mtc(30, gte64.d[30]); }
void gte64_f_ctc31(void) { gte64_ctc(31, gte64.c[31]); }
