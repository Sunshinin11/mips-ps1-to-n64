#include <libdragon.h>
#include <string.h>
#include "ram64.h"
#include "libapi.h"
/* paginas no TLB: scratchpad (1F800000) e o comeco da memoria (00000000), onde o PS1 guarda a tabela de tabelas da BIOS */
uint8_t ram64_rapida[4096] __attribute__((aligned(8192))); static uint8_t s_zero[8192] __attribute__((aligned(8192))); static struct TCB s_tcb[8];
static void pagina(int i, uint32_t v, void *p) {
    data_cache_hit_writeback_invalidate(p, 4096); C0_WRITE_ENTRYHI(v); C0_WRITE_ENTRYLO0(((PhysicalAddr(p) >> 12) << 6) | (3u << 3) | C0_ENTRYLO_DIRTY | C0_ENTRYLO_VALID | C0_ENTRYLO_GLOBAL);
    C0_WRITE_ENTRYLO1(C0_ENTRYLO_GLOBAL); C0_WRITE_INDEX(i); C0_TLBWI();
}
void ram64_init(void) {
    assertf(is_memory_expanded(), "este jogo precisa do Expansion Pak");
    memset(s_zero, 0, 8192); uint32_t *tot = (uint32_t *)(s_zero + 0x100); tot[2] = 0; tot[4] = (uint32_t)s_tcb; tot[5] = sizeof s_tcb;      /* ToT: a entrada 2 aponta para os TCB */
    disable_interrupts(); C0_WRITE_PAGEMASK(0);
    for (int i = 0; i < 32; i++) { C0_WRITE_ENTRYHI(0x80000000u + (uint32_t)i * 0x2000u); C0_WRITE_ENTRYLO0(C0_ENTRYLO_GLOBAL); C0_WRITE_ENTRYLO1(C0_ENTRYLO_GLOBAL); C0_WRITE_INDEX(i); C0_TLBWI(); }
    pagina(0, 0x1F800000u, ram64_rapida); 
    data_cache_hit_writeback_invalidate(s_zero, 8192); C0_WRITE_ENTRYHI(0); C0_WRITE_ENTRYLO0(((PhysicalAddr(s_zero) >> 12) << 6) | (3u << 3) | C0_ENTRYLO_DIRTY | C0_ENTRYLO_VALID | C0_ENTRYLO_GLOBAL);
    C0_WRITE_ENTRYLO1(((PhysicalAddr(s_zero + 4096) >> 12) << 6) | (3u << 3) | C0_ENTRYLO_DIRTY | C0_ENTRYLO_VALID | C0_ENTRYLO_GLOBAL); C0_WRITE_INDEX(1); C0_TLBWI();      /* 00000000 a 00001FFF: ha jogo que guarda variaveis ali */
    /* a RAM tambem aparece em 00002000 a 001FFFFF (ponteiros sem o 8 na frente); o numero e o tamanho de cada meia pagina, em KB */
    static const uint16_t P[][2] = { { 0x2, 4 }, { 0x4, 4 }, { 0x6, 4 }, { 0x8, 16 }, { 0x10, 16 }, { 0x18, 16 }, { 0x20, 64 }, { 0x40, 64 }, { 0x60, 64 }, { 0x80, 256 }, { 0x100, 256 }, { 0x180, 256 } };
    for (int i = 0; i < 12; i++) { uint32_t v = P[i][0] << 12, z = P[i][1] << 10; C0_WRITE_PAGEMASK((z * 2 - 1) & ~0x1FFFu); C0_WRITE_ENTRYHI(v); C0_WRITE_ENTRYLO0((v >> 12) << 6 | 3u << 3 | C0_ENTRYLO_DIRTY | C0_ENTRYLO_VALID | C0_ENTRYLO_GLOBAL);
        C0_WRITE_ENTRYLO1(((v + z) >> 12) << 6 | 3u << 3 | C0_ENTRYLO_DIRTY | C0_ENTRYLO_VALID | C0_ENTRYLO_GLOBAL); C0_WRITE_INDEX(i + 2); C0_TLBWI(); }
    C0_WRITE_PAGEMASK(0); C0_WRITE_ENTRYHI(0); enable_interrupts();
    memset((void *)0x80010000, 0, 0x200000 - 0x10000);
}
