# som64

🇧🇷 Português | [🇺🇸 English](#english)

Som para jogos de PS1 **já decompilados** no Nintendo 64. O jogo continua pedindo "toque o tom T do programa P do banco B"; as amostras são convertidas no computador e quem toca é o mixer do SDK, no RSP. O chip de som do PS1 não é imitado.

## Por que os ports chiavam

Cada suspeita foi medida com o jogo original rodando num emulador de PS1 ao lado do port:

| Suspeita | Resultado |
|---|---|
| Som comprimido duas vezes | **Sim.** As amostras do PS1 já vêm comprimidas (ADPCM) e o conversor comprimia de novo, com ruído somado de propósito. Sinal/ruído mediano: 22 dB (Symphony of the Night) e 20 dB (Tekken 3) |
| Saída a 22.050 Hz | **Sim.** 41 de 521 amostras do SotN criavam frequência falsa audível. A 32.000 Hz, nenhuma |
| Fila de som secando | **Sim**, nos quadros longos e nos filmes |
| Tom errado | **Sim.** O mixer ignora o tom novo quando a mesma amostra toca de novo no mesmo canal; e amostras lidas acima do limite ficavam mais graves |
| Falta de interpolação | Não. O mixer já interpola com 4 pontos |
| Falta de eco | No SotN, não: o jogo deixa o eco em zero durante a partida. O Hercules usa em 87% do tempo; Tekken 3 e Diablo não usam |

## O que há aqui

| Arquivo | Para quê |
|---|---|
| `sdk/aplica.sh`, `sdk/som.patch` | corrige o SDK: tradução direta do ADPCM, fila de som sempre cheia, conversor que não cai com sons constantes |
| `vab.py` | bancos do PS1 (`.VH`+`.VB` ou `.VAB`) → amostras do N64 |
| `som64.c`, `som64.h` | toca as notas: volume, posição, tom e subida/queda (ADSR) do banco; e uma música em arquivo |
| `rsp_viva64.S` | amostra que não foi convertida: o RSP abre o ADPCM original do PS1, sem comprimir de novo. Idêntico ao processador, amostra por amostra (`testes/viva`) |
| `eco64.c`, `rsp_eco64.S` | eco por voz, com os nove modos da biblioteca do PS1, calculado no RSP |
| `psyq_som.c` | os nomes que o jogo já chama: `SsUtKeyOnV`, `SpuSetVoiceAttr`, `SpuSetReverbModeParam`... |
| `mede.py` | compara a gravação do port com a do original e diz se há chiado, estouro, falha ou atraso |

**Tradução direta:** os dois consoles guardam 4 bits por amostra e usam a mesma previsão. Os filtros do PS1 cabem exatos na tabela do N64, então metade das amostras sai idêntica e o resto muda muito pouco. Sinal/ruído mediano: **22 → 32 dB** no SotN (540 amostras) e **20 → 32 dB** no Tekken 3 (399), em arquivos um pouco menores.

**Custo medido** no emulador ares-64, SotN com música: nenhum em cena leve, 2% em luta pesada. Ainda não foi medido em N64 real.

## Eco

O eco entra no meio da mistura, dentro do RSP: primeiro as vozes que levam eco, depois o eco, depois o resto. Cada voz escolhe se leva ou não, como no PS1. Os tempos e forças de cada modo são os do PS1; a conta foi refeita para o RSP, em blocos e com memória própria.

- **Fidelidade:** a conta em blocos difere da fórmula original do PS1 por 46 a 53 dB (sete modos). Os modos 7 e 8 (repetição e atraso) saem 2,5 ms mais tarde. O RSP difere da referência em no máximo 11 partes em 32.768.
- **Custo:** com 8 vozes, nenhum processador a mais e 4% do RSP. Sem voz com eco, custo zero.
- **Diferença conhecida:** o eco corre na metade da taxa de saída (16.000 Hz; no PS1, 22.050), então fica um pouco mais abafado.

```c
som_eco(SOM_ECO_ESTUDIO_C, .24f, .24f);   // = SsUtSetReverbType + SsUtSetReverbDepth
som_eco_vozes(1u << voz, true);           // sem isto, vale o que o banco marca em cada tom
```

Compile `eco64.c` e copie `rsp_eco64.S` para junto dos seus fontes (a regra do SDK só acha microcódigo ali).

## Voz por tom direto

Para jogos com driver de som próprio (AKAO, da Square, e outros), que mandam amostras para um endereço do chip e tocam por endereço e tom:

```bash
python3 som/vab.py filesystem/s --soltas SOM.VB --soltas FASE.BIN:0x800:0x20000
```
```c
som_ram(endereco, dados, bytes);          // = SpuWrite, inteiro ou em pedacos
som_toca_direto(voz, som_amostra(endereco), 0x1000, esq, dir, adsr1, adsr2);
som_tom(voz, novo_pitch);
```

A memória de som do PS1 não existe aqui: de cada envio fica só a lista de qual amostra está em qual endereço. Testado com os 69 arquivos de amostras do SotN mandados em pedaços: 1.096 endereços, todos reconhecidos. Ainda não foi ligado a um jogo com driver próprio.

## Como usar

```bash
som/sdk/aplica.sh /caminho/do/codigo/do/SDK /caminho/da/instalacao    # uma vez
export N64_INST=/caminho/da/instalacao
python3 som/vab.py filesystem/s pasta_com_os_bancos/
```

```c
som_init(&(SomCfg){ .pasta = "rom:/s" });
som_banco_abre(0, vh);                          // o cabecalho que o jogo ja carrega
som_toca(voz, 0, prog, tom, nota, fino, esq, dir);   // = SsUtKeyOnV
som_solta(1u << voz);                           // = SpuSetKey(0, ...)
som_passo(1);                                   // uma vez por quadro
som_enche();                                    // nas esperas e no meio de quadros longos
```

O SDK foi testado na branch `preview` da libdragon, commit `39d0d609`. O script não depende do nome do SDK. [`examples/som`](../examples/som) é uma ROM completa com um banco feito do zero.

## Música em sequência (SEQ e SEP)

Muitos jogos de PS1 guardam a trilha como notas, não como gravação. `seq64.c` lê o arquivo como está no disco e toca pelo `som64`:

```c
int m = seq_abre(dados, 0);               // = SsSeqOpen(dados, banco)
seq_toca(m, 0);                           // 0 = para sempre
seq_vozes(0x00FFFF);                      // opcional: deixa as vozes 16 a 23 livres para os efeitos
seq_passo(1); som_passo(1);               // uma vez por quadro
```

Para usar os nomes do PS1 (`SsSeqPlay`, `SsSepOpen`, `SsSeqCalledTbyT`...), compile `psyq_som.c` com `-DCOM_SEQ`.

- **Conferido com o PS1:** 23 sequências de dois jogos tocadas no PC por este módulo e pelo código original da libsnd, comparando a cada quadro o que chega ao chip: tom, volume dos dois lados e envelope. Das 75 mil notas, cerca de 98% são iguais, fora arredondamento. O que sobra é quase tudo mudança que cai um quadro antes ou depois.
- **Igual ao PS1 até nos defeitos que se ouvem:** andamento arredondado, dobra de tom em degraus e troca de volume que pega o instrumento inteiro.
- **A música pode** repetir trechos (pelos controles 98 e 6), mudar o alcance da dobra e o envelope dos instrumentos.
- **Custo:** 0,1% do processador no exemplo, que tem poucas notas.
- **Diferente de propósito:** `seq_volume` vale na hora; no PS1 só vale a partir da próxima nota.
- **Não faz:** portamento, vibrato, troca do tipo de eco pela música nem `SsSeqSetNext`.

## O que não faz (ainda)

Modulação entre vozes (nenhum dos quatro jogos medidos usa). O **ruído do chip** existe (`som_toca_ruido`, `SpuSetNoiseVoice`), no ritmo certo, mas sai um pouco mais abafado que no PS1. Música e fala em XA ficam em [`dados/`](../dados). As amostras convertidas são do jogo: não publique.

---

<a name="english"></a>
# som64 (English)

Sound for **already decompiled** PS1 games on the Nintendo 64. The game keeps asking for "tone T of program P of bank B"; samples are converted on the PC and played by the SDK mixer on the RSP. The PS1 sound chip is not imitated.

## Why the ports hissed

Each suspect was measured with the original game running in a PS1 emulator next to the port:

| Suspect | Result |
|---|---|
| Sound compressed twice | **Yes.** PS1 samples are already compressed (ADPCM) and the converter compressed them again, adding dither noise on purpose. Median signal-to-noise: 22 dB (Symphony of the Night) and 20 dB (Tekken 3) |
| 22,050 Hz output | **Yes.** 41 of 521 SotN samples produced audible aliasing. At 32,000 Hz, none |
| Audio queue running dry | **Yes**, in long frames and movies |
| Wrong pitch | **Yes.** The mixer ignores the new pitch when the same sample plays again on the same channel, and samples read above the limit came out lower |
| No interpolation | No. The mixer already uses 4-point interpolation |
| Missing reverb | Not in SotN: the game keeps reverb depth at zero during play. Hercules uses it 87% of the time; Tekken 3 and Diablo do not |

## What is here

| File | Purpose |
|---|---|
| `sdk/aplica.sh`, `sdk/som.patch` | fixes the SDK: direct ADPCM translation, audio queue kept full, converter no longer crashes on constant sounds |
| `vab.py` | PS1 banks (`.VH`+`.VB` or `.VAB`) → N64 samples |
| `som64.c`, `som64.h` | plays the notes: volume, pan, pitch and envelope (ADSR) from the bank, plus one music file |
| `eco64.c`, `rsp_eco64.S` | per-voice reverb with the nine PS1 library modes, computed on the RSP |
| `psyq_som.c` | the names the game already calls: `SsUtKeyOnV`, `SpuSetVoiceAttr`, `SpuSetReverbModeParam`... |
| `mede.py` | compares a recording of the port with the original and reports hiss, clipping, dropouts or lag |

**Direct translation:** both consoles store 4 bits per sample and use the same prediction. The PS1 filters fit exactly in the N64 table, so half of the samples come out identical and the rest barely change. Median signal-to-noise: **22 → 32 dB** in SotN (540 samples) and **20 → 32 dB** in Tekken 3 (399), in slightly smaller files.

**Measured cost** on the ares-64 emulator, SotN with music: none in light scenes, 2% in heavy fights. Not measured on a real N64 yet.

## Reverb

It runs in the middle of the mix, inside the RSP: voices with reverb first, then the reverb, then everything else, so each voice chooses, as on the PS1. Delays and gains of each mode are the PS1 ones; the computation was rewritten for the RSP, in blocks and with its own memory. The block version is 46 to 53 dB away from the original PS1 formula in seven modes; modes 7 and 8 (echo and delay) come out 2.5 ms later. With 8 voices it costs no extra CPU and 4% of the RSP; with no reverb voices it costs nothing. It runs at half the output rate (16,000 Hz, against 22,050 on the PS1), so it is slightly duller. Build `eco64.c` and copy `rsp_eco64.S` next to your sources.

## Direct-pitch voices

For games with their own sound driver (Square's AKAO and others) that upload samples to a chip address and play them by address and pitch: convert with `vab.py --soltas FILE[:START[:END]]`, then use `som_ram`, `som_amostra`, `som_toca_direto` and `som_tom`. There is no PS1 sound memory here, only a list of which sample sits at which address. Tested with 69 SotN sample files sent in chunks: 1,096 addresses, all recognized. Not wired to a game with its own driver yet.

## Usage

Run `som/sdk/aplica.sh SDK_SOURCE SDK_INSTALL` once, convert the banks with `python3 som/vab.py filesystem/s banks_folder/`, then call `som_init`, `som_banco_abre`, `som_toca`, `som_solta`, `som_passo` (once per frame) and `som_enche` (while waiting), as in the C snippet above. Tested with the libdragon `preview` branch, commit `39d0d609`; the script does not depend on the SDK name. [`examples/som`](../examples/som) is a complete ROM with a bank made from scratch.

## Sequenced music (SEQ and SEP)

Many PS1 games store their soundtrack as notes, not as a recording. `seq64.c` reads the file as it is on the disc and plays it through `som64`:

```c
int m = seq_abre(data, 0);                // = SsSeqOpen(data, bank)
seq_toca(m, 0);                           // 0 = forever
seq_vozes(0x00FFFF);                      // optional: keeps voices 16 to 23 free for sound effects
seq_passo(1); som_passo(1);               // once per frame
```

To use the PS1 names (`SsSeqPlay`, `SsSepOpen`, `SsSeqCalledTbyT`...), build `psyq_som.c` with `-DCOM_SEQ`.

- **Checked against the PS1:** 23 sequences from two games played on a PC by this module and by the original libsnd code, comparing on every frame what reaches the chip: pitch, volume on both sides and envelope. Of 75 thousand notes, about 98% are equal, apart from rounding. Most of the rest is a change landing one frame earlier or later.
- **Like the PS1 even in its audible flaws:** rounded tempo, stepped pitch bend, and volume changes that hit the whole instrument.
- **The music can** repeat sections (through controllers 98 and 6) and change the bend range and envelope of instruments.
- **Cost:** 0.1% of the CPU in the example, which has few notes.
- **Different on purpose:** `seq_volume` acts at once; on the PS1 it only affects the next notes.
- **Not supported:** portamento, vibrato, reverb type changes made by the music and `SsSeqSetNext`.

## What it does not do (yet)

Voice modulation (none of the four games measured uses it). **Chip noise** is supported (`som_toca_ruido`, `SpuSetNoiseVoice`) at the right rate, but sounds slightly duller than on the PS1. XA music and speech live in [`dados/`](../dados). Converted samples belong to the game: do not publish them.
