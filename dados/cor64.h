/* cor64: textura e paleta do PS1 para o N64 na hora de carregar, para jogos que guardam a imagem num formato proprio.
 * Converta uma vez, ao carregar, e guarde: isto nao e para rodar a cada quadro. Dados do disco, na ordem de bytes do PS1. */
#ifndef COR64_H
#define COR64_H
#include <stdint.h>
/* uma cor: BGR555 do PS1 -> RGBA5551. 0000 e o transparente do PS1 (o preto que aparece e 8000) */
static inline uint16_t cor64(uint16_t c) { return c ? (c & 31) << 11 | (c & 0x3E0) << 1 | (c >> 9 & 0x3E) | 1 : 0; }
/* paleta ou imagem de 16 bits */
static inline void cor64_paleta(uint16_t *d, const void *s, int n) { const uint8_t *b = (const uint8_t *)s; for (; n > 0; n--, b += 2) *d++ = cor64(b[0] | b[1] << 8); }
/* a cor tem o bit de semitransparencia? (so vale em desenho com mistura ligada) */
static inline int cor64_semi(uint16_t c) { return c >> 15; }
/* 4 bits: troca as metades de cada byte. n = bytes; d pode ser igual a s. 8 bits passa sem mudar */
static inline void cor64_ci4(void *d, const void *s, int n) {
    uint8_t *o = (uint8_t *)d; const uint8_t *b = (const uint8_t *)s;
    if (!(((uintptr_t)o | (uintptr_t)b) & 3)) for (; n >= 4; n -= 4, o += 4, b += 4) { uint32_t v = *(const uint32_t *)(const void *)b; *(uint32_t *)(void *)o = (v & 0x0F0F0F0F) << 4 | (v >> 4 & 0x0F0F0F0F); }
    for (; n > 0; n--, b++) *o++ = *b << 4 | *b >> 4;
}
#endif
