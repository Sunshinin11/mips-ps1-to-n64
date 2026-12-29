# desenho: as primitivas do PS1 no N64

🇧🇷 Português | [🇺🇸 English](#english)

Faz um jogo de PS1 já decompilado aparecer na tela do N64 sem reescrever o desenho: `POLY_*`, `SPRT`, `TILE`, `LINE_*`, listas (OT), `LoadImage`, `PutDrawEnv`. Quem pinta é o RDP, o chip de desenho do N64.

> **Isto é uma camada do PS1, e é opcional.** A lista de primitivas e a memória de vídeo de 1024×512 são do PS1, e o processador do N64 as lê enquanto o jogo roda. Não é uma GPU imitada ponto a ponto, mas também não é desenho nativo. Um port que usa este módulo deve dizer isso. O caminho nativo é trocar, parte por parte, por desenho feito para o N64.

Boa para o jogo aparecer cedo e para o que é 2D. **Malha 3D pesada não deve ficar aqui:** o custo por triângulo é do processador. Ela vai para [`malha/`](../malha), chamada do meio da lista por um pacote `DR_NATIVO`.

## Conferido

Quatro cenas de teste, desenhadas pelo N64 e por um rasterizador de PS1 (o do PCSX-ReARMed), comparadas ponto a ponto:

| Cena | Pontos iguais | Até 1 nível de cor (de 32) |
|---|---:|---:|
| figuras e retângulos, em 4, 8 e 16 bits | 100% | 100% |
| os quatro modos de transparência | 83,8% | 100% |
| recorte, janela de textura, desenho fora da tela, cópia da tela | 93,8% | 99,99% |
| polígonos girados, com luz e linhas | 90,4% | 96,8% |

O que sobra na última são texels de borda e textura muito clareada por luz (veja os limites).

Com um jogo de verdade: o port de Symphony of the Night rodou com este módulo no lugar do desenho dele. Fases, menu, título e seleção de arquivo, em 256, 384 e 512 pontos de largura, saíram iguais nas imagens comparadas a olho.

Tudo no emulador ares-64; ainda não em N64 real.

## Quanto custa

Processador do N64, por primitiva, com 200 iguais na tela:

| Primitiva | µs |
|---|---:|
| `TILE` | 4 |
| `SPRT` 16×16 | 11 |
| `POLY_F3` | 23 |
| `POLY_G4` | 41 |
| `POLY_GT3` | 61 |
| `POLY_FT4` girado | 77 |
| `SPRT` 32×32 que soma luz | 72 |

Um quadro a 60 FPS tem 16.700 µs para tudo. Quinhentos triângulos com textura e luz já passam disso.

## Como usar

**Polígonos no RSP (`rsp_poli64.S`):** o polígono opaco com textura de 4 ou 8 bits até 64×64, ou sem textura, vai quase como veio na lista; o RSP prende a textura e monta o triângulo. Mistura, luz acima de 128, janela de textura e desenho fora da tela continuam no processador, na mesma ordem. Nas quatro cenas de teste, de 99,7% a 100% dos pontos são iguais aos do outro caminho. `-DTELA64_SEM_RSP` desliga. O microcódigo vem dos ports de Driver 2 e Tekken 3.

**Imagem de tela inteira (`LoadImage` dentro da tela):** quem converte e grava é o RSP (`rsp_tela64.S`), direto na tela em montagem. Uma de 320×240 ocupa o processador por 1,3 ms e o RSP por 5,4 ms (ares-64). Vale para largura e posição múltiplas de 8 e até 512 pontos; o resto segue pelo processador. `testes/imagem` compara os dois caminhos ponto a ponto. Quem monta o projeto sem o `kit.mk` precisa ligar também `rsp_tela64.S` (veja `examples/desenho/Makefile`).

Precisa do Expansion Pak (a memória de vídeo ocupa 1 MB, e as telas, mais) e da libdragon `preview`, com `LIBDRAGON_PREVIEW = 2` no Makefile. Compile `tela64.c` e `psyq_gpu.c` com o jogo e use `psyq_gpu.h` no lugar do `libgpu.h`:

```c
#include "psyq_gpu.h"

ResetGraph(0);
ClearOTagR(ot, 256);
setPolyFT4(p); setXYWH(p, 10, 20, 64, 64); setUVWH(p, 0, 0, 64, 64); addPrim(&ot[5], p);
DrawSync(0); VSync(0);
PutDispEnv(&disp); PutDrawEnv(&draw); DrawOTag(&ot[255]);
```

- **O quadro termina no `PutDispEnv`.** Tudo que foi desenhado antes dele aparece.
- **Ordem dos bytes no `LoadImage`:** ele espera os dados como vieram do disco. Imagem ou paleta que o próprio jogo calcula em `u_short` vai por `LoadImage16`. Se for difícil achar cada caso, `psyq_gpu_modo` recebe o endereço e responde qual é.
- **Fundo não limpo:** como no PS1, o quadro começa com a imagem anterior daquela área. Se o jogo sempre cobre a tela, `tela64_conserva(false)` economiza essa cópia.
- **Som durante a espera:** `tela64_ocioso = som_passo;`
- **Pacote próprio:** defina `TELA64_EXTRA` ao compilar para tratar pacotes com tamanho `0x40` por uma função do projeto, por exemplo uma camada inteira de ladrilhos.
- `tela64_info` diz quantas primitivas e quantos µs o último quadro gastou.

## Limites

- **Polígono com luz por canto acima de 192** e textura clara: o ponto pode ficar até um quarto mais escuro que no PS1.
- **Transparência que soma ou subtrai** é exata até 90 mil pontos por quadro. Depois, usa uma mistura aproximada, mais leve.
- **Textura de 16 bits** com cor acima de 128 não clareia.
- `SetDrawStp` (máscara), cor de 24 bits e ruído de cor (dither) não existem. `FntPrint` usa a fonte do SDK, sem as cores (`~c`). O jogo entrelaçado de 640×480 funciona no ares-64, mas pede o Expansion Pak.
- Só para projeto decompilado. Código traduzido pelo `ps1aot.py` guarda os pacotes em outra ordem.

## Arquivos

| Arquivo | Conteúdo |
|---|---|
| `psyq_gpu.h`, `psyq_gpu.c` | nomes, estruturas e macros da libgpu |
| `tela64.h`, `tela64.c` | a lista vira comandos do RDP; memória de vídeo |
| `../examples/desenho` | as quatro cenas |

---

<a id="english"></a>

# desenho: PS1 primitives on the N64

Gets an already decompiled PS1 game on the N64 screen without rewriting its drawing code: `POLY_*`, `SPRT`, `TILE`, `LINE_*`, ordering tables, `LoadImage`, `PutDrawEnv`. The painting is done by the RDP, the N64's drawing chip.

> **This is a PS1 layer, and it is optional.** The primitive list and the 1024×512 video memory belong to the PS1, and the N64 CPU reads them while the game runs. It is not a GPU imitated pixel by pixel, but it is not native drawing either. A port that uses this module should say so. The native path is to replace it, piece by piece, with drawing made for the N64.

Good for getting the game on screen early and for 2D. **Heavy 3D meshes should not stay here:** the cost per triangle falls on the CPU. They go to [`malha/`](../malha), called from the middle of the list by a `DR_NATIVO` packet.

## Checked

Four test scenes, drawn by the N64 and by a PS1 rasterizer (PCSX-ReARMed's), compared pixel by pixel:

| Scene | Equal pixels | Within 1 color level (of 32) |
|---|---:|---:|
| sprites and rectangles, 4, 8 and 16 bit | 100% | 100% |
| the four transparency modes | 83.8% | 100% |
| clipping, texture window, off-screen drawing, screen copy | 93.8% | 99.99% |
| rotated polygons, lighting and lines | 90.4% | 96.8% |

What is left in the last one are texels at edges and textures strongly brightened by lighting (see the limits).

With a real game: the Symphony of the Night port ran with this module in place of its own drawing code. Stages, menu, title and file select, at 256, 384 and 512 pixels wide, looked the same in the images compared by eye.

All in the ares-64 emulator; not on a real N64 yet.

## Cost

N64 CPU time per primitive, with 200 of the same kind on screen:

| Primitive | µs |
|---|---:|
| `TILE` | 4 |
| `SPRT` 16×16 | 11 |
| `POLY_F3` | 23 |
| `POLY_G4` | 41 |
| `POLY_GT3` | 61 |
| rotated `POLY_FT4` | 77 |
| 32×32 `SPRT` that adds light | 72 |

A 60 FPS frame has 16,700 µs for everything. Five hundred textured and lit triangles already exceed that.

## Usage

It needs the Expansion Pak (video memory takes 1 MB, and the framebuffers more) and libdragon `preview`, with `LIBDRAGON_PREVIEW = 2` in the Makefile. Compile `tela64.c` and `psyq_gpu.c` with the game and use `psyq_gpu.h` instead of `libgpu.h`:

```c
#include "psyq_gpu.h"

ResetGraph(0);
ClearOTagR(ot, 256);
setPolyFT4(p); setXYWH(p, 10, 20, 64, 64); setUVWH(p, 0, 0, 64, 64); addPrim(&ot[5], p);
DrawSync(0); VSync(0);
PutDispEnv(&disp); PutDrawEnv(&draw); DrawOTag(&ot[255]);
```

- **The frame ends at `PutDispEnv`.** Everything drawn before it is shown.
- **Byte order in `LoadImage`:** it expects data as it came from the disc. An image or palette the game computes itself as `u_short` goes through `LoadImage16`. If finding each case is hard, `psyq_gpu_modo` receives the address and answers which one it is.
- **Background not cleared:** as on the PS1, the frame starts with the previous image of that area. If the game always covers the screen, `tela64_conserva(false)` saves that copy.
- **Sound while waiting:** `tela64_ocioso = som_passo;`
- **Custom packet:** define `TELA64_EXTRA` at compile time to handle packets of length `0x40` with a project function, for example a whole tile layer.
- `tela64_info` tells how many primitives and how many µs the last frame took.

## Limits

- **Polygons lit per corner above 192** with a bright texture: a pixel may come out up to a quarter darker than on the PS1.
- **Transparency that adds or subtracts** is exact up to 90 thousand pixels per frame. After that it uses a lighter, approximate blend.
- **16-bit textures** with a color above 128 are not brightened.
- `SetDrawStp` (mask), 24-bit color and dithering do not exist. `FntPrint` uses the SDK font, without colors (`~c`). Interlaced 640×480 games work on ares-64, but need the Expansion Pak.
- Decompiled projects only. Code translated by `ps1aot.py` stores packets in a different order.

## Files

| File | Contents |
|---|---|
| `psyq_gpu.h`, `psyq_gpu.c` | libgpu names, structures and macros |
| `tela64.h`, `tela64.c` | the list becomes RDP commands; video memory |
| `../examples/desenho` | the four scenes |

## Com a ponte

- `rsp_pac64.S`: o RSP busca o pacote do PS1 na memoria do jogo e monta o triangulo; a CPU so confere a textura.
- `MoveImage` de um canto da tela para outro e copiado pelo RDP, sem passar pela CPU (tremor e distorcao de tela). Se origem e destino se cruzam, a copia continua na CPU.
