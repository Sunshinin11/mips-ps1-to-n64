/* de uso interno: o que as funcoes geradas em ponte_nat.c usam */
#include <libdragon.h>
#include <string.h>
#include <alloca.h>
#pragma GCC diagnostic ignored "-Wint-conversion"
#pragma GCC diagnostic ignored "-Wincompatible-pointer-types"
#pragma GCC diagnostic ignored "-Wint-to-pointer-cast"
#pragma GCC diagnostic ignored "-Wpointer-to-int-cast"
#pragma GCC diagnostic ignored "-Wunused-value"
#include "ponte64.h"
#include "libapi.h"
#include "libetc.h"
#include "libpad.h"
#include "libtap.h"
#include "libgun.h"
#include "libcomb.h"
#include "libsio.h"
#include "libcd.h"
#include "libds.h"
#include "libspu.h"
#include "libsnd.h"
#include "libpress.h"
#include "libmcrd.h"
#include "libmcx.h"
#include "mcgui.h"
#include "libgte.h"
typedef struct { const char *nome; const uint32_t *orig, *ass; int n, na; const uint32_t *tab; uint8_t *cod; uint32_t t; bool fixo; } PtModulo;     /* tab, cod e t: so enquanto esta carregado. fixo: imagem sempre presente, com o codigo dentro do programa */
typedef struct { uint32_t a, n; uint8_t *t; } PtCru;
void pt_entra(Ps1Cpu *c, uint32_t *a, int n); void pt_sai(Ps1Cpu *c, uint32_t r, bool tem);
void pt_traz(void *d, uint32_t a, const char *f, int tam, int n), pt_leva(uint32_t a, const void *d, const char *f, int tam, int n);       /* estruturas, campo a campo */
void *pt_cru(PtCru *c, uint32_t a, int n); void pt_cru_fim(PtCru *c, bool sai);         /* bytes: na ordem do disco enquanto o modulo trabalha */
const char *pt_texto(uint32_t a, char *b, int max); uint32_t pt_devolve_texto(const char *t), pt_devolve(const void *d, const char *f, int tam);
void *pt_volta(char tipo, uint32_t f); uint32_t pt_quem(char tipo, void *f);            /* funcao do jogo <-> funcao que o modulo pode chamar */
int pt_tira(uint32_t a, int n), pt_vh(uint32_t a), pt_vbh(uint32_t a), pt_vb(int banco, int n);                                                                  /* tamanho do cabecalho de um banco VAB */
#define PT_ESTR(k, z, q) int n##k = (q); void *p##k = a[k] && n##k > 0 ? memset(alloca((z) * n##k + 8), 0, (z) * n##k) : NULL;
#define PT_GUARDA(k, z) void *g##k = p##k ? memcpy(alloca((z) * n##k + 8), p##k, (z) * n##k) : NULL;
