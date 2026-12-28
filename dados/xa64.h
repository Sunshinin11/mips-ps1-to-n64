/* xa64: musicas e falas do disco, pelo endereco que o jogo ja usa (setor, arquivo e canal). Precisa de som64.c.
 * Junto com psyq64.c nao e preciso chamar nada alem de xa64_init: CdControl(CdlReadS...) cai aqui sozinho. */
#ifndef XA64_H
#define XA64_H
#include <stdbool.h>
void xa64_init(const char *pasta);                  /* saida do xa.py na ROM, ex.: "rom:/x" */
bool xa64_toca(int setor, int arquivo, int canal);  /* arquivo ou canal -1 = qualquer */
void xa64_para(void);
void xa64_volume(float v);                          /* 0 a 1 */
int  xa64_setor(void);                              /* em que setor do disco a gravacao estaria agora; -1 = acabou ou nao toca */
#endif
