# mips-ps1-to-n64

![Versão](https://img.shields.io/badge/vers%C3%A3o-0.18.0-c8102e) ![Plataforma](https://img.shields.io/badge/PS1-para%20N64-2b2b2b) ![SDK](https://img.shields.io/badge/SDK-libdragon-e03c31) ![Dados](https://img.shields.io/badge/dados%20de%20jogo-n%C3%A3o%20inclusos-52525b)

🇧🇷 Português | [🇺🇸 English](#english)

Kit para levar jogos de PlayStation para o Nintendo 64. Foi feito para projetos **já decompilados**: o código do jogo continua chamando as funções do PS1 pelos mesmos nomes, e o kit faz cada uma no N64. Para jogo sem decompilação, há um [tradutor de código de máquina](TRADUTOR.md).

> Não há ISO, ROM nem dado de jogo aqui, só ferramentas e exemplos inventados. O que os conversores geram a partir do seu disco pertence ao jogo: não publique.

## Começar

Você precisa de Python 3 e da [libdragon](https://github.com/DragonMinded/libdragon), branch `preview` (testado com o commit `39d0d609`; ela está mudando de nome para Reality Dev Kit). O módulo `malha` pede também o [Tiny3D](https://github.com/HailToDodongo/tiny3d) compilado.

```sh
python3 novo/novo.py ../meu-port --nome "Meu Port"
cd ../meu-port
make N64_INST=/caminho/da/libdragon
```

A ROM já roda, com um cubo 3D e o controle funcionando. Daí é trocar o exemplo pelo código do seu jogo. O passo a passo está em [`novo/`](novo).

### A partir do disco, sem código-fonte

```bash
python3 converte.py jogo.json ../meu-projeto
```

Sai uma pasta de projeto em arquivos soltos: código traduzido, arquivos do CD iguais aos originais, som em WAV e filmes no formato original. Nada é comprimido e nenhuma ROM é montada. O `LEIAME.md` da pasta mostra onde fica cada ajuste. O JSON está em [TRADUTOR.md](TRADUTOR.md).

**Jogos que já passaram por ele**, no emulador ares-64: Resident Evil 3 (da abertura até a primeira cena), Chrono Trigger (da abertura até o quarto do Crono, com música, diálogo e controle), Hercules (do menu até o meio da primeira fase), Diablo (dos filmes de abertura até a masmorra, com som, combate, inventário e gravação), Tekken 3 (do título até lutas do Arcade) e Castlevania: Symphony of the Night (do título até a luta com o Drácula no prólogo). Nenhum foi jogado do começo ao fim.

## Módulos

Cada um funciona sozinho e tem o próprio manual.

| Módulo | O que faz |
|---|---|
| [`laco/`](laco) | passa para o RSP os laços de desenho do jogo |
| [`novo/`](novo) | cria a pasta do port. Junto vêm `kit.mk`, que liga os módulos, e `psx/`, com os cabeçalhos do PS1 (`libgpu.h`, `libsnd.h`...) |
| [`som/`](som) | efeitos, eco, ruído e música em sequência (SEQ/SEP), a partir dos bancos do PS1 |
| [`dados/`](dados) | converte texturas, paletas, música, fala e vídeo |
| [`sistema/`](sistema) | disco dentro da ROM, controle e save no memory card |
| [`gte/`](gte) | a matemática 3D do PS1 (libgte e macros `gte_*`) |
| [`malha/`](malha) | modelos 3D desenhados pelo chip gráfico, inclusive personagem com ossos e modelo que muda de forma |
| [`desenho/`](desenho) | as primitivas 2D e 3D do PS1 (`POLY_*`, `LoadImage`, OT) e o texto de depuração |
| [bibliotecas](BIBLIOTECAS.md) | o que há e o que falta de cada biblioteca do PS1 (`libgs`, `libpress`, `libmcrd`...) |
| [`ponte/`](ponte) | liga o jogo traduzido a todos os módulos acima, sem escrever nada por jogo |
| [tradutor](TRADUTOR.md) | leva código de máquina do PS1 para o N64, sem decompilação |

## O que é nativo e o que ainda é do PS1

Nenhum módulo interpreta o processador do PS1. Mesmo assim, nem tudo tem a mesma natureza:

- **`malha`, `som`, `sistema` e `dados`:** usam os recursos do N64, com os dados convertidos antes.
- **`gte`:** as contas rodam no processador do N64, mas mantêm os registradores e os arredondamentos do PS1.
- **`desenho`:** é uma **camada do PS1**. Guarda uma cópia da memória de vídeo dele e pinta as primitivas uma a uma. Serve para o jogo aparecer cedo na tela; o que pesa deve ir para o `malha`.

## Resultados

| Módulo | Comparado com o PS1 |
|---|---|
| `gte` | 6 milhões de casos aleatórios contra um emulador de PS1: nenhuma diferença |
| `som` (sequência) | 75 mil notas contra o código original da Sony: cerca de 98% iguais, fora arredondamento |
| `desenho` | sprites iguais ponto a ponto; polígonos girados, 97% iguais ou a um degrau de cor |
| `malha` | dois lutadores do Tekken 3 animados com os passos de uma luta: pose, textura e luz batem, a olho |

| Processador por quadro | Jeito do PS1 | Com `malha` |
|---|---:|---:|
| Anel de 288 quadrados com textura e luz | 23,7 ms | **0,6 ms** |
| Cabeça com expressões, 192 quadrados | 11,2 ms | **1,4 ms** |
| Dois lutadores do Tekken 3, cerca de 2.100 triângulos | não medido | **3,5 ms** |

**Tudo foi medido no emulador [ares-64](https://github.com/AXDOOMER/ares-64), só o tempo de processador.** Ele não mede direito o tempo dos chips gráficos. O kit ainda não foi testado num N64 real.

## Exemplos

Cada pasta de [`examples/`](examples) vira uma ROM com `make N64_INST=/caminho/da/libdragon`. `malha` e `forma` pedem também `T3D=/caminho/do/tiny3d`.

| Exemplo | Mostra |
|---|---|
| `malha`, `forma` | a mesma cena do jeito do PS1 e pela malha, trocando sozinha |
| `desenho`, `gte` | primitivas e contas 3D |
| `som`, `sequencia` | efeitos e música |
| `sistema`, `dados` | disco, controle, save e conversores |
| `hello` | o tradutor |

## O que falta

- Testar em N64 real.
- Kanji na fonte da BIOS (`Krom2RawAdd`): há letras, números, símbolos, hiragana e katakana.
- Baratear os pontos que misturam ossos no `malha`.
- Modulação entre vozes no `som` e `SetDrawStp` no `desenho`.
- Rodar no emulador e no console as bibliotecas novas, até aqui conferidas só no computador ([lista](BIBLIOTECAS.md#conferido)).
- `libhmd`, PMD e as outras funções listadas em [BIBLIOTECAS.md](BIBLIOTECAS.md).

---

<a id="english"></a>

# mips-ps1-to-n64 (English)

A kit for bringing PlayStation games to the Nintendo 64. It is made for projects that are **already decompiled**: the game code keeps calling the PS1 functions by the same names, and the kit carries each one out on the N64. For games without a decompilation there is a [machine code translator](TRADUTOR.md#english).

> There is no ISO, ROM or game data here, only tools and made-up examples. What the converters generate from your disc belongs to the game: do not publish it.

## Getting started

You need Python 3 and [libdragon](https://github.com/DragonMinded/libdragon), `preview` branch (tested with commit `39d0d609`; it is being renamed Reality Dev Kit). The `malha` module also needs a compiled [Tiny3D](https://github.com/HailToDodongo/tiny3d).

```sh
python3 novo/novo.py ../my-port --nome "My Port"
cd ../my-port
make N64_INST=/path/to/libdragon
```

The ROM already runs, with a 3D cube and a working controller. From there, replace the sample with your game's code. Step by step in [`novo/`](novo#english).

### From the disc, without source code

```bash
python3 converte.py game.json ../my-project
```

It writes a project folder of loose files: translated code, CD files identical to the originals, sound as WAV and movies in their original format. Nothing is compressed and no ROM is built. The `LEIAME.md` inside shows where each setting lives.

**Games it has converted**, on the ares-64 emulator: Resident Evil 3 (from the intro to the first scene), Chrono Trigger (from the intro to Crono's room, with music, dialogue and controls), Hercules (from the menu to midway through the first level), Diablo (from the opening movies to the dungeon, with sound, combat, inventory and saving), Tekken 3 (from the title to Arcade fights) and Castlevania: Symphony of the Night (from the title to the prologue fight with Dracula). None has been played from start to finish.

## Modules

Each one works on its own and has its own manual.

| Module | What it does |
|---|---|
| [`laco/`](laco) | moves the game's drawing loops to the RSP (manual in Portuguese) |
| [`novo/`](novo#english) | creates the port folder. Comes with `kit.mk`, which wires the modules, and `psx/`, with the PS1 headers (`libgpu.h`, `libsnd.h`...) |
| [`som/`](som#english) | sound effects, reverb, noise and sequenced music (SEQ/SEP), from the PS1 banks |
| [`dados/`](dados#english) | converts textures, palettes, music, speech and video |
| [`sistema/`](sistema#english) | disc inside the ROM, controller and memory card saves |
| [`gte/`](gte#english) | the PS1's 3D math (libgte and `gte_*` macros) |
| [`malha/`](malha#english) | 3D models drawn by the graphics chip, including characters with bones and models that change shape |
| [`desenho/`](desenho#english) | the PS1's 2D and 3D primitives (`POLY_*`, `LoadImage`, OT) and debug text |
| [libraries](BIBLIOTECAS.md#english) | what exists and what is missing from each PS1 library (`libgs`, `libpress`, `libmcrd`...) |
| [`ponte/`](ponte#english) | connects the translated game to every module above, with nothing written per game |
| [translator](TRADUTOR.md#english) | brings PS1 machine code to the N64, without a decompilation |

## What is native and what is still PS1-shaped

No module interprets the PS1 CPU. Still, they are not all alike:

- **`malha`, `som`, `sistema` and `dados`:** use N64 features, with data converted beforehand.
- **`gte`:** the math runs on the N64 CPU, but keeps the PS1's registers and rounding.
- **`desenho`:** is a **PS1 layer**. It keeps a copy of the PS1 video memory and paints primitives one by one. It gets a game on screen early; whatever is heavy should move to `malha`.

## Results

| Module | Compared with the PS1 |
|---|---|
| `gte` | 6 million random cases against a PS1 emulator: no differences |
| `som` (sequences) | 75 thousand notes against Sony's original code: about 98% equal, apart from rounding |
| `desenho` | sprites equal pixel by pixel; rotated polygons 97% equal or one color step away |
| `malha` | two Tekken 3 fighters animated with the steps of a fight: pose, texture and lighting match, by eye |

| CPU per frame | The PS1 way | With `malha` |
|---|---:|---:|
| Ring of 288 textured, lit quads | 23.7 ms | **0.6 ms** |
| Head with expressions, 192 quads | 11.2 ms | **1.4 ms** |
| Two Tekken 3 fighters, about 2,100 triangles | not measured | **3.5 ms** |

**Everything was measured on the [ares-64](https://github.com/AXDOOMER/ares-64) emulator, CPU time only.** It does not time the graphics chips properly. The kit has not been tested on a real N64 yet.

## Examples

Each folder in [`examples/`](examples) becomes a ROM with `make N64_INST=/path/to/libdragon`. `malha` and `forma` also need `T3D=/path/to/tiny3d`.

| Example | Shows |
|---|---|
| `malha`, `forma` | the same scene the PS1 way and through the mesh, switching by itself |
| `desenho`, `gte` | primitives and 3D math |
| `som`, `sequencia` | sound effects and music |
| `sistema`, `dados` | disc, controller, saves and converters |
| `hello` | the translator |

## What is missing

- Testing on a real N64.
- Kanji in the BIOS font (`Krom2RawAdd`): it has letters, numbers, symbols, hiragana and katakana.
- Cheaper vertices that blend bones in `malha`.
- Voice modulation in `som` and `SetDrawStp` in `desenho`.
- Running the new libraries on the emulator and the console; so far they were only checked on a computer ([list](BIBLIOTECAS.md#english)).
- `libhmd`, PMD and the other functions listed in [BIBLIOTECAS.md](BIBLIOTECAS.md#english).
