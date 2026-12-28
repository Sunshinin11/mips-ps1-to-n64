/* controle64: controle do N64 no lugar do controle do PS1. O jogo recebe os botoes na ordem dele; quem fala com o hardware e o SDK. */
#ifndef CONTROLE64_H
#define CONTROLE64_H
#include <stdint.h>
#include <stdbool.h>
/* bits do PS1, como em PadRead() da libetc (1 = apertado) */
enum { PS_L2 = 1, PS_R2 = 2, PS_L1 = 4, PS_R1 = 8, PS_TRI = 16, PS_CIR = 32, PS_CRU = 64, PS_QUA = 128, PS_SEL = 256, PS_L3 = 512, PS_R3 = 1024, PS_START = 2048, PS_CIMA = 4096, PS_DIR = 8192, PS_BAIXO = 16384, PS_ESQ = 32768 };
/* que botao do PS1 cada botao do N64 aperta; pode somar varios. Zerado = o mapa padrao */
typedef struct { uint16_t a, b, z, l, r, start, c_cima, c_baixo, c_esq, c_dir; bool analogico; } CtlMapa;   /* analogico: a alavanca vai como alavanca do DualShock, e nao como direcional */
extern const CtlMapa ctl_padrao;
void ctl_init(void);
void ctl_mapa(int porta, const CtlMapa *m);
void ctl_passo(void);                               /* uma vez por quadro */
uint16_t ctl_botoes(int porta);                     /* porta 0 a 3 */
bool ctl_ligado(int porta);
int  ctl_pacote(int porta, uint8_t p[8]);           /* os bytes que o PS1 receberia (FF se desligado); devolve quantos valem: 4 ou 8 */
void ctl_vibra(int porta, int ms);                  /* Rumble Pak; 0 para */
#endif
