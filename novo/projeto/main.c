#include <libdragon.h>
#include "ponte64.h"
int main(void) {
    debug_init_isviewer(); debug_init_usblog(); dfs_init(DFS_DEFAULT_LOCATION);
    ponte_init(&(PonteCfg){ .cartao = "PS1X" });        /* PS1X: 4 letras que identificam o save no Controller Pak */
    ponte_roda();
}
