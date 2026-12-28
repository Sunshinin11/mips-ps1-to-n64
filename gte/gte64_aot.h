/* gte64_aot: o que gte_ops.c (gerado por translate.py) inclui. Ver "GTE no codigo traduzido" no README. */
#ifndef GTE64_PS1
#error "o codigo traduzido usa os campos na ordem do PS1: compile tudo com -DGTE64_PS1"
#endif
#include "gte64_ops.h"
uint32_t gte64_salva[8] __attribute__((section(".sbss"))); uint64_t gte64_pilha[256];                     /* 2 KB: a interrupcao da libdragon tambem guarda os registradores aqui */
/* os poucos campos em que escrever ou ler faz uma conta */
void gte64_f_mtc28(void) { gte64_mtc(28, gte64.d[28]); }
void gte64_f_mfc28(void) { gte64.d[28] = gte64_mfc(28); }
void gte64_f_mtc30(void) { gte64_mtc(30, gte64.d[30]); }
void gte64_f_ctc31(void) { gte64_ctc(31, gte64.c[31]); }
