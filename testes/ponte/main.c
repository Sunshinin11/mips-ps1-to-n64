/* O port inteiro do teste: tres linhas. O resto e a ponte. */
#include <libdragon.h>
#include "ponte64.h"
/* mede o que sai de verdade para o alto-falante */
static short *s_b; static int s_pico; short *__real_audio_write_begin(void); void __real_audio_write_end(void);
short *__wrap_audio_write_begin(void) { return s_b = __real_audio_write_begin(); }
void __wrap_audio_write_end(void) { for (int i = 0; s_b && i < audio_get_buffer_length() * 2; i++) if (abs(s_b[i]) > s_pico) s_pico = abs(s_b[i]); __real_audio_write_end(); }
static void quadro(void) { static int n, a; if (++n % 30 == 0) { if (s_pico != a) debugf("[som] pico %d\n", s_pico); a = s_pico; s_pico = 0; } }
int main(void) {
    debug_init_isviewer(); dfs_init(DFS_DEFAULT_LOCATION); ponte_quadro = quadro;
    ponte_init(&(PonteCfg){ .som = "rom:/s", .xa = "rom:/x", .cartao = "PONT" }); ponte_roda();
}
