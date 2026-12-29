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
    const char *pasta;                  /* saida do vab.py na ROM, ex.: "rom:/s"; NULL = nada convertido, tudo toca na hora pelo processador */
    int taxa;                           /* saida em Hz; 0 = 32000. A 22050 os efeitos agudos viram frequencia falsa */
    int canais;                         /* vozes que soam juntas; 0 = 16. Faltando canal, sai a nota mais antiga */
    float geral;                        /* volume geral; 0 = 0,7: folga para nao estourar */
} SomCfg;
void som_init(const SomCfg *c);
void som_enche(void);                   /* completa a fila de som. Chame em toda espera e no meio dos quadros longos */
void som_passo(int quadros);            /* uma vez por quadro do jogo: quantas telas de 1/60 s passaram; 0 = usa o relogio */
bool som_banco_usado(int banco); uint8_t *som_banco_dados(int banco); void som_banco_volume(int banco, int vol); void som_mudo(bool m);
int  som_banco_abre(int banco, const void *vh);         /* vh: o cabecalho VAB original (pBAV) que o jogo ja carrega */
void som_banco_fecha(int banco);
int  som_banco_falta(int banco); void som_banco_corpo(int banco, const void *vb, int bytes);     /* so para banco que nao passou pelo vab.py: as amostras, inteiras ou em pedacos (= SsVabTransBody) */
int  som_toca(int voz, int banco, int prog, int tom, int nota, int fino, int esq, int dir);     /* volumes 0..127; -1 se nao existe */
int  som_toca_nota(int voz, int banco, int prog, int tom, int nota, int fino, float vol, int pan);
void som_volume(int voz, int esq, int dir);
void som_solta(uint32_t vozes);         /* tecla solta: a nota cai pelo tempo escrito no banco */
void som_corta(int voz);
int  som_estado(int voz);               /* 0 parada, 1 tocando, 3 soltando (como SpuGetAllKeysStatus) */
void som_queda(uint32_t vozes, int tempo);       /* troca o tempo de queda (0 a 31) da nota solta */
void som_mono(bool sim);
void som_mestre(float v);
/* ---- para tocadores de sequencia (seq64.c) */
const uint8_t *som_tom_dados(int banco, int prog, int tom);     /* os 32 bytes do tom no cabecalho VAB; NULL se nao existe */
void som_ajusta(int voz, int banco, int prog, int tom, float vol, int pan, float esq, float dir);     /* volume da nota que ja toca. Como na libsnd,
                                                                    a posicao do tom sai do primeiro programa do banco, nao do que toca: e um erro da Sony que se ouve no jogo */
void som_dobra(int voz, float semitons);                        /* desvia o tom da nota que ja toca */
void som_volume_programa(int banco, int prog, int vol);
void som_eco_forca(float esq, float dir);                       /* muda a forca sem mudar o modo */
int  som_tons(int banco, int prog, int tom, int *nota_min, int *nota_max);      /* 0 se o tom nao existe: para tocadores de sequencia */
/* ---- eco: os modos da biblioteca do PS1, calculados no RSP. Precisa de eco64.c e rsp_eco64.S no projeto */
enum { SOM_ECO_NADA, SOM_ECO_SALA, SOM_ECO_ESTUDIO_A, SOM_ECO_ESTUDIO_B, SOM_ECO_ESTUDIO_C, SOM_ECO_SALAO, SOM_ECO_ESPACIAL, SOM_ECO_REPETE, SOM_ECO_ATRASO, SOM_ECO_CANO };     /* = SS_REV_TYPE_* */
bool som_eco(int modo, float esq, float dir);   /* forca 0 a 1 (no PS1: profundidade / 127, ou volume / 0x7FFF). Trocar so a forca e barato */
void som_eco_vozes(uint32_t vozes, bool sim);   /* fixa quem leva eco; sem isto vale o que o banco marca em cada tom */
/* ---- voz por tom direto, para jogos com driver proprio (AKAO e outros), que falam com o chip por endereco e pitch. Amostras: vab.py --soltas */
void som_ram(uint32_t end, const void *adpcm, int bytes);       /* o jogo mandou amostras para este endereco do som. Guarda so quem esta onde; aceita em pedacos */
int  som_amostra(uint32_t end);                                 /* numero da amostra que comeca ali. A que nao foi convertida toca assim mesmo, aberta na hora pelo processador */
int  som_sem_conversao(void);                                   /* quantas amostras do jogo ficaram nesse caso: se forem muitas, vale passar por vab.py --soltas */
int  som_toca_direto(int voz, int amostra, int pitch, int esq, int dir, uint16_t adsr1, uint16_t adsr2);    /* pitch 0x1000 = 44100 Hz; volumes -0x3FFF a 0x3FFF */
int  som_toca_ruido(int voz, int relogio, int esq, int dir, uint16_t adsr1, uint16_t adsr2);     /* o ruido do chip; relogio 0 (grave) a 63 (agudo) */
void som_ruido_relogio(int relogio);                            /* um so para todas as vozes, como no PS1; vale tambem para as que ja soam */
void som_tom(int voz, int pitch);                               /* muda o tom da nota que esta tocando */
void som_volume_direto(int voz, int esq, int dir);
void som_adsr(int voz, uint16_t adsr1, uint16_t adsr2);
int  som_envelope(int voz);                                     /* 0 a 0x7FFF, como o ENVX */
/* musica ou fala em arquivo (wav64), nos dois canais depois das vozes */
void som_formato(const char *arq);                                   /* liga o formato deste .wav64, se ele for comprimido. som_musica ja chama */
bool som_musica(const char *arq, float inicio_s, float vol);
void som_musica_vol(float vol);
void som_musica_para(void);
float som_musica_tempo(void);           /* em que segundo do arquivo esta (ja descontadas as voltas); -1 se nao toca */
bool som_musica_repete(void);           /* tocando um arquivo que volta sozinho */
void som_ram_pega(void);               /* reserva ja a copia da memoria de som (512 KB), antes de a memoria ficar picada */
void som_filme(bool sim);               /* cala tudo e deixa os canais 0 e 1 para o som do filme */
#endif
