/* tela64: desenha a lista de primitivas do PS1 (OT, POLY_*, SPRT...) com o RDP do N64.
 *
 * CAMADA DO PS1: a lista e a memoria de video de 1024x512 sao da maquina original, e aqui sao lidas em execucao. Serve para o jogo aparecer na tela cedo
 * e para o que e 2D. Nao imita a GPU ponto a ponto: quem pinta e o RDP. Ver o README. */
#ifndef TELA64_H
#define TELA64_H
#include <stdbool.h>
#include <stdint.h>
#include <surface.h>
typedef struct { int16_t x, y, w, h; } Ret;
/* onde desenhar: deslocamento, recorte e, se limpa, a cor de fundo. Coordenadas da memoria de video */
typedef struct { Ret clip, janela; int16_t ox, oy; uint16_t pagina; bool limpa; uint8_t r, g, b; } Ambiente;
typedef enum { TM_DISCO, TM_VALOR, TM_PALAVRA } TmModo;      /* dados como vieram do disco; uint16 calculados pelo proprio jogo; uint16 guardados dentro de palavras de 32 bits */
void tela64_init(void);                                     /* abre o display e o rdpq. A memoria de video ocupa 1 MB: o jogo deve pedir o Expansion Pak */
void tela64_ambiente(const Ambiente *a);                    /* PutDrawEnv */
void tela64_lista(const uint32_t *ot);                      /* DrawOTag: pode ser chamada varias vezes por quadro */
void tela64_mostra24(const Ret *disp);                      /* o mesmo, com a memoria de video em 24 bits (isrgb24, usado por filmes): converte e mostra */
void tela64_mostra(const Ret *disp);                        /* PutDispEnv: fecha e mostra o quadro desenhado; os proximos usam este tamanho de tela */
void tela64_vsync(void);                                    /* chamar a cada VSync: mostra o que foi desenhado direto na tela que ja esta no ar */
void tela64_apaga(bool sim);                                /* SetDispMask(0) */
void tela64_conserva(bool sim);                             /* quadro que nao limpa o fundo comeca com a imagem anterior daquela area, como no PS1 (padrao: sim) */
void tela64_solta(void);
bool tela64_aberta(void);             /* ha um quadro em montagem */
bool tela64_e_tela(const Ret *r);     /* a regiao cai numa das telas do jogo */
extern bool tela64_copia;            /* os proximos pacotes podem mudar logo depois da chamada (DrawPrim): copia em vez de ler depois */                                    /* fecha a tela (video de outro modulo); o proximo desenho a abre de novo */
void tela64_espera(void);                                   /* DrawSync */
/* desenho nativo no meio da lista: um pacote DR_NATIVO (psyq_gpu.h) chama uma funcao na vez dele, com a tela presa no rdpq. z: z-buffer da libdragon, ou NULL */
void tela64_z(surface_t *(*z)(void));                       /* por exemplo tela64_z(display_get_zbuf) */
/* memoria de video */
void tela64_carrega(const Ret *r, const void *dados, TmModo m);
void tela64_carrega_solta(const Ret *r, const void *dados, TmModo m);  /* volta na hora: dados so podem mudar depois de tela64_espera */
void tela64_dados(void);                                    /* antes de gravar na memoria do jogo: espera a imagem que o RSP ainda le */
void tela64_guarda(const Ret *r, void *dados, TmModo m);
void tela64_move(const Ret *r, int x, int y);
void tela64_pinta(const Ret *r, uint8_t cr, uint8_t cg, uint8_t cb);
extern void (*tela64_ocioso)(void);                         /* chamada enquanto espera a tela: bom lugar para o som_passo */
extern struct Tela64Info { uint32_t pacotes, us; } tela64_info;      /* do ultimo quadro: primitivas e tempo de processador montando os comandos */
/* tamanho de um pacote de estado (DR_*) leva este bit: numeros montados pelo jogo, e nao campos r, g, b, code */
#define TELA64_ESTADO 0x80
#endif
