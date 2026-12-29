/* linhas de execucao, eventos e contadores */
#include <stdio.h>
#include <time.h>
#include "libapi.h"
int cartao_estado(int p) { return p ? -1 : 0; } int cartao_formata(int p) { return 0; }
static int ruins, s_n, s_tic; static long th[3]; static double s_soma;
static void ve(int ok, const char *o) { if (!ok) { ruins++; printf("FALHOU: %s\n", o); } }
/* cada linha guarda contas em registradores inteiros e de ponto flutuante enquanto troca */
static long linha(void) { int eu = s_n++, k; double x = eu + 0.5; long long y = 0x123456789LL * (eu + 1); for (k = 0; k < 1000; k++) { x += eu; y += eu; ChangeTh(0xFF000000); } s_soma += x + (double)(y - 0x123456789LL * (eu + 1)); CloseTh(th[eu]); ChangeTh(0xFF000000); return 0; }
static long volta(void) { s_n = 99; return 0; }
static long tic(void) { s_tic++; return 0; }
int main(void) {
    int i, k; double z = 3.25; for (i = 0; i < 3; i++) th[i] = OpenTh(linha, 0, 0);
    for (k = 0; k < 1001; k++) for (i = 0; i < 3; i++) { ChangeTh(th[i]); z += 1; }
    ve(s_n == 3 && s_soma == 3 + 1.5 + 3000 + 3000 && z == 3.25 + 3003, "tres linhas, 1000 trocas cada"); ve(!ChangeTh(th[0]) && !CloseTh(th[0]), "linha fechada nao roda");
    for (i = 0; i < 5000; i++) { long t = OpenTh(volta, 0, 0); if (t == -1) break; if (i & 1) ChangeTh(t); else CloseTh(t); } ve(i == 5000 && s_n == 99, "abrir e fechar 5000 vezes");
    long a = OpenEvent(SwCARD, EvSpIOE, EvMdNOINTR, NULL), b = OpenEvent(SwCARD, EvSpTIMOUT, EvMdNOINTR, NULL); EnableEvent(a); EnableEvent(b);
    ve(!TestEvent(a), "evento comeca vazio"); _card_info(0); ve(TestEvent(a) && !TestEvent(a) && !TestEvent(b), "cartao presente"); _card_info(16); ve(!TestEvent(a) && TestEvent(b), "sem cartao");
    long c = OpenEvent(RCntCNT2, EvSpINT, EvMdINTR, tic); SetRCnt(RCntCNT2, 20000, RCntMdINTR); EnableEvent(c); StartRCnt(RCntCNT2);
    struct timespec t = { 0, 10000000 }; for (i = 0; i < 50; i++) { nanosleep(&t, NULL); bios64_passo(); } ve(s_tic >= 95 && s_tic < 220, "contador 2 a 212 por segundo"); i = s_tic; StopRCnt(RCntCNT2); nanosleep(&t, NULL); bios64_passo(); ve(s_tic == i, "contador parado");
    printf("tarefa: %s (%d avisos do contador)\n", ruins ? "ERRO" : "certo", s_tic); return ruins;
}
