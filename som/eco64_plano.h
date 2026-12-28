/* eco64_plano: dos numeros de cada modo de eco da biblioteca do PS1 para o plano de atrasos que o RSP do N64 executa. C puro: o teste no computador usa o mesmo arquivo.
 *
 * O eco e: duas reflexoes filtradas por lado (uma volta para o mesmo lado, outra cruza), quatro repeticoes somadas e dois difusores.
 * No PS1 os atrasos dividem uma memoria so, encostados; o RSP trabalha em blocos, entao aqui cada linha de atraso tem faixa propria, com folga. */
#ifndef ECO64_PLANO_H
#define ECO64_PLANO_H
#include <stdint.h>
#include <string.h>
#define ECO_BLOCO 32                    /* amostras por vez */
enum { ECO_SAME, ECO_DIFF, ECO_C1, ECO_C2, ECO_C3, ECO_C4, ECO_A1D, ECO_A2D, ECO_WSAME, ECO_WDIFF, ECO_WA1, ECO_WA2, ECO_NPOS };
/* o que o RSP le (mesma ordem em rsp_eco64.S) */
typedef struct {
    uint32_t pos[2][ECO_NPOS];          /* 00: onde cada leitura e escrita cai, em bytes, para esquerda e direita */
    uint32_t mem, tam, nada[2];         /* 60: memoria das linhas (endereco fisico) e tamanho em bytes */
    int16_t v[8];                       /* 70: entrada, parede, as quatro repeticoes (metade), os dois difusores */
    int16_t vol[8];                     /* 80: volume do eco, esquerda e direita */
    int16_t ant[6]; uint32_t cur;       /* 90: ultima saida de cada filtro e do eco; posicao atual. Quem escreve aqui e o RSP */
    int16_t iir[9][8];                  /* A0: resposta do filtro, um vetor por amostra de entrada; o nono e o da saida anterior */
} __attribute__((aligned(16))) EcoPlano;
/* dAPF1 dAPF2 vIIR vCOMB1-4 vWALL vAPF1-2, depois as posicoes na ordem dos registradores, e o volume de entrada */
static const uint16_t eco_modo[10][32] = {
    { 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000 },
    { 0x007D, 0x005B, 0x6D80, 0x54B8, 0xBED0, 0x0000, 0x0000, 0xBA80, 0x5800, 0x5300, 0x04D6, 0x0333, 0x03F0, 0x0227, 0x0374, 0x01EF, 0x0334, 0x01B5, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x01B4, 0x0136, 0x00B8, 0x005C, 0x8000, 0x8000 },
    { 0x0033, 0x0025, 0x70F0, 0x4FA8, 0xBCE0, 0x4410, 0xC0F0, 0x9C00, 0x5280, 0x4EC0, 0x03E4, 0x031B, 0x03A4, 0x02AF, 0x0372, 0x0266, 0x031C, 0x025D, 0x025C, 0x018E, 0x022F, 0x0135, 0x01D2, 0x00B7, 0x018F, 0x00B5, 0x00B4, 0x0080, 0x004C, 0x0026, 0x8000, 0x8000 },
    { 0x00B1, 0x007F, 0x70F0, 0x4FA8, 0xBCE0, 0x4510, 0xBEF0, 0xB4C0, 0x5280, 0x4EC0, 0x0904, 0x076B, 0x0824, 0x065F, 0x07A2, 0x0616, 0x076C, 0x05ED, 0x05EC, 0x042E, 0x050F, 0x0305, 0x0462, 0x02B7, 0x042F, 0x0265, 0x0264, 0x01B2, 0x0100, 0x0080, 0x8000, 0x8000 },
    { 0x00E3, 0x00A9, 0x6F60, 0x4FA8, 0xBCE0, 0x4510, 0xBEF0, 0xA680, 0x5680, 0x52C0, 0x0DFB, 0x0B58, 0x0D09, 0x0A3C, 0x0BD9, 0x0973, 0x0B59, 0x08DA, 0x08D9, 0x05E9, 0x07EC, 0x04B0, 0x06EF, 0x03D2, 0x05EA, 0x031D, 0x031C, 0x0238, 0x0154, 0x00AA, 0x8000, 0x8000 },
    { 0x01A5, 0x0139, 0x6000, 0x5000, 0x4C00, 0xB800, 0xBC00, 0xC000, 0x6000, 0x5C00, 0x15BA, 0x11BB, 0x14C2, 0x10BD, 0x11BC, 0x0DC1, 0x11C0, 0x0DC3, 0x0DC0, 0x09C1, 0x0BC4, 0x07C1, 0x0A00, 0x06CD, 0x09C2, 0x05C1, 0x05C0, 0x041A, 0x0274, 0x013A, 0x8000, 0x8000 },
    { 0x033D, 0x0231, 0x7E00, 0x5000, 0xB400, 0xB000, 0x4C00, 0xB000, 0x6000, 0x5400, 0x1ED6, 0x1A31, 0x1D14, 0x183B, 0x1BC2, 0x16B2, 0x1A32, 0x15EF, 0x15EE, 0x1055, 0x1334, 0x0F2D, 0x11F6, 0x0C5D, 0x1056, 0x0AE1, 0x0AE0, 0x07A2, 0x0464, 0x0232, 0x8000, 0x8000 },
    { 0x0001, 0x0001, 0x7FFF, 0x7FFF, 0x0000, 0x0000, 0x0000, 0x8100, 0x0000, 0x0000, 0x1FFF, 0x0FFF, 0x1005, 0x0005, 0x0000, 0x0000, 0x1005, 0x0005, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x1004, 0x1002, 0x0004, 0x0002, 0x8000, 0x8000 },
    { 0x0001, 0x0001, 0x7FFF, 0x7FFF, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x1FFF, 0x0FFF, 0x1005, 0x0005, 0x0000, 0x0000, 0x1005, 0x0005, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x1004, 0x1002, 0x0004, 0x0002, 0x8000, 0x8000 },
    { 0x0017, 0x0013, 0x70F0, 0x4FA8, 0xBCE0, 0x4510, 0xBEF0, 0x8500, 0x5F80, 0x54C0, 0x0371, 0x02AF, 0x02E5, 0x01DF, 0x02B0, 0x01D7, 0x0358, 0x026A, 0x01D6, 0x011E, 0x012D, 0x00B1, 0x011F, 0x0059, 0x01A0, 0x00E3, 0x0058, 0x0040, 0x0028, 0x0014, 0x8000, 0x8000 },
};
/* taxa: a do eco (metade da saida). Devolve o tamanho em bytes, 0 se o modo nao existe */
static inline uint32_t eco_plano(EcoPlano *p, int modo, int taxa) {
    static const uint16_t area[10] = { 0x10, 0x26C0, 0x1F40, 0x4840, 0x6FE0, 0xADE0, 0xF6C0, 0x8040, 0x8040, 0x3C00 };          /* os dois de 0x8040 tem mais 64 KB */
    if (modo < 1 || modo > 9) return 0;
    const uint16_t *r = eco_modo[modo]; int S = (area[modo] + (modo == 7 || modo == 8 ? 0x10000 : 0)) / 2; memset(p, 0, sizeof *p);
    /* posicoes na memoria do PS1, em amostras. escritas: linha 0-3 = SAME DIFF APF1 APF2, por lado */
    int W[2][4], L[2][8]; for (int s = 0; s < 2; s++) {
        W[s][0] = r[10 + s] * 4; W[s][1] = r[18 + s] * 4; W[s][2] = r[26 + s] * 4; W[s][3] = r[28 + s] * 4;
        L[s][ECO_SAME] = r[16 + s] * 4; L[s][ECO_DIFF] = r[24 + s] * 4; L[s][ECO_C1] = r[12 + s] * 4; L[s][ECO_C2] = r[14 + s] * 4; L[s][ECO_C3] = r[20 + s] * 4; L[s][ECO_C4] = r[22 + s] * 4;
        L[s][ECO_A1D] = W[s][2] - r[0] * 4; L[s][ECO_A2D] = W[s][3] - r[1] * 4;
    }
    /* cada leitura pertence a linha cuja escrita passou por ali por ultimo: e a de menor atraso */
    int at[2][8], ln[2][8], mx[8] = { 0 };
    for (int s = 0; s < 2; s++) for (int k = 0; k < 8; k++) {
        int b = 1 << 30, q = 0; for (int w = 0; w < 8; w++) { int d = ((W[w & 1][w >> 1] - L[s][k]) % S + S) % S; if (!d) d = S; if (d < b) { b = d; q = w; } }
        b = (int)((int64_t)b * taxa / 22050 + 2) / 4 * 4; if (b < ECO_BLOCO) b = ECO_BLOCO;
        at[s][k] = b; ln[s][k] = q; if (b > mx[q]) mx[q] = b;
    }
    int pos[8], t = 0; for (int w = 0; w < 8; w++) { t += mx[w] + 2 * ECO_BLOCO; pos[w] = t - ECO_BLOCO; }
    t = (t + 31) / 32 * 32;
    for (int s = 0; s < 2; s++) { for (int k = 0; k < 8; k++) p->pos[s][k] = (pos[ln[s][k]] - at[s][k]) * 2; for (int w = 0; w < 4; w++) p->pos[s][ECO_WSAME + w] = pos[w << 1 | s] * 2; }
    p->tam = t * 2;
    p->v[0] = (int16_t)r[30]; p->v[1] = (int16_t)r[7]; for (int i = 0; i < 4; i++) p->v[2 + i] = (int16_t)r[3 + i] / 2; p->v[6] = (int16_t)r[8]; p->v[7] = (int16_t)r[9];
    /* filtro: y = b*y1 + a*x. O a do PS1 vale para 22050 Hz; em outra taxa, b muda para cortar na mesma frequencia */
    double b = 1 - (int16_t)r[2] / 32768.0, e = 22050.0 / taxa, l = 0; if (b < 0) b = 0;
    if (b > 0) { double z = (b - 1) / (b + 1), z2 = z * z, q = z; for (int i = 1; i < 60; i += 2, q *= z2) l += 2 * q / i; l *= e; double x = 1, u = 1; for (int i = 1; i < 30; i++) { u *= l / i; x += u; } b = x; }       /* b elevado a e, sem math.h */
    double a = 1 - b; for (int j = 0; j < 8; j++) { double c = a; for (int i = j; i < 8; i++, c *= b) p->iir[j][i] = (int16_t)(c * 32767); }
    { double c = b; for (int i = 0; i < 8; i++, c *= b) p->iir[8][i] = (int16_t)(c * 32767); }
    return p->tam;
}
#endif
