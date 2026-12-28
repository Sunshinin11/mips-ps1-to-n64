/* malha64: modelos 3D do PS1 desenhados pelo Tiny3D (pontos, luz e corte no RSP; z-buffer). Desenho nativo: nao ha primitiva nem lista do PS1 aqui.
 * Do PS1 ficam so as unidades: MATRIX, angulos e cores como o jogo ja calcula. O arquivo .m64 sai de malha.py. */
#ifndef MALHA64_H
#define MALHA64_H
#include <libdragon.h>
#include <t3d/t3d.h>
#ifndef PSYQ_GTE_H
#include "psyq_gte.h"
#endif
typedef struct { int16_t c[3]; uint8_t casas, tipo; uint32_t raio; uint16_t ngrupos, ntri; struct M64Grupo *g; rspq_block_t *b;       /* tipo: 0 rigido, 1 forma, 2 ossos */
    uint16_t nv, npontos, nmeios, nnormais, nmeiosn, nossos; T3DVertPacked *v; uint16_t (*mapa)[2], (*meios)[2]; int16_t (*esfera)[4]; struct M64Copia *copias; } M64Obj;
typedef struct Malha64 { char id[4]; uint16_t nobj, ntex; M64Obj *o; struct M64Tex *t; } Malha64;
/* uma vez, depois do rdpq_init e do display_init. matrizes: quantos objetos desenhados por quadro, no maximo */
void malha64_init(int matrizes);
Malha64 *malha64_abre(const char *arquivo);                 /* "rom:/casa.m64" */
void malha64_fecha(Malha64 *m);                             /* so depois de rspq_wait() */
/* camera do PS1: tela (w, h), centro (SetGeomOffset) e distancia (SetGeomScreen). perto e longe: do z-buffer, nas unidades do jogo */
typedef struct { int w, h, ox, oy, dist; float perto, longe; bool suave;      /* suave: filtra a textura; falso = pontos, como no PS1 */
    int x, y, pw, ph; float ey; } M64Camera;                /* ey: quanto o jogo ja estica o y nas matrizes por causa do formato da tela (0 = nada). Sem dizer, a luz sai torta */
                             /* onde isso cai na tela do N64; pw = 0: no canto e do mesmo tamanho. Jogo de 384x480 em 320x240: w 384, h 480, pw 320, ph 240 */
/* comeca a parte 3D do quadro, com a tela ja presa (rdpq_attach com z-buffer) e o z limpo */
void malha64_comeca(const M64Camera *c);
/* luz de todos os objetos seguintes. luz: ate 3 direcoes (linhas) no mundo; cor: SetColorMatrix; fundo: SetBackColor (0-255) */
void malha64_luz(const MATRIX *luz, const MATRIX *cor, int r, int g, int b);
void malha64_neblina(float perto, float longe, color_t cor); /* nas unidades do jogo; depois de malha64_comeca, a cada quadro. 0, 0 desliga. Nao vale para as partes transparentes */
/* m: do objeto para a camera (o que o jogo passa a SetRotMatrix e SetTransMatrix). camera: rotacao do mundo para a camera, para girar a luz; NULL = a luz ja
 * esta no espaco da camera. Devolve falso se o objeto esta todo fora da tela */
bool malha64_desenha(const Malha64 *m, int obj, const MATRIX *mat, const MATRIX *camera);
/* igual, com o que ja esta carregado por SetRotMatrix, SetTransMatrix, SetLightMatrix, SetColorMatrix e SetBackColor: troca um laco de RotAverageNclip3 +
 * NormalColorCol + addPrim por uma chamada */
bool malha64_desenha_gte(const Malha64 *m, int obj);
/* --- modelo que muda de forma (malha.py com forma=True ou --forma): rosto, pano, quadros de animacao. Uma M64Forma por boneco na tela */
typedef struct { const Malha64 *m; int obj; T3DVertPacked *v[3]; int q, mexeu; SVECTOR *t; int16_t c[3]; uint32_t raio; } M64Forma;
M64Forma *malha64_forma(const Malha64 *m, int obj);
void malha64_forma_fecha(M64Forma *f);                      /* so depois de rspq_wait() */
/* os pontos (e normais; NULL = as do arquivo) deste quadro, na ordem do modelo. No maximo uma vez por quadro; quadro sem mudanca nao precisa chamar */
void malha64_poe(M64Forma *f, const SVECTOR *pontos, const SVECTOR *normais);
bool malha64_desenha_forma(const M64Forma *f, const MATRIX *mat, const MATRIX *camera);
bool malha64_desenha_forma_gte(const M64Forma *f);
/* contas de animacao do PS1. s = a + (b - a) * t / 4096 */
void malha64_mistura(SVECTOR *s, const SVECTOR *a, const SVECTOR *b, int t, int n);
/* s = base + soma(dif[i] * peso[i]) / 4096: as expressoes de rosto (MIMe) */
void malha64_mime(SVECTOR *s, const SVECTOR *base, const SVECTOR *const *dif, const long *peso, int ndif, int n);
/* --- personagem com ossos (malha.py com ossos=N): uma matriz do osso para a camera por osso. Uma face pode ligar ossos diferentes. Usa a luz de malha64_luz.
 * Costura (canto que mistura ossos): o processador calcula so esses pontos. Gasta uma matriz de malha64_init por osso, e mais uma se houver costura */
bool malha64_desenha_ossos(const Malha64 *m, int obj, const MATRIX *ossos, const MATRIX *camera);
void malha64_termina(void);                                 /* devolve o rdpq para o resto do desenho */
extern struct Malha64Info { uint32_t objetos, fora, triangulos; } malha64_info;    /* do quadro atual: pedidos, descartados por estar fora da tela, triangulos mandados ao RSP */
#endif
