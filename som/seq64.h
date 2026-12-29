/* seq64: musica em sequencia do PS1 (SEQ e SEP) tocada pelo som64. O arquivo entra como esta no disco: sao so notas, sem amostra.
 * As contas de volume, tom e escolha de voz sao as da libsnd; quem faz o som e o mixer no RSP. */
#ifndef SEQ64_H
#define SEQ64_H
#include <stdint.h>
#include <stdbool.h>
#define SEQ_MAX 16                      /* sequencias abertas ao mesmo tempo (cada parte de um SEP conta uma) */
int  seq_abre(const void *seq, int banco);              /* SEQ; dados tem de continuar na memoria. Devolve o numero, ou -1 */
int  seq_abre_sep(const void *sep, int banco, int parte);       /* uma parte (0...) de um SEP */
void seq_fecha(int s);
void seq_toca(int s, int vezes);        /* do comeco; 0 = para sempre */
void seq_para(int s);
void seq_pausa(int s, bool sim);
bool seq_tocando(int s);
void seq_volume(int s, int esq, int dir);       /* 0 a 127 */
void seq_desliza(int s, int vol, float segundos);       /* leva o volume ate vol aos poucos */
void seq_ritmo(int s, float x);         /* 1 = como escrito */
void seq_vozes(uint32_t quais);         /* vozes do som64 que as sequencias podem usar (todas, se nao disser). Reserve as dos efeitos do jogo */
void seq_marca(void (*f)(int s, int valor));    /* avisa quando passa por uma marca posta na musica (SsSetMarkCallback) */
void seq_passo(int quadros);            /* junto de som_passo, antes dele; em telas de 1/60 s */
void seq_andamento(int s, int bpm, float segundos);     /* muda o andamento, na hora (0) ou aos poucos */
void seq_vezes(int s, int n); void seq_depois(int s, int outra);        /* quantas vezes repetir; que musica comeca quando esta acabar (-1 = nenhuma) */
void seq_mudos(int s, uint16_t canais); uint16_t seq_quais_mudos(int s); void seq_le_volume(int s, int *e, int *d);
const void *seq_ponto(int s); void seq_vai(int s, const void *p, const void *ate);      /* em que byte do arquivo esta; pula para la */
#endif
