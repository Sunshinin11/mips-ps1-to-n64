/* casos de teste iguais no computador e no N64: numeros ao acaso, com os extremos no meio */
#include <stdint.h>
static uint32_t g_sorte; static uint32_t sorte(void) { g_sorte ^= g_sorte << 13; g_sorte ^= g_sorte >> 17; g_sorte ^= g_sorte << 5; return g_sorte; }
static const uint32_t EXTREMO[] = { 0, 1, 0xFFFFFFFF, 0x7FFFFFFF, 0x80000000, 0x7FFF, 0x8000, 0xFFFF, 0x10000, 0x80008000, 0x7FFF7FFF };
static uint32_t valor(int k) {
    uint32_t v = sorte();
    switch (k) { case 0: return v; case 1: return (int16_t)v; case 2: return (((v & 0x1FFF) - 0x1000) & 0xFFFF) | ((v >> 13 & 0x1FFF) - 0x1000) << 16; case 3: return (v & 0xFFFF) - 0x8000; case 4: return EXTREMO[v % 11]; default: return v & 0xFFF; }
}
/* enche os campos: POE_D(campo, valor) e POE_C(campo, valor) */
#define ENCHE(POE_D, POE_C) do { int m_ = sorte() % 6; \
    for (int i_ = 0; i_ < 31; i_++) if (i_ != 15 && i_ != 28 && i_ != 29) { int q_ = sorte() % 3 ? m_ : (int)(sorte() % 6); uint32_t v_ = valor(q_); POE_D(i_, v_); } \
    for (int i_ = 0; i_ < 31; i_++) { int q_ = sorte() % 3 ? m_ : (int)(sorte() % 6); uint32_t v_ = valor(q_); POE_C(i_, v_); } } while (0)
/* resume o resultado: todos os campos de dados e, se com_flag, o aviso */
#define RESUME(h, LE_D, LE_C, com_flag) do { for (int i_ = 0; i_ < 32; i_++) if (i_ != 23) h = (h ^ LE_D(i_)) * 0x01000193; if (com_flag) h = (h ^ LE_C(31)) * 0x01000193; } while (0)
#define CASOS 2000
