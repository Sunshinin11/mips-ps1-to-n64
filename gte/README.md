# gte: a matemática 3D do PS1

🇧🇷 Português | [🇺🇸 English](#english)

O PS1 tem um chip só para girar, projetar e iluminar pontos, o GTE. O N64 não tem esse chip. Este módulo faz as mesmas contas no processador do N64 e dá os **mesmos números**, bit a bit. Isso importa porque muitos jogos usam o resultado na lógica (mira, colisão, ordem de desenho), e não só na imagem.

Serve para os dois tipos de projeto:

| Projeto | O que usar |
|---|---|
| já decompilado, em C | `psyq_gte.h`: as funções da libgte (`RotTransPers`, `RotMatrix`...) e as macros `gte_*`, com os mesmos nomes |
| traduzido pelo `ps1aot.py` | `"gte": true` no JSON: as instruções do GTE passam a ser traduzidas |
| código novo | `gte64_lote.h`: vários pontos de uma vez |

## Conferido

- **As 22 operações do GTE:** 6 milhões de casos ao acaso contra o GTE do emulador PCSX-ReARMed, com valores extremos e aviso de estouro. Nenhuma diferença.
- **71 funções da libgte:** 20 mil entradas cada, contra o código original de um jogo de PS1. Nenhuma diferença no que elas devolvem.
- **O tradutor:** as mesmas 71 funções, traduzidas do código de máquina e rodando no N64, 300 entradas cada. Nenhuma diferença.
- **No N64:** `examples/gte` e `examples/hello` conferem sozinhos.

Tudo no emulador ares-64; ainda não em N64 real. As demais funções de `psyq_gte.c` (`SetFogFar`, `ApplyMatrixSV`, `Intpl` e outras poucas) foram escritas pela documentação e não têm um original com que comparar aqui.

## Quanto custa

Ciclos do processador do N64 (93,75 milhões por segundo), com o código já no cache:

| Operação | Com aviso | Sem aviso |
|---|---:|---:|
| `gte_rtps`, projetar 1 ponto | 336 | 298 |
| `gte_rtpt`, projetar 3 pontos | 800 | 699 |
| `gte_rtv0`, girar 1 ponto | 134 | 132 |
| `gte_nccs`, luz de 1 ponto | 322 | 302 |
| `gte_nclip`, frente ou costas | 50 | 44 |
| `gte64_lote`, por ponto | 228 | — |

**Leia antes de esperar milagre:** o chip do PS1 projeta um ponto em cerca de 0,44 µs. Aqui são 3,6 µs, ou 2,4 µs em lote. Mil pontos por quadro custam uns 2,4 ms em lote. Para a lógica do jogo e para cenas leves, isso basta. Para desenhar malhas pesadas, o certo é mandar os pontos para o RSP, o outro processador do N64, e usar este módulo só onde o jogo lê o resultado.

## Como usar em projeto decompilado

Compile `gte64.c` e `psyq_gte.c` (e `gte64_lote.c`, se usar) junto com o jogo e troque o cabeçalho da libgte por `psyq_gte.h`:

```c
#include "psyq_gte.h"

InitGeom(); SetGeomOffset(160, 120); SetGeomScreen(320);
RotMatrix(&angulo, &m); TransMatrix(&m, &posicao);
gte_SetRotMatrix(&m); gte_SetTransMatrix(&m);
gte_ldv3(&v[0], &v[1], &v[2]); gte_rtpt(); gte_nclip(); gte_stopz(&area);
```

- **Já tem um `libgte.h`?** Defina `PSYQ_GTE_TIPOS` antes do include, e valem os tipos do seu projeto.
- **`GTE64_FLAG=0`** ao compilar `gte64.c` tira o cálculo do aviso de estouro (`gte_stflg`), que fica sempre zero. Use só se o jogo não lê esse aviso. O teste do exemplo precisa dele ligado.
- **Ordem dos dados:** `SVECTOR`, `MATRIX` e `CVECTOR` ficam como o C do N64 as guarda. Código que junta x e y num `long` por conta própria precisa ser revisto, como em qualquer port.

Uma malha inteira, calculando cada ponto uma vez só:

```c
G64Ponto p[200]; uint16_t frente[300];
gte64_lote(p, vertices, 200, sizeof(SVECTOR));
int n = gte64_frente(p, faces, 300, frente);      /* quais faces estão de frente */
```

## GTE no código traduzido

Com `"gte": true`, o `translate.py` grava também `gte_ops.c` e `gte_ops.S`, só com as contas que aquele jogo usa. Mover um valor vira um `lw`/`sw`, e cada operação vira uma chamada a uma função com a conta já resolvida.

- Compile **tudo** com `-DGTE64_PS1`, e inclua `gte64.c`.
- Compile `gte_ops.c` com os registradores preservados (`-fcall-saved-2` a `-15`, `-24` e `-25`). O `Makefile` de `examples/hello` mostra como.
- O aviso de estouro só é calculado onde o jogo o lê. A ferramenta descobre isso sozinha; `"gte_flag": true` calcula sempre.

## O que ainda é do PS1

- **A área de trabalho `gte64`** guarda os campos do GTE (pontos, matrizes, resultados), porque o jogo deixa valores ali entre uma conta e outra. Não há instrução sendo decodificada em execução. `gte64_lote` só lê dela a câmera.
- **O arredondamento e os limites do GTE** são mantidos de propósito, inclusive a tabela de seno das rotações, que tem um passo de diferença do seno exato.
- Depois de funções de matriz como `MulMatrix0`, os campos de rascunho não guardam as mesmas sobras do PS1. As matrizes carregadas, sim.

## Arquivos

| Arquivo | Conteúdo |
|---|---|
| `gte64_ops.h` | as contas |
| `gte64.c`, `gte64.h` | a área de trabalho e uma função por operação |
| `psyq_gte.c`, `psyq_gte.h` | nomes da libgte e macros `gte_*` |
| `gte64_lote.c`, `gte64_lote.h` | vários pontos de uma vez |
| `gte64_aot.h`, `gte64_aot.inc` | ligação com o código traduzido |
| `tabelas.py` | gera as tabelas (`.inc`) por fórmula |

---

<a id="english"></a>

# gte: the PS1's 3D math

The PS1 has a chip just for rotating, projecting and lighting points, the GTE. The N64 has no such chip. This module does the same math on the N64 CPU and gives the **same numbers**, bit for bit. That matters because many games use the result in their logic (aiming, collision, draw order), not only in the picture.

It serves both kinds of project:

| Project | What to use |
|---|---|
| already decompiled, in C | `psyq_gte.h`: the libgte functions (`RotTransPers`, `RotMatrix`...) and the `gte_*` macros, same names |
| translated by `ps1aot.py` | `"gte": true` in the JSON: GTE instructions are translated too |
| new code | `gte64_lote.h`: many points at once |

## Checked

- **The 22 GTE operations:** 6 million random cases against the PCSX-ReARMed emulator's GTE, extreme values and overflow flag included. No difference.
- **71 libgte functions:** 20 thousand inputs each, against the original code from a PS1 game. No difference in what they return.
- **The translator:** the same 71 functions, translated from machine code and running on the N64, 300 inputs each. No difference.
- **On the N64:** `examples/gte` and `examples/hello` check themselves.

All in the ares-64 emulator; not on a real N64 yet. The remaining functions in `psyq_gte.c` (`SetFogFar`, `ApplyMatrixSV`, `Intpl` and a few others) were written from documentation and have no original to compare with here.

## Cost

N64 CPU cycles (93.75 million per second), with the code already cached:

| Operation | With flag | Without flag |
|---|---:|---:|
| `gte_rtps`, project 1 point | 336 | 298 |
| `gte_rtpt`, project 3 points | 800 | 699 |
| `gte_rtv0`, rotate 1 point | 134 | 132 |
| `gte_nccs`, light 1 point | 322 | 302 |
| `gte_nclip`, front or back | 50 | 44 |
| `gte64_lote`, per point | 228 | — |

**Read this before expecting miracles:** the PS1 chip projects a point in about 0.44 µs. Here it takes 3.6 µs, or 2.4 µs in a batch. A thousand points per frame cost about 2.4 ms batched. That is enough for game logic and light scenes. To draw heavy meshes, send the points to the RSP, the N64's other processor, and use this module only where the game reads the result.

## Using it in a decompiled project

Compile `gte64.c` and `psyq_gte.c` (and `gte64_lote.c`, if used) with the game and replace the libgte header with `psyq_gte.h`:

```c
#include "psyq_gte.h"

InitGeom(); SetGeomOffset(160, 120); SetGeomScreen(320);
RotMatrix(&angle, &m); TransMatrix(&m, &position);
gte_SetRotMatrix(&m); gte_SetTransMatrix(&m);
gte_ldv3(&v[0], &v[1], &v[2]); gte_rtpt(); gte_nclip(); gte_stopz(&area);
```

- **Already have a `libgte.h`?** Define `PSYQ_GTE_TIPOS` before the include and your project's types are used.
- **`GTE64_FLAG=0`** when compiling `gte64.c` drops the overflow flag (`gte_stflg`), which then always reads zero. Use it only if the game never reads the flag. The example's test needs it on.
- **Data order:** `SVECTOR`, `MATRIX` and `CVECTOR` are stored the way C stores them on the N64. Code that packs x and y into a `long` by hand must be reviewed, as in any port.

A whole mesh, computing each point only once:

```c
G64Ponto p[200]; uint16_t front[300];
gte64_lote(p, vertices, 200, sizeof(SVECTOR));
int n = gte64_frente(p, faces, 300, front);       /* which faces point at the camera */
```

## GTE in translated code

With `"gte": true`, `translate.py` also writes `gte_ops.c` and `gte_ops.S`, holding only the operations that game uses. Moving a value becomes an `lw`/`sw`, and each operation becomes a call to a function with that math already resolved.

- Compile **everything** with `-DGTE64_PS1`, and include `gte64.c`.
- Compile `gte_ops.c` with registers preserved (`-fcall-saved-2` to `-15`, `-24` and `-25`). The `examples/hello` `Makefile` shows how.
- The overflow flag is computed only where the game reads it. The tool works that out; `"gte_flag": true` always computes it.

## What is still PS1-shaped

- **The `gte64` work area** holds the GTE fields (points, matrices, results), because games leave values there between operations. No instruction is decoded at run time. `gte64_lote` only reads the camera from it.
- **GTE rounding and limits** are kept on purpose, including the rotation sine table, which is one step away from the exact sine.
- After matrix functions such as `MulMatrix0`, the scratch fields do not hold the same leftovers as on the PS1. The loaded matrices do.

## Files

| File | Contents |
|---|---|
| `gte64_ops.h` | the math |
| `gte64.c`, `gte64.h` | the work area and one function per operation |
| `psyq_gte.c`, `psyq_gte.h` | libgte names and `gte_*` macros |
| `gte64_lote.c`, `gte64_lote.h` | many points at once |
| `gte64_aot.h`, `gte64_aot.inc` | link with translated code |
| `tabelas.py` | generates the tables (`.inc`) from formulas |
