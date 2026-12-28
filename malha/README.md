# malha: modelos 3D do PS1 no RSP

🇧🇷 Português | [🇺🇸 English](#english)

No PS1, cada face passa pelo processador: projeta, testa a frente, ilumina, monta a primitiva e põe na lista. Aqui o modelo é convertido **no computador**, antes de montar a ROM, e em jogo cada objeto é **uma chamada**. Pontos, luz e corte ficam no RSP, com o [Tiny3D](https://github.com/HailToDodongo/tiny3d); a ordem das faces fica no z-buffer.

**É desenho nativo:** não há primitiva, lista nem memória de vídeo do PS1. Do PS1 ficam só as unidades: `MATRIX`, ângulos, câmera, luz e cor (128 = cheia), para o código decompilado continuar como está.

| | |
|---|---|
| `malha.py` | converte: modelo TMD + texturas TIM → `.m64`. Também é biblioteca, para jogo com formato próprio |
| `malha64.c/.h` | abre o `.m64` e desenha |

## Quanto custa

Processador do N64 por quadro, mesma cena, mesmas matrizes ([`examples/malha`](../examples/malha)):

| Cena | Jeito do PS1 (`gte/` + `desenho/`) | Malha |
|---|---:|---:|
| anel de 288 quadrados com textura e luz | 23,7 ms | **0,6 ms** |
| cubo de 6 quadrados | 0,7 ms | 0,6 ms |
| cena inteira do exemplo | 72,4 ms | **0,8 ms** |

A malha custa quase o mesmo com qualquer número de faces; o ganho está em modelo grande. A cena inteira é um caso ruim para o jeito do PS1, por causa do piso com textura de 256×256.

Medido no ares-64, **só o processador**. O ares não mede direito o tempo do RSP e do RDP, então o quadro completo só dá para saber em N64 real, onde isto ainda não rodou.

## Usar

```sh
python3 malha.py lista ARQUIVO...                      # acha modelos TMD, mesmo dentro de outros arquivos
python3 malha.py tmd casa.m64 casa.tmd parede.tim telhado.tim
```

```c
#include "malha64.h"
malha64_init(64);                                      // até 64 objetos por quadro
Malha64 *casa = malha64_abre("rom:/casa.m64");
// a cada quadro, com a tela presa junto com o z-buffer e o z limpo:
M64Camera c = { .w = 320, .h = 240, .ox = 160, .oy = 120, .dist = 300, .perto = 50, .longe = 6000 };
malha64_comeca(&c);                                    // ox, oy = SetGeomOffset; dist = SetGeomScreen
SetRotMatrix(&m); SetTransMatrix(&m); SetLightMatrix(&l); SetColorMatrix(&cor); SetBackColor(50, 50, 60);   // como o jogo já faz
malha64_desenha_gte(casa, 0);                          // no lugar do laço RotAverageNclip3 + NormalColorCol + addPrim
malha64_termina();
```

- **Sem o módulo `gte/` carregado:** `malha64_luz` uma vez e `malha64_desenha(casa, 0, &m, &camera)` por objeto.
- **Junto com `desenho/`:** um pacote `DR_NATIVO` na lista chama a sua função na vez dele. Assim o 3D vai para a malha e o resto do jogo (menus, placar) continua como está. Use `tela64_z(display_get_zbuf)`.
- **Formato próprio de modelo:** `from malha import Malha, Vram` e `objeto.face(pos, cor, normal, uv, pagina, clut, dupla, semi)`. O exemplo está no começo do `malha.py`.
- **Compilar:** Tiny3D já compilado e `include $(T3D)/t3d.mk` no Makefile. Testado com o Tiny3D `f81bd5b`.

O conversor corta sozinho a face cuja textura não cabe na memória de textura do N64 (4 KB), junta as faces por material e monta as tiras.

## Conferido

- Contra o jeito do PS1, na mesma pose: contorno igual, com diferença só na linha da borda (anel: 236 pontos em 12 mil). Luz das faces lisas igual ou a um degrau de cor (de 32).
- Mundo 7 vezes maior: 5 pontos de diferença no contorno, em 48 mil.
- Um modelo de disco de PS1, de 560 faces, convertido e desenhado inteiro.

## O que sai diferente do PS1

- **Textura sem entortar e face perto da câmera sem sumir.** O N64 corrige a perspectiva e corta a face; o PS1 não. Quem quer o defeito original usa `desenho/`.
- **Transparência que soma ou subtrai** é aproximada: exata em fundo escuro, mais fraca em fundo claro. Nunca passa do branco nem dá a volta.
- **Peças transparentes** não são ordenadas entre si: desenhe por último, da mais longe para a mais perto.
- **Truque de ordem na lista** (face forçada para frente ou para trás) não existe com z-buffer.
- **Cor acima de 128** em face com textura não clareia além da textura.
- **Matriz com escala desigual** (objeto esticado) desenha certo, mas a luz é aproximada.
- A **neblina** não vale para as partes transparentes.

## O que falta

- Modelo que muda de forma ponto a ponto (rosto, pano). Personagem feito de peças rígidas funciona: uma chamada por peça.
- TMD com degradê sobre textura sem luz e outros tipos raros foram escritos pela documentação e não testados todos.

---

<a name="english"></a>
# malha: PS1 3D models on the RSP

On the PS1 every face goes through the CPU: project, test facing, light, build the primitive, link it. Here the model is converted **on your computer** before the ROM is built, and in game each object is **one call**. Vertices, lighting and clipping run on the RSP through [Tiny3D](https://github.com/HailToDodongo/tiny3d); face order is left to the z-buffer.

**This is native drawing:** no PS1 primitive, list or video memory. Only the PS1 units remain (`MATRIX`, angles, camera, light, color with 128 = full), so decompiled code can stay as it is.

| | |
|---|---|
| `malha.py` | converter: TMD model + TIM textures → `.m64`. Also a library, for games with their own model format |
| `malha64.c/.h` | opens the `.m64` and draws it |

## What it costs

N64 CPU per frame, same scene, same matrices ([`examples/malha`](../examples/malha)):

| Scene | The PS1 way (`gte/` + `desenho/`) | Mesh |
|---|---:|---:|
| ring of 288 textured, lit quads | 23.7 ms | **0.6 ms** |
| cube of 6 quads | 0.7 ms | 0.6 ms |
| the whole example scene | 72.4 ms | **0.8 ms** |

The mesh costs about the same whatever the face count, so large models gain the most. The whole scene is a bad case for the PS1 way because of its floor with a 256×256 texture.

Measured on ares-64, **CPU only**. ares does not time the RSP and RDP properly, so full frame time can only be known on a real N64, where this has not run yet.

## Using it

```sh
python3 malha.py lista FILE...                         # finds TMD models, even inside other files
python3 malha.py tmd house.m64 house.tmd wall.tim roof.tim
```

```c
#include "malha64.h"
malha64_init(64);                                      // up to 64 objects per frame
Malha64 *house = malha64_abre("rom:/house.m64");
// every frame, with the screen attached together with a cleared z-buffer:
M64Camera c = { .w = 320, .h = 240, .ox = 160, .oy = 120, .dist = 300, .perto = 50, .longe = 6000 };   // perto/longe = near/far
malha64_comeca(&c);                                    // ox, oy = SetGeomOffset; dist = SetGeomScreen
SetRotMatrix(&m); SetTransMatrix(&m); SetLightMatrix(&l); SetColorMatrix(&col); SetBackColor(50, 50, 60);   // as the game already does
malha64_desenha_gte(house, 0);                         // replaces the RotAverageNclip3 + NormalColorCol + addPrim loop
malha64_termina();
```

- **Without loading `gte/` state:** `malha64_luz` once, then `malha64_desenha(house, 0, &m, &camera)` per object.
- **Together with `desenho/`:** a `DR_NATIVO` packet in the list calls your function when its turn comes. 3D goes to the mesh while the rest of the game (menus, HUD) stays as it is. Use `tela64_z(display_get_zbuf)`.
- **Custom model format:** `from malha import Malha, Vram` and `object.face(pos, cor, normal, uv, pagina, clut, dupla, semi)`. There is a sample at the top of `malha.py`.
- **Building:** a compiled Tiny3D and `include $(T3D)/t3d.mk` in the Makefile. Tested with Tiny3D `f81bd5b`.

The converter splits faces whose texture does not fit in N64 texture memory (4 KB), groups faces by material and builds the strips.

## Checked

- Against the PS1 way in the same pose: same outline, differing only along the edge line (ring: 236 pixels out of 12 thousand). Flat face lighting is equal or one color step (of 32) away.
- World 7 times larger: 5 pixels of outline difference out of 48 thousand.
- One model from a PS1 disc, 560 faces, converted and drawn whole.

## What looks different from the PS1

- **Textures do not warp and faces near the camera do not vanish.** The N64 corrects perspective and clips; the PS1 does not. If you want the original flaw, use `desenho/`.
- **Adding or subtracting transparency** is approximate: exact over dark backgrounds, weaker over bright ones. It never exceeds white or wraps around.
- **Transparent parts** are not sorted among themselves: draw them last, far to near.
- **List order tricks** (a face forced to front or back) do not exist with a z-buffer.
- **Color above 128** on textured faces does not brighten beyond the texture.
- **Matrices with uneven scale** (stretched objects) draw correctly, but lighting is approximate.
- **Fog** does not apply to transparent parts.

## Missing

- Models that change shape vertex by vertex (faces, cloth). Characters made of rigid parts work: one call per part.
- TMD unlit gradients over textures and other rare kinds were written from the documentation and not all tested.
