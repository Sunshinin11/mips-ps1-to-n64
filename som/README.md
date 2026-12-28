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
| Falta de eco | No SotN, não: o jogo deixa o eco em zero durante a partida. Outros jogos podem usar; o som64 ainda não tem eco |

## O que há aqui

| Arquivo | Para quê |
|---|---|
| `sdk/aplica.sh`, `sdk/som.patch` | corrige o SDK: tradução direta do ADPCM, fila de som sempre cheia, conversor que não cai com sons constantes |
| `vab.py` | bancos do PS1 (`.VH`+`.VB` ou `.VAB`) → amostras do N64 |
| `som64.c`, `som64.h` | toca as notas: volume, posição, tom e subida/queda (ADSR) do banco; e uma música em arquivo |
| `mede.py` | compara a gravação do port com a do original e diz se há chiado, estouro, falha ou atraso |

**Tradução direta:** os dois consoles guardam 4 bits por amostra e usam a mesma previsão. Os filtros do PS1 cabem exatos na tabela do N64, então metade das amostras sai idêntica e o resto muda muito pouco. Sinal/ruído mediano: **22 → 32 dB** no SotN (540 amostras) e **20 → 32 dB** no Tekken 3 (399), em arquivos um pouco menores.

**Custo medido** no emulador ares-64, SotN com música: nenhum em cena leve, 2% em luta pesada. Ainda não foi medido em N64 real.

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

## O que não faz (ainda)

Eco, ruído do chip, modulação entre vozes e sequências (SEQ/SEP). Música e fala em XA ficam em [`dados/`](../dados). O jogo precisa usar bancos VAB; quem tem driver próprio precisa ligar as chamadas à mão. As amostras convertidas são do jogo: não publique.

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
| Missing reverb | Not in SotN: the game keeps reverb depth at zero during play. Other games may use it; som64 has no reverb yet |

## What is here

| File | Purpose |
|---|---|
| `sdk/aplica.sh`, `sdk/som.patch` | fixes the SDK: direct ADPCM translation, audio queue kept full, converter no longer crashes on constant sounds |
| `vab.py` | PS1 banks (`.VH`+`.VB` or `.VAB`) → N64 samples |
| `som64.c`, `som64.h` | plays the notes: volume, pan, pitch and envelope (ADSR) from the bank, plus one music file |
| `mede.py` | compares a recording of the port with the original and reports hiss, clipping, dropouts or lag |

**Direct translation:** both consoles store 4 bits per sample and use the same prediction. The PS1 filters fit exactly in the N64 table, so half of the samples come out identical and the rest barely change. Median signal-to-noise: **22 → 32 dB** in SotN (540 samples) and **20 → 32 dB** in Tekken 3 (399), in slightly smaller files.

**Measured cost** on the ares-64 emulator, SotN with music: none in light scenes, 2% in heavy fights. Not measured on a real N64 yet.

## Usage

Run `som/sdk/aplica.sh SDK_SOURCE SDK_INSTALL` once, convert the banks with `python3 som/vab.py filesystem/s banks_folder/`, then call `som_init`, `som_banco_abre`, `som_toca`, `som_solta`, `som_passo` (once per frame) and `som_enche` (while waiting), as in the C snippet above. Tested with the libdragon `preview` branch, commit `39d0d609`; the script does not depend on the SDK name. [`examples/som`](../examples/som) is a complete ROM with a bank made from scratch.

## What it does not do (yet)

Reverb, chip noise, voice modulation and sequences (SEQ/SEP). XA music and speech live in [`dados/`](../dados). The game must use VAB banks; games with their own driver need the calls wired by hand. Converted samples belong to the game: do not publish them.
