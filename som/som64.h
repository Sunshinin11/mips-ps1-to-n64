/* som64: som de jogo de PS1 no N64, para projetos ja decompilados. O jogo continua dizendo "toque o tom T do programa P do banco B na voz V";
 * as amostras vem convertidas por vab.py e quem toca e o mixer do SDK, no RSP. O chip de som do PS1 nao e imitado: ficam so as contas de volume,
 * de tom e de subida e descida de cada nota, que fazem parte do som escrito no banco. */
#ifndef SOM64_H
#define SOM64_H
#include <stdint.h>
#include <stdbool.h>
#define SOM_VOZES 24                    /* vozes que o jogo enxerga */
#define SOM_BANCOS 16
typedef struct {
    const char *pasta;                  /* saida do vab.py na ROM, ex.: "rom:/s" */
    int taxa;                           /* saida em Hz; 0 = 32000. A 22050 os efeitos agudos viram frequencia falsa */
    int canais;                         /* vozes que soam juntas; 0 = 16. Faltando canal, sai a nota mais antiga */
    float geral;                        /* volume geral; 0 = 0,7: folga para nao estourar */
} SomCfg;
void som_init(const SomCfg *c);
void som_enche(void);                   /* completa a fila de som. Chame em toda espera e no meio dos quadros longos */
void som_passo(int quadros);            /* uma vez por quadro do jogo: quantas telas de 1/60 s passaram; 0 = usa o relogio */
int  som_banco_abre(int banco, const void *vh);         /* vh: o cabecalho VAB original (pBAV) que o jogo ja carrega */
void som_banco_fecha(int banco);
int  som_toca(int voz, int banco, int prog, int tom, int nota, int fino, int esq, int dir);     /* volumes 0..127; -1 se nao existe */
int  som_toca_nota(int voz, int banco, int prog, int tom, int nota, int fino, float vol, int pan);
void som_volume(int voz, int esq, int dir);
void som_solta(uint32_t vozes);         /* tecla solta: a nota cai pelo tempo escrito no banco */
void som_corta(int voz);
int  som_estado(int voz);               /* 0 parada, 1 tocando, 3 soltando (como SpuGetAllKeysStatus) */
void som_queda(uint32_t vozes, int tempo);       /* troca o tempo de queda (0 a 31) da nota solta */
void som_mono(bool sim);
void som_mestre(float v);
int  som_tons(int banco, int prog, int tom, int *nota_min, int *nota_max);      /* 0 se o tom nao existe: para tocadores de sequencia */
/* musica ou fala em arquivo (wav64), nos dois canais depois das vozes */
bool som_musica(const char *arq, float inicio_s, float vol);
void som_musica_vol(float vol);
void som_musica_para(void);
float som_musica_tempo(void);           /* em que segundo do arquivo esta (ja descontadas as voltas); -1 se nao toca */
bool som_musica_repete(void);           /* tocando um arquivo que volta sozinho */
void som_filme(bool sim);               /* cala tudo e deixa os canais 0 e 1 para o som do filme */
#endif
