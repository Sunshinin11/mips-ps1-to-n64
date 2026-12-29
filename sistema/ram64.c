#include <libdragon.h>
#include <string.h>
#include "ram64.h"
#include "libapi.h"
/* paginas no TLB: scratchpad (1F800000) e o comeco da memoria (00000000), onde o PS1 guarda a tabela de tabelas da BIOS */
static uint8_t s_spad[4096] __attribute__((aligned(8192))), s_zero[4096] __attribute__((aligned(8192))); static struct TCB s_tcb[8];
static void pagina(int i, uint32_t v, void *p) {
    data_cache_hit_writeback_invalidate(p, 4096); C0_WRITE_ENTRYHI(v); C0_WRITE_ENTRYLO0(((PhysicalAddr(p) >> 12) << 6) | (3u << 3) | C0_ENTRYLO_DIRTY | C0_ENTRYLO_VALID | C0_ENTRYLO_GLOBAL);
    C0_WRITE_ENTRYLO1(C0_ENTRYLO_GLOBAL); C0_WRITE_INDEX(i); C0_TLBWI();
}
void ram64_init(void) {
    assertf(is_memory_expanded(), "este jogo precisa do Expansion Pak");
    memset(s_zero, 0, 4096); uint32_t *tot = (uint32_t *)(s_zero + 0x100); tot[2] = 0; tot[4] = (uint32_t)s_tcb; tot[5] = sizeof s_tcb;      /* ToT: a entrada 2 aponta para os TCB */
    disable_interrupts(); C0_WRITE_PAGEMASK(0);
    for (int i = 0; i < 32; i++) { C0_WRITE_ENTRYHI(0x80000000u + (uint32_t)i * 0x2000u); C0_WRITE_ENTRYLO0(C0_ENTRYLO_GLOBAL); C0_WRITE_ENTRYLO1(C0_ENTRYLO_GLOBAL); C0_WRITE_INDEX(i); C0_TLBWI(); }
    pagina(0, 0x1F800000u, s_spad); pagina(1, 0, s_zero); C0_WRITE_ENTRYHI(0); enable_interrupts();
    memset((void *)0x80010000, 0, 0x200000 - 0x10000);
}
