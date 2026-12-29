/* laco64: lacos de desenho do jogo no RSP. O microcodigo e a tabela laco64_t sao gerados por laco.py. */
#ifndef LACO64_H
#define LACO64_H
#include <stdint.h>
typedef struct { uint8_t reg; int16_t lo, hi; uint8_t passo, grava; } LacoArea;     /* memoria que o laco toca, a partir de um registrador: de lo ate hi + voltas * passo */
typedef struct { uint8_t micro, comando, conta; uint32_t sai; uint8_t luz; LacoArea a[8]; } Laco64;
extern const Laco64 laco64_t[];
extern uint32_t laco64_r[], laco64_c[];
int laco64(int n);              /* 1 = feito no RSP (laco64_r tem os registradores da saida); 0 = a CPU faz */
void laco64_confere(void);      /* -DLACO_CONFERE: compara com o que a CPU acabou de fazer */
#endif
