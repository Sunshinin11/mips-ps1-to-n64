/* ponte64: o jogo traduzido por ps1aot.py chama as bibliotecas do PS1 e quem responde sao os modulos do kit (som, disco, cartao, controle, tela...).
 * translate.py escreve ponte_nat.c com a ligacao de cada funcao que o jogo usa, quando o JSON tem "ponte". O programa inteiro do port pode ser so:
 *     int main(void) { ponte_init(&(PonteCfg){ .cartao = "ABCD" }); ponte_roda(); } */
#ifndef PONTE64_H
#define PONTE64_H
#include <stdint.h>
#include <stdbool.h>
#include "ps1aot.h"
typedef struct {
    const char *disco;              /* pasta feita por sistema/disco; NULL = "rom:/d" */
    const char *som, *xa;           /* saidas de som/vab.py e dados/xa.py; NULL = nao ha */
    const char *cartao;             /* codigo de 4 letras do save */
    const char *exe;                /* nome do executavel dentro do disco; NULL = o do JSON */
    int setores;                    /* setores entregues por quadro a quem le em CdReadyCallback; 0 = pelo relogio, na velocidade do leitor do PS1. Um numero maior carrega mais depressa, mas o jogo pode contar com a velocidade certa nos filmes */
} PonteCfg;
void ponte_init(const PonteCfg *c);
void ponte_roda(void);                                                  /* carrega o executavel, liga o codigo e entra nele */
void ponte_liga(void);                                                  /* liga os modulos que o jogo acabou de carregar. Ja e chamada sozinha */
uint32_t ponte_chama(uint32_t f, uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3);      /* do C para uma funcao do jogo, guardando os registradores */
extern struct { uint32_t quadros, telas, avisos, modulos, carregados, soltos, desenhados; } ponte_info;
extern void (*ponte_quadro)(void);                                      /* se houver, e chamada a cada tela de 1/60 s */
#endif
