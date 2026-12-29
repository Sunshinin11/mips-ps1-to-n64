#ifndef KIT_LIBPRESS
#define KIT_LIBPRESS
/* libpress do PS1 (imagem comprimida, a mesma dos videos) -> dados/mdec64.c. Fundos parados: pode usar assim. Video inteiro: use filme.py + filme64, que sai pelo RSP */
#include <stdint.h>
typedef struct { uint8_t iq_y[64], iq_c[64]; short dct[64]; } DECDCTENV;
void DecDCTReset(int m); int DecDCTBufSize(const void *bs); int DecDCTvlc(const void *bs, void *buf), DecDCTvlc2(const void *bs, void *buf, void *tab); void DecDCTvlcBuild(void *tab);
int DecDCTvlcSize(int n), DecDCTvlcSize2(int n);
void DecDCTin(const void *buf, int modo), DecDCTout(void *img, int palavras); int DecDCTinSync(int m), DecDCToutSync(int m);
int DecDCTinCallback(void (*f)(void)), DecDCToutCallback(void (*f)(void));
#define DECDCTMODE_24BPP 1
#define DECDCTMODE_16BPP 0
#define DECDCTMODE_BIT15 2
#define DECDCTMODE_NOBIT15 0
typedef short DECDCTTAB[34816];
DECDCTENV *DecDCTGetEnv(DECDCTENV *e), *DecDCTPutEnv(DECDCTENV *e);
/* amostras de 16 bits -> ADPCM do PS1 */
typedef struct { short *src, *dest, *work; long size, loop_start; char loop, byte_swap, proceed, quality; } ENCSPUENV;
int EncSPU(ENCSPUENV *e), EncSPU2(ENCSPUENV *e);
#define ENCSPU_ENCODE_ERROR (-1)
#define ENCSPU_ENCODE_LOOP 1
#define ENCSPU_ENCODE_NO_LOOP 0
#define ENCSPU_ENCODE_ENDIAN_LITTLE 0
#define ENCSPU_ENCODE_ENDIAN_BIG 1
#endif
