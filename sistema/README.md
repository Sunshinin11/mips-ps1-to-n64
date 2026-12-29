# sistema: disco, controle e memory card

🇧🇷 Português | [🇺🇸 English](#english)

As três coisas que todo port de PS1 precisa refazer, para jogos **já decompilados**. O leitor de CD, o controle e o memory card do PS1 não são imitados: cada pedido do jogo vira a operação equivalente do N64.

| Arquivo | Para quê |
|---|---|
| `disco.c` | no computador: imagem do disco (`.cue`, `.bin`, `.iso`) → um arquivo comprimido para a ROM |
| `disco64.c` | no N64: lê por nome ou por setor, em qualquer ponto do arquivo |
| `controle64.c` | botões na ordem do PS1, mapa trocável, alavanca como direcional ou como DualShock, Rumble Pak |
| `cartao64.c` | save no Controller Pak: comprimido, com conferência, e protegido contra energia cortada |
| `psyq64.c` | os nomes que o jogo já chama: `CdSearchFile`, `CdRead`, `PadRead`, `PadInitDirect`, `open("bu00:...")` |
| `lz64.h` | compressão LZ4 usada pelo disco e pelo save |

## Medido

No emulador ares-64; ainda não em N64 real.

- **Disco:** 590 arquivos de quatro jogos (Symphony of the Night, Tekken 3, Hercules e Diablo) lidos no N64 e comparados com o disco: todos iguais, entre 3,3 e 5,1 MB/s. O CD do PS1 lia 0,3 MB/s. Uso de memória: cerca de 80 KB. O SotN foi de 46,2 para 23,5 MB.
- **Save:** o [exemplo](../examples/sistema) tem 59 conferências, com gravação interrompida, cartão cheio e troca no lugar. No Tekken 3, o jogo salvou pelo menu, leu, e leu de novo depois de religar.

Sem teste ainda: vibração, alavanca como DualShock e leitura dentro de `CdReadyCallback`.

## Como usar

```bash
cc -O2 -o disco sistema/disco.c
./disco jogo.cue filesystem/d --fora "*.MOV"
```

A pasta sai com os arquivos iguais aos do CD, sem compressão. O que você apagar dela o jogo lê como zeros, e o log avisa. Um arquivo comprimido por você com `mkasset` pode entrar no lugar do original: ele é aberto inteiro na memória.

Vídeos e músicas (setores XA e faixas de áudio) ficam de fora sozinhos: precisam virar formato do N64.

```c
disco_init("rom:/d");
disco_le(disco_acha("\\DADOS\\FASE1.BIN;1"), destino, 0, tamanho);   // por nome
disco_setores(lba, quantos, destino);                               // por setor

ctl_init();  ctl_passo();                      // uma vez por quadro
uint16_t b = ctl_botoes(0);                    // PS_CRU, PS_START...

cartao_init("ABCD");                           // codigo do seu port
int r = cartao_grava(0, "SAVE 1", dados, n);   // 0 = certo; senao CARTAO_CHEIO, CARTAO_SEM...
```

Quem prefere não mexer no jogo compila `psyq64.c` e troca só `open`, `read`, `write` e `close` do memory card por `bu_open`, `bu_read`, `bu_write` e `bu_close`.

## Bom saber

- O Controller Pak tem 31 KB livres; o memory card do PS1 tem 120. O save é comprimido, mas nem sempre cabem tantos quanto no PS1.
- Para trocar um save, o novo é gravado e conferido antes de o antigo ser apagado. Só quando não há espaço para os dois é que a troca é feita no lugar.
- `cartao_formata` apaga tudo, inclusive saves de outros jogos. Pergunte ao jogador antes.
- Os dados continuam na ordem de bytes do PS1 (little-endian): quem lê números precisa inverter.
- A pasta `d` contém dados do jogo: não publique.

---

<a name="english"></a>
# sistema: disc, controller and memory card (English)

The three things every PS1 port has to redo, for **already decompiled** games. The PS1 CD drive, controller and memory card are not imitated: each request from the game becomes the equivalent N64 operation.

| File | Purpose |
|---|---|
| `disco.c` | on the PC: disc image (`.cue`, `.bin`, `.iso`) → one compressed file for the ROM |
| `disco64.c` | on the N64: reads by name or by sector, at any position |
| `controle64.c` | buttons in PS1 order, remappable, stick as d-pad or as DualShock, Rumble Pak |
| `cartao64.c` | saves on the Controller Pak: compressed, checksummed and safe against power loss |
| `psyq64.c` | the names the game already calls: `CdSearchFile`, `CdRead`, `PadRead`, `PadInitDirect`, `open("bu00:...")` |
| `lz64.h` | LZ4 compression used by disc and saves |

**Measured** on the ares-64 emulator, not on a real N64 yet. Disc: 590 files from four games (Symphony of the Night, Tekken 3, Hercules and Diablo) read on the N64 and compared with the disc, all identical, at 3.3 to 5.1 MB/s, using about 80 KB of memory. Saves: the [example](../examples/sistema) runs 59 checks, including interrupted writes and a full pak; in Tekken 3 the game saved from its own menu, loaded, and loaded again after a reset.

**Not tested yet:** rumble, stick as DualShock, and reading inside `CdReadyCallback`.

**Good to know:** movies and music (XA sectors and audio tracks) are left out automatically and need converting. The Controller Pak has 31 KB free against 120 KB on a PS1 card. A new save is written and verified before the old one is deleted, unless there is no room for both. `cartao_formata` erases everything, including other games' saves. Data stays little-endian. the `d` folder contains game data: do not publish it.

## Abertura da libdragon

Todo projeto do kit abre com o logo do dragão (`logo64.c`). Start pula. `KIT_LOGO = 0` no Makefile tira.
