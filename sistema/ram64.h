/* ram64: para jogo decompilado que usa enderecos fixos do PS1 (0x80194000, scratchpad em 0x1F800000). Com KIT_RAM_PS1 = 1 no Makefile o programa do N64 e
 * ligado acima dos 2 MB do PS1, que ficam livres para o jogo nos enderecos de sempre. Pede o Expansion Pak. */
#ifndef RAM64_H
#define RAM64_H
#include <stdint.h>
extern uint8_t ram64_rapida[];     /* onde fica de verdade a memoria rapida do PS1 (1F800000) */
void ram64_init(void);      /* primeira coisa do main */
#endif
