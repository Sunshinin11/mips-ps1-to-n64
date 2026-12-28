/* Carrega o "jogo" na RAM do PS1, liga o codigo traduzido, chama start() e confere o resultado. */
#include <stdio.h>
#include <string.h>
#include <libdragon.h>
#include "ps1aot.h"
#include "symbols.h"        /* enderecos tirados do jogo montado (Makefile) */

extern const uint32_t ps1aot_hello[];
extern const uint8_t game_bin[], game_bin_end[];

static char s_line[64];
void game_print(Ps1Cpu *cpu) {               /* void print(const char *text, int value) do jogo */
    char text[32]; unsigned i = 0;
    while (i < sizeof text - 1 && (text[i] = ps1_r8(cpu->gpr[4] + i))) i++;
    text[i] = 0;
    snprintf(s_line, sizeof s_line, "%s = %ld", text, (long)cpu->gpr[5]);
}

int main(void) {
    debug_init_isviewer(); debug_init_usblog();
    console_init();
    ps1aot_init();
    ps1aot_load(GAME_BASE, game_bin, game_bin_end - game_bin);
    ps1aot_bind(ps1aot_hello);
    const uint32_t v = ps1aot_call(GAME_START, 0x801FFF00u, 0, 0, 0, 0);
    const uint32_t g = ps1aot_call(GAME_GTE, 0x801FFF00u, 0, 0, 0, 0);     /* projecao de tres pontos; o numero certo vem do PS1 */
    char sorted[14];
    for (int i = 0; i < 14; i++) sorted[i] = ps1_r8(GAME_BYTES + i);
    const bool ok = v == 4214 && g == 0x023c0cf1 && !strcmp(sorted, "-1ADDIOPRSTUZ") && !strcmp(s_line, "resultado = 4214");
    printf("ps1aot\n\nstart() = %lu\nteste_gte() = %08lX\n%s\n%s\n\n%s\n", v, g, s_line, sorted, ok ? "OK" : "ERRO");
    debugf("ps1aot %s: %lu | %08lX | %s | %s\n", ok ? "OK" : "ERRO", v, g, s_line, sorted);
    console_render();
    while (1) {}
}
