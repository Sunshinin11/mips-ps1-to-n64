/* Entrada do port: liga o N64 e chama o main do jogo. O que e do console fica aqui; o jogo fica em jogo.c e nos fontes decompilados */
#include <libdragon.h>
#include "disco64.h"
#include "cartao64.h"
#ifdef KIT_som
#include "som64.h"
#endif
#include <stdio.h>
int jogo_main(void); void pad64_passo(void); void cd64_passo(int n);
static bool ha(const char *n) { FILE *f = fopen(n, "rb"); if (f) fclose(f); return f != NULL; }
/* uma vez por quadro, no lugar da interrupcao de tela do PS1 */
void port_quadro(void) { pad64_passo(); cd64_passo(4);
#ifdef KIT_som
    som_passo(0);
#endif
}
int main(void) {
    debug_init_isviewer(); debug_init_usblog(); joypad_init(); dfs_init(DFS_DEFAULT_LOCATION); cartao_init("PORT");
    if (ha("rom:/d/disco.tab")) disco_init("rom:/d"); else debugf("sem os arquivos do disco: ver o Makefile\n");
#ifdef KIT_som
    if (ha("rom:/s/bancos.tab")) { som_init(&(SomCfg){ .pasta = "rom:/s" }); disco_espera = som_enche; } else debugf("sem bancos de som: ver o Makefile\n");
#endif
    return jogo_main();
}
