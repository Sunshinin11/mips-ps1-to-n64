/* Apoio em execucao do codigo traduzido por ps1aot.py. */
#pragma once
#include <stdint.h>
#include <stdbool.h>

/* Registradores do jogo na passagem entre o assembly e o C */
typedef struct { uint32_t gpr[32], pc; } Ps1Cpu;
extern Ps1Cpu ps1aot_cpu;

/* Memoria do jogo nos enderecos do PS1: RAM em 0x80000000 (2 MB) e scratchpad em 0x1F800000 (uma pagina no TLB).
 * O programa do N64 precisa estar ligado acima da RAM do jogo (ver examples/hello/Makefile). */
void ps1aot_init(void);
/* As interrupcoes do N64 deixam de usar a pilha do jogo (ps1aot_init ja chama; quem usa ram64_init chama depois dela). */
void ps1aot_pilha_init(void);
/* O jogo esta num laco que so le memoria, esperando um aviso: o port pode por aqui o que no PS1 vinha por interrupcao. A ponte ja tem a dela. */
void ps1aot_gira(void);
/* A interrupcao de tela pegou o jogo no meio de uma conta dele: quem a trata chama ps1aot_pede_aviso() e, na saida dela, ps1aot_aviso roda antes de o jogo seguir, com todos os
 * registradores guardados. So vale quando devolve true: codigo do jogo em execucao, fora das passagens entre ele e o C. */
bool ps1aot_pede_aviso(void);
void ps1aot_aviso(uint32_t *rascunho);
/* O jogo leu ou escreveu direto num registrador do PS1 (1F801000 a 1F801FFF). r: os 32 registradores dele; devolve onde continuar. ponte/aparelho64.c atende. */
uint32_t ps1aot_aparelho(uint32_t *r, uint32_t pc, uint32_t causa);
/* Copia dados do disco (little-endian) para a RAM do jogo; dst e size multiplos de 4. */
void ps1aot_load(uint32_t dst, const void *src, uint32_t size);
/* Liga uma imagem: a primeira palavra de cada funcao passa a guardar o endereco do codigo traduzido. Chamar sempre
 * depois de (re)carregar a imagem na RAM do jogo. */
void ps1aot_bind(const uint32_t *table);
/* Chama uma funcao do jogo pelo endereco original. sp: pilha do jogo. Devolve $v0. */
uint32_t ps1aot_call(uint32_t address, uint32_t sp, uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3);

/* A RAM guarda palavras em big-endian: bytes e meias-palavras ficam em endereco trocado. */
static inline uint8_t  ps1_r8 (uint32_t a) { return *(volatile uint8_t *)(a ^ 3u); }
static inline uint16_t ps1_r16(uint32_t a) { return *(volatile uint16_t *)(a ^ 2u); }
static inline uint32_t ps1_r32(uint32_t a) { return *(volatile uint32_t *)a; }
static inline void ps1_w8 (uint32_t a, uint8_t v)  { *(volatile uint8_t *)(a ^ 3u) = v; }
static inline void ps1_w16(uint32_t a, uint16_t v) { *(volatile uint16_t *)(a ^ 2u) = v; }
static inline void ps1_w32(uint32_t a, uint32_t v) { *(volatile uint32_t *)a = v; }
