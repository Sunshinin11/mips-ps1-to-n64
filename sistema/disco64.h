/* disco64: os arquivos do disco de PS1 dentro da ROM, por nome ou por setor. O leitor de CD nao e imitado: cada pedido vira uma leitura do cartucho. */
#ifndef DISCO64_H
#define DISCO64_H
#include <stdint.h>
#include <stdbool.h>
typedef struct { uint32_t lba, tam, so_nome; const char *nome; } DiscoArq;      /* so_nome: musica ou video do disco; o nome e o setor existem, os dados estao em outro lugar */
void disco_init(const char *pasta);                                 /* saida da ferramenta disco, ex.: "rom:/d" */
const DiscoArq *disco_acha(const char *nome);                       /* aceita "\\DIR\\ARQ.BIN;1", "cdrom:DIR/ARQ.BIN"...; NULL se nao ha */
const DiscoArq *disco_no_setor(uint32_t lba);                       /* de quem e este setor */
int disco_le(const DiscoArq *a, void *dst, uint32_t pos, uint32_t n);   /* bytes lidos; para no fim do arquivo */
int disco_setores(uint32_t lba, int n, void *dst);                  /* setores de 2048, como o jogo pedia ao CD; o que nao existe vem zerado. Devolve quantos existiam */
void *disco_carrega(const char *nome, int *tam);                    /* arquivo inteiro em memoria nova (malloc) */
extern void (*disco_espera)(void);                                  /* chamada entre blocos: ponha aqui o som_enche() */
#endif
