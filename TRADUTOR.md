# Tradutor de MIPS

🇧🇷 Português | [🇺🇸 English](#english)

Parte do kit [mips-ps1-to-n64](README.md). Traduz o código de máquina de um jogo de PlayStation para assembly do processador do Nintendo 64, no computador, antes de compilar a ROM. No console não roda interpretador nem emulador de CPU: roda o código do jogo.

Serve para jogo **sem decompilação**. Se o seu já está decompilado em C, você não precisa dele.

> O que a ferramenta gera a partir do seu disco contém código do jogo: não publique.

## Por que funciona

O processador do N64 (VR4300) executa as instruções do processador do PS1 (R3000A), com os mesmos registradores. A tradução é de uma instrução para uma, e quase tudo passa igual. O que muda:

- **Bytes e meias-palavras:** o PS1 é little-endian e o N64 é big-endian. A memória do jogo guarda palavras inteiras na ordem do N64, e o endereço de `lb`, `lh`, `sb` e `sh` é trocado. Quando o alinhamento é conhecido, a troca não custa nada; senão, custa 1 ou 2 instruções.
- **Palavras desalinhadas** (`lwl`, `lwr`, `swl`, `swr`): a mesma troca de endereço dos bytes.
- **Memória no mesmo lugar:** a RAM do jogo fica em `0x80000000`, como no PS1, e o programa do N64 fica logo acima. Por isso ponteiros e contas de endereço passam sem mudança.
- **Chamadas entre módulos e por ponteiro:** a primeira palavra de cada função, na RAM do jogo, guarda o endereço do código traduzido.

## Resultado medido

No [Hercules 64](https://github.com/Sunshinin11/Hercules-64), trocando só a lógica do jogo de C recompilado para o código deste conversor, na mesma cena da fase 1, no emulador ares-64:

| | Quadros por segundo | Tempo por quadro |
|---|---:|---:|
| C recompilado | 11,0 | 91,0 ms |
| Traduzido | **15,9** | **63,1 ms** |

São números de emulador. O Hercules 64 ainda não está finalizado, e o resto do ganho dele veio de outras mudanças.

## O que não faz

- **Gráficos, som, disco e controle.** Isso é hardware do PS1. Quem responde são os módulos do kit, ligados pela [`ponte/`](ponte): ponha `"ponte"` no JSON.
- **GTE** (a conta 3D do PS1) só entra com `"gte": true` no JSON; veja [`gte/`](gte). Sem isso, as funções que o usam ficam de fora, e a ferramenta avisa quais são.
- `syscall` e COP0: as funções que usam isso também ficam de fora.
- **Código que se modifica** enquanto roda.
- **Ponteiros de função guardados em dados.** A ferramenta acha funções por `jal` e por endereços montados no código. As que só aparecem em tabelas de dados são achadas quando vêm logo depois do fim de outra função; o resto precisa ser listado em `functions`. `"ponteiros": false` desliga essa busca.

Cada função que fica de fora é escrita em C e ligada pelo campo `native`.

## Como usar

Precisa de Python 3 e da [libdragon](https://github.com/DragonMinded/libdragon) (testado com a branch `preview`, commit `39d0d609`).

```bash
python3 translate.py jogo.json build/
```

```json
{
  "images": [
    { "name": "main", "file": "SLUS_000.00", "resident": true },
    { "name": "level", "file": "level.bin", "base": "0x80060000",
      "entry": ["0x80060010"], "functions": ["0x80060400"] }
  ],
  "setsp": "0x80015000",
  "native": { "0x80012345": "minha_funcao" },
  "full_state": []
}
```

| Campo | O que é |
|---|---|
| `file`, `base` | Arquivo e endereço de carga. Em `PS-X EXE`, base e entrada saem do cabeçalho. Se a base não combina com o código, o tradutor para e mostra a certa |
| `entry`, `functions` | Endereços de funções conhecidas |
| `gp` | Valor do `$gp` da imagem, se ela usar |
| `resident` | A imagem fica sempre na memória. Pode haver mais de uma: um carregador que traz o jogo e sai também entra aqui |
| `limit` | Fim do código, quando outra imagem carrega por cima do final desta. Sem ele, o tradutor procura sozinho onde o código acaba |
| `native` | Funções do jogo trocadas por C: `void f(Ps1Cpu *cpu)`, com argumentos em `gpr[4]` a `gpr[7]` e retorno em `gpr[2]` |
| `full_state` | Funções de `native` que precisam de todos os registradores |
| `setsp` | Endereço do `SetSp` da biblioteca do PS1, se houver |
| `gte` | `true` traduz também as instruções do GTE. Com `ponte`, já vem ligado; [o que compilar junto](gte) |

Sai um `.S` por imagem, com uma seção por função e a tabela `ps1aot_NOME`. Na ROM:

```c
ps1aot_init();                            /* memoria do jogo e scratchpad */
ps1aot_load(0x80010000, dados, tamanho);  /* copia a imagem do disco */
ps1aot_bind(ps1aot_main);                 /* liga o codigo traduzido */
ps1aot_call(0x80010000, 0x801FFF00, 0, 0, 0, 0);
```

## Exemplo

`examples/hello` é um "jogo" de PS1 minúsculo, em assembly: ordena bytes, soma meias-palavras, usa recursão, ponteiro de função, tabela de saltos, scratchpad, GTE e uma função em C. A ROM confere o resultado e mostra `OK`.

```bash
cd examples/hello
make N64_INST=/opt/libdragon
```

## Arquivos

| Arquivo | Conteúdo |
|---|---|
| `ps1aot.py` | O tradutor |
| `translate.py` | Linha de comando e leitura do JSON |
| `runtime/` | Passagem entre o código do jogo e o C, memória e carga |
| `examples/hello` | Exemplo completo |

O Hercules 64 usa o mesmo `ps1aot.py`, com uma adaptação própria. As 15 imagens dele saem idênticas antes e depois da separação da ferramenta. A linha de comando com JSON é nova: roda o exemplo inteiro e traduziu 101 funções do executável do Hercules, que montaram sem erro. No executável do Tekken 3 foram 1.033, 36 delas graças ao GTE, também montadas sem erro. Ela ainda não moveu um jogo completo sozinha.

## Projeto a partir do disco (`converte.py`)

Além das chaves acima, o JSON aceita:

| Chave | O que faz |
|---|---|
| `"disco": "jogo.cue"` | o disco de onde tudo sai |
| `"file": "cd:DIR/ARQ.BIN"` | pega a imagem de dentro do disco |
| `"corte": [inicio, tamanho]` | usa só um pedaço do arquivo, para módulos guardados dentro de outro |
| `"abre": "script.py"` | para módulo que o jogo guarda comprimido: o script tem uma função `abre(bytes)` que devolve o código como fica na RAM |
| `"ponte"` | liga o jogo aos módulos do kit e define o ritmo ([ponte](ponte)) |
| `"rsp"` | laços de desenho que vão para o RSP ([laco](laco)) |

---

<a id="english"></a>

# MIPS translator

Part of the [mips-ps1-to-n64](README.md) kit. Translates a PlayStation game's machine code into Nintendo 64 CPU assembly, on your computer, before the ROM is built. No interpreter or CPU emulator runs on the console: the game's own code does.

It is for games **without a decompilation**. If yours is already decompiled to C, you do not need it.

> What the tool generates from your disc contains game code: do not publish it.

## Why it works

The N64 CPU (VR4300) executes the PS1 CPU (R3000A) instructions, with the same registers. Translation is one instruction to one, and nearly everything passes unchanged. What changes:

- **Bytes and halfwords:** the PS1 is little-endian and the N64 is big-endian. Game memory stores whole words in N64 order, and the address of `lb`, `lh`, `sb` and `sh` is swapped. When the alignment is known the swap is free; otherwise it costs 1 or 2 instructions.
- **Unaligned words** (`lwl`, `lwr`, `swl`, `swr`): the same address swap as bytes.
- **Memory in the same place:** game RAM sits at `0x80000000`, as on the PS1, with the N64 program right above it. Pointers and address arithmetic need no changes.
- **Calls across modules and through pointers:** the first word of each function, in game RAM, holds the address of the translated code.

## Measured result

In [Hercules 64](https://github.com/Sunshinin11/Hercules-64), changing only the game logic from recompiled C to this translator's output, same level 1 scene, in the ares-64 emulator:

| | Frames per second | Time per frame |
|---|---:|---:|
| Recompiled C | 11.0 | 91.0 ms |
| Translated | **15.9** | **63.1 ms** |

These are emulator figures. Hercules 64 is not finished, and the rest of its speedup came from other changes.

## What it does not do

- **Graphics, sound, disc and controller.** That is PS1 hardware and has to be written for the N64.
- **GTE** (the PS1 3D math unit) is only translated with `"gte": true` in the JSON; see [`gte/`](gte). Otherwise functions that use it are left out, and the tool lists them.
- `syscall` and COP0: functions using these are left out too.
- **Self-modifying code.**
- **Function pointers stored in data.** The tool finds functions through `jal` and through addresses built in code. Those that only appear in data tables are found when they come right after the end of another function; the rest must be listed in `functions`. `"ponteiros": false` turns this search off.

Each function left out is written in C and connected through the `native` field.

## Usage

You need Python 3 and [libdragon](https://github.com/DragonMinded/libdragon) (tested with the `preview` branch, commit `39d0d609`).

```bash
python3 translate.py game.json build/
```

```json
{
  "images": [
    { "name": "main", "file": "SLUS_000.00", "resident": true },
    { "name": "level", "file": "level.bin", "base": "0x80060000",
      "entry": ["0x80060010"], "functions": ["0x80060400"] }
  ],
  "setsp": "0x80015000",
  "native": { "0x80012345": "my_function" },
  "full_state": []
}
```

| Field | Meaning |
|---|---|
| `file`, `base` | File and load address. For `PS-X EXE`, base and entry come from the header. If the base does not match the code, the translator stops and shows the right one |
| `entry`, `functions` | Addresses of known functions |
| `gp` | The image's `$gp` value, if it uses one |
| `resident` | The image is always in memory. There may be more than one: a loader that brings in the game and leaves counts too |
| `limit` | End of the code, when another image loads over this one's tail. Without it, the translator looks for the end of the code by itself |
| `native` | Game functions replaced by C: `void f(Ps1Cpu *cpu)`, arguments in `gpr[4]` to `gpr[7]`, result in `gpr[2]` |
| `full_state` | `native` functions that need every register |
| `setsp` | Address of the PS1 library's `SetSp`, if present |
| `gte` | `true` also translates GTE instructions. On by default with `ponte`; [what to compile with it](gte) |

You get one `.S` per image, with one section per function and the `ps1aot_NAME` table. In the ROM:

```c
ps1aot_init();                          /* game memory and scratchpad */
ps1aot_load(0x80010000, data, size);    /* copy the image from the disc */
ps1aot_bind(ps1aot_main);               /* connect the translated code */
ps1aot_call(0x80010000, 0x801FFF00, 0, 0, 0, 0);
```

## Example

`examples/hello` is a tiny PS1 "game" in assembly: it sorts bytes, sums halfwords, and uses recursion, a function pointer, a jump table, the scratchpad, the GTE and one C function. The ROM checks the result and shows `OK`.

```bash
cd examples/hello
make N64_INST=/opt/libdragon
```

## Files

| File | Contents |
|---|---|
| `ps1aot.py` | The translator |
| `translate.py` | Command line and JSON reader |
| `runtime/` | Switching between game code and C, memory and loading |
| `examples/hello` | Complete example |

Hercules 64 uses the same `ps1aot.py` with its own adapter. Its 15 images come out identical before and after the tool was split out. The JSON command line is new: it runs the full example and translated 101 functions from the Hercules executable, which assembled without errors. On the Tekken 3 executable it was 1,033, 36 of them thanks to the GTE, also assembled without errors. It has not driven a complete game on its own yet.
