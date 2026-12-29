/* tarefa64: ver tarefa64.h. A troca em si esta em tarefa64_troca.S */
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <libdragon.h>
#include "libapi.h"
#include "tarefa64.h"
#define NTH 8
void tarefa64_troca(void **guarda, void *vai); void *tarefa64_prepara(void *topo);
static struct { void *sp; uint8_t *pilha; void (*f)(void); bool usa; } T[NTH] = { { .usa = true } }; static int s_eu; static uint32_t s_solta;
/* pilha de linha fechada por ela mesma so pode ser devolvida depois de sair dela */
static void limpa(void) { for (int i = 1; i < NTH; i++) if (s_solta >> i & 1 && i != s_eu && !T[i].usa) { free(T[i].pilha); T[i].pilha = NULL; s_solta &= ~(1u << i); } }
void tarefa64_entra(void) { limpa(); T[s_eu].f(); T[s_eu].usa = false; s_solta |= 1u << s_eu; ChangeTh(0xFF000000); abort(); }      /* no PS1, voltar da funcao de uma linha e erro: aqui ela so acaba */
long OpenTh(long (*f)(void), unsigned long sp, unsigned long gp) {
    limpa(); for (int i = 1; i < NTH; i++) if (!T[i].usa && !(s_solta >> i & 1)) {
        uint8_t *p = T[i].pilha ? T[i].pilha : malloc(TAREFA64_PILHA + 16); if (!p) { debugf("tarefa64: sem memoria para a pilha de mais uma linha (%d KB): o jogo pediu e ela nao abriu\n", TAREFA64_PILHA / 1024); return -1; }
        T[i].pilha = p; T[i].f = (void (*)(void))f; T[i].usa = true; T[i].sp = tarefa64_prepara((void *)(((uintptr_t)p + TAREFA64_PILHA) & ~(uintptr_t)15)); return 0xFF000000 | i;
    }
    return -1;
}
/* pilha da linha i (NULL: nao tem). Depois da ultima, *t = 0 */
uint8_t *tarefa64_pilha(int i, int *t) { *t = i < NTH ? TAREFA64_PILHA : 0; return i < NTH ? T[i].pilha : NULL; }
int CloseTh(long t) { int i = t & 0xFFFF; if (i < 1 || i >= NTH || !T[i].usa) return 0; T[i].usa = false; s_solta |= 1u << i; limpa(); return 1; }
int ChangeTh(long t) { int i = t & 0xFFFF, eu = s_eu; if (i >= NTH || !T[i].usa || i == eu) return 0; s_eu = i; tarefa64_troca(&T[eu].sp, T[i].sp); limpa(); return 1; }
unsigned long GetGp(void) { return 0; }                     /* o $gp e um so no programa inteiro */
unsigned long GetSp(void) { return (unsigned long)(uintptr_t)__builtin_frame_address(0); }
