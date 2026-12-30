#include <libdragon.h>
#include "ps1aot.h"

Ps1Cpu ps1aot_cpu;
void ps1aot_asm_call(Ps1Cpu *cpu, const void *code);

/* 8 KB de alinhamento: o endereco fisico e o virtual caem nas mesmas linhas do cache de dados */
static uint8_t s_scratchpad[4096] __attribute__((aligned(8192)));

void ps1aot_init(void) {
    disable_interrupts();
    C0_WRITE_PAGEMASK(0);
    for (int i = 0; i < 32; i++) {               /* nenhuma entrada antiga pode casar com a nossa */
        C0_WRITE_ENTRYHI(0x80000000u + (uint32_t)i * 0x2000u);
        C0_WRITE_ENTRYLO0(C0_ENTRYLO_GLOBAL);
        C0_WRITE_ENTRYLO1(C0_ENTRYLO_GLOBAL);
        C0_WRITE_INDEX(i);
        C0_TLBWI();
    }
    data_cache_hit_writeback_invalidate(s_scratchpad, sizeof s_scratchpad);
    C0_WRITE_ENTRYHI(0x1F800000u);
    C0_WRITE_ENTRYLO0(((PhysicalAddr(s_scratchpad) >> 12) << 6) | (3u << 3) | C0_ENTRYLO_DIRTY | C0_ENTRYLO_VALID | C0_ENTRYLO_GLOBAL);
    C0_WRITE_ENTRYLO1(C0_ENTRYLO_GLOBAL);
    C0_WRITE_INDEX(0);
    C0_TLBWI();
    C0_WRITE_ENTRYHI(0);
    enable_interrupts();
    ps1aot_pilha_init();
}

extern void ps1aot_int(void);
void ps1aot_pilha_init(void) {                   /* a entrada geral de excecoes passa a ser ps1aot_int, que entrega para a do SDK */
    disable_interrupts();
    volatile uint32_t *v = (volatile uint32_t *)0xA0000180u;
    v[0] = 0x08000000u | ((uint32_t)ps1aot_int >> 2 & 0x3FFFFFFu); v[1] = 0;
    inst_cache_hit_invalidate((void *)0x80000180u, 16); data_cache_hit_invalidate((void *)0x80000180u, 16);
    enable_interrupts();
}
__attribute__((weak)) void ps1aot_gira(void) {}
uint32_t ps1aot_solta[1];                                /* 1: a parada de proposito em que o jogo caiu volta a quem a chamou (ps1aot.py, gira) */
__attribute__((weak)) void ps1aot_aviso(uint32_t *rascunho) {}
__attribute__((weak)) uint32_t ps1aot_aparelho(uint32_t *r, uint32_t pc, uint32_t causa) { assertf(0, "o jogo fala direto com o aparelho em %08lx; ligue o modulo ponte", pc); return pc; }

void ps1aot_load(uint32_t dst, const void *src, uint32_t size) {
    const uint8_t *s = src;
    for (uint32_t i = 0; i < size; i += 4, s += 4)
        ps1_w32(dst + i, s[0] | s[1] << 8 | s[2] << 16 | (uint32_t)s[3] << 24);
}

void ps1aot_bind(const uint32_t *table) {
    for (; table[0]; table += 2) ps1_w32(table[0], table[1]);
}

uint32_t ps1aot_call(uint32_t address, uint32_t sp, uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3) {
    uint32_t *r = ps1aot_cpu.gpr;
    r[4] = a0; r[5] = a1; r[6] = a2; r[7] = a3; r[29] = sp;
    ps1aot_asm_call(&ps1aot_cpu, (const void *)ps1_r32(address));
    return r[2];
}

extern char ps1aot_int_volta[], ps1aot_thunk_native[], ps1aot_rt_fim[], ps1aot_giro[], ps1aot_giro_fim[], ps1aot_io[], ps1aot_io_fim[]; extern uint32_t ps1aot_int_g[]; extern volatile uint32_t ps1aot_tarde[];
bool ps1aot_pede_aviso(void) {
    if (C0_EPC() != (uint32_t)ps1aot_int_volta) return false;                          /* a interrupcao nao pegou o jogo */
    uint32_t p = ps1aot_int_g[1];
    #define ENTRE(a, b) (p - (uint32_t)(a) < (uint32_t)((b) - (a)))
    if (ENTRE(ps1aot_thunk_native, ps1aot_rt_fim) || ENTRE(ps1aot_giro, ps1aot_giro_fim) || ENTRE(ps1aot_io, ps1aot_io_fim)) return false;
    ps1aot_tarde[0] = 1; return true;
}
