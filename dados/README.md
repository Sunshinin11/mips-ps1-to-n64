# dados: textura, paleta, música, fala e vídeo

🇧🇷 Português | [🇺🇸 English](#english)

Transforma os dados do disco de PS1 em formatos do N64 **no computador**, antes de montar a ROM. No console só toca e desenha o que já está pronto.

| Entra | Ferramenta | Sai | No N64 |
|---|---|---|---|
| textura TIM e suas paletas | `tim.py` | `.sprite` e `.pal` | sprites do SDK |
| textura em formato próprio do jogo | `cor64.h` | — | converte uma vez, ao carregar |
| música e fala (XA) | `xa.py` | `.wav64` e `xa.tab` | `xa64.c` |
| vídeo (STR) | `filme.py` | `.h264` e `.wav64` | `filme64.c` |

## Medido

No emulador ares-64; ainda não em N64 real.

- **Texturas:** 380 TIMs reais conferidas no N64, ponto a ponto e cor a cor, contra o original: todas iguais. No disco do Tekken 3 a ferramenta achou 8.920, dentro de outros arquivos.
- **Música e fala:** as 533 gravações do Symphony of the Night foram pedidas com os mesmos comandos de CD do jogo e todas tocaram no lugar certo. Abrir cada uma levou até 2,3 ms.
- **Vídeo:** três filmes de dois jogos, no tempo certo e com som.

**Por que ULC, e não Opus, na música** (mesma música, 32 kHz, estéreo):

| | Processador por quadro | Pior caso | Tamanho |
|---|---:|---:|---:|
| ULC | 0,7 ms | 1,4 ms | 43 kbps |
| Opus | 6,7 ms | 17,6 ms | 68 kbps |

O Opus soa um pouco melhor nos agudos, mas o pior caso gasta um quadro inteiro de 60 FPS. Continua disponível com `--formato opus`.

## Como usar

```bash
export N64_INST=/caminho/da/instalacao/do/SDK

python3 dados/tim.py lista arquivos/                      # o que existe
python3 dados/tim.py sprite filesystem/t arquivos/
python3 dados/xa.py jogo.cue filesystem/x --lista xa.txt
python3 dados/filme.py jogo.cue lista
python3 dados/filme.py jogo.cue FILME/ABERTURA.STR filesystem/v/abertura
```

```c
xa64_init("rom:/x");
xa64_toca(setor, arquivo, canal);          // o endereco que o jogo ja usa no CD
filme64_toca("rom:/v/abertura", NULL);     // Start ou A pula
```

Com `sistema/psyq64.c` junto, o `CdControl` do jogo já toca a música certa, sem mudar mais nada.

Música, fala e vídeo exigem a imagem `.bin`/`.cue`: a `.iso` de 2048 bytes perde esses setores. O vídeo precisa do ffmpeg.

## O que não faz

- **Semitransparência:** o PS1 marca isso em cada cor, e o N64 não tem onde guardar. `tim.py lista` avisa quais texturas usam.
- **TIM sem paleta própria** sai em tons de cinza: o jogo usa a paleta de outra.
- Vídeo fora do formato STR comum, faixas de CD de áudio e XA de 8 bits.
- A volta de músicas que repetem continua sendo pedida pelo jogo, como no PS1.
- O que sai daqui é do jogo: não publique.

---

<a name="english"></a>
# dados: textures, palettes, music, speech and video (English)

Turns PS1 disc data into N64 formats **on the PC**, before building the ROM. The console only plays and draws data that is already converted.

| Input | Tool | Output | On the N64 |
|---|---|---|---|
| TIM textures and their palettes | `tim.py` | `.sprite` and `.pal` | SDK sprites |
| textures in the game's own format | `cor64.h` | — | converted once, at load time |
| music and speech (XA) | `xa.py` | `.wav64` and `xa.tab` | `xa64.c` |
| video (STR) | `filme.py` | `.h264` and `.wav64` | `filme64.c` |

**Measured** on the ares-64 emulator, not on a real N64 yet. Textures: 380 real TIMs checked on the N64 pixel by pixel and color by color, all identical; the tool found 8,920 of them on the Tekken 3 disc, inside other files. Music and speech: the 533 Symphony of the Night recordings were requested with the game's own CD commands and all played at the right position, taking up to 2.3 ms to open. Video: three movies from two games, on time and with sound.

**Why ULC instead of Opus for music** (same song, 32 kHz stereo): ULC costs 0.7 ms of CPU per frame, 1.4 ms at worst, at 43 kbps. Opus costs 6.7 ms, 17.6 ms at worst, at 68 kbps. Opus sounds slightly better in the highs, but its worst case takes a whole 60 FPS frame. It is still available with `--formato opus`.

**Usage:** see the commands above. With `sistema/psyq64.c`, the game's own `CdControl` plays the right music with no further changes. Music, speech and video need the `.bin`/`.cue` image; a 2048-byte `.iso` has lost those sectors. Video needs ffmpeg.

**What it does not do:** per-color semi-transparency (`tim.py lista` tells which textures use it), video outside the common STR format, CD audio tracks and 8-bit XA. A TIM without its own palette comes out in grayscale. Song looping is still requested by the game, as on the PS1. The output belongs to the game: do not publish it.

## Imagens comprimidas no RSP

`rsp_mdec64.S` faz o papel do MDEC do PS1: le a lista de codigos, desfaz a quantizacao, faz a transformada inversa e monta as cores. `DecDCTout` usa ele sozinho em 15 bits; em 24 bits a conta continua na CPU.
Medido no emulador, 320x240: 42 ms por imagem, contra 284 ms na CPU. `testes/mdec_rsp` compara os dois ponto a ponto (diferenca maxima de 1 passo em 31 por cor). Ponha fundos do seu jogo em `testes/mdec_rsp/filesystem/imagens/00.bs`, `01.bs`...
