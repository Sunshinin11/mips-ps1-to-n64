/* filme64: toca um video feito por filme.py. A tela do jogo tem de estar fechada (display_close) antes, e o jogo a reabre depois.
 * A imagem tem 256 colunas e a tela tambem: quem estica para a TV e a saida de video, sem custo. Precisa de som64.c. */
#ifndef FILME64_H
#define FILME64_H
#include <stdbool.h>
/* base: "rom:/v/NOME", sem extensao. pula: devolve true quando o jogador quer pular; NULL = Start ou A. Devolve false se o video nao existe */
bool filme64_toca(const char *base, bool (*pula)(void));
extern int filme64_quadros, filme64_ms;     /* do ultimo video: quadros mostrados e tempo gasto */
bool filme64_no_setor(int setor);                    /* toca o filme que o jogo leria a partir deste setor do CD; false = nao ha */
#endif
