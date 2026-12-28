# novo: começar um port

🇧🇷 Português | [🇺🇸 English](#english)

Cria a pasta de um port já ligada ao kit. Ela compila e roda na hora, com um cubo e o controle funcionando, escritos só com nomes do PS1. Daí é trocar pelo código decompilado do seu jogo.

```sh
python3 novo/novo.py ../meu-port --nome "Meu Port"
cd ../meu-port && make N64_INST=/caminho/da/libdragon
```

`--modulos` escolhe o que entra: `gte desenho malha som seq sistema dados`. O `malha` pede também `T3D=/caminho/do/tiny3d`.

| | |
|---|---|
| `kit.mk` (na raiz) | liga os módulos a qualquer projeto da libdragon pela lista `MODULOS` |
| `psx/` | cabeçalhos com os nomes do PS1: `libgpu.h`, `libgte.h`, `libetc.h`, `libpad.h`, `libcd.h`, `libsnd.h`, `libspu.h`, `libapi.h`. Também como `<psxsdk/...>` |
| `src/main.c` | a parte do N64: liga tudo e chama `jogo_main` |
| `src/jogo.c` | o exemplo, para apagar |

**Testado:** três combinações de módulos compiladas; a padrão rodou no ares-64, com controle.

**Limites:** os cabeçalhos têm só o que o kit faz. Se o jogo pedir uma função que falta, o compilador avisa. Leitura dentro da interrupção, linhas de execução e eventos da BIOS precisam ser refeitos no jogo.

---

<a name="english"></a>
# novo: starting a port

Creates a port folder already wired to the kit. It builds and runs right away, with a cube and a working controller written only with PS1 names. From there, replace it with your game's decompiled code.

```sh
python3 novo/novo.py ../my-port --nome "My Port"
cd ../my-port && make N64_INST=/path/to/libdragon
```

`--modulos` picks what goes in: `gte desenho malha som seq sistema dados`. `malha` also needs `T3D=/path/to/tiny3d`.

| | |
|---|---|
| `kit.mk` (repository root) | wires the modules into any libdragon project through the `MODULOS` list |
| `psx/` | headers with the PS1 names: `libgpu.h`, `libgte.h`, `libetc.h`, `libpad.h`, `libcd.h`, `libsnd.h`, `libspu.h`, `libapi.h`. Also as `<psxsdk/...>` |
| `src/main.c` | the N64 side: sets everything up and calls `jogo_main` |
| `src/jogo.c` | the sample, meant to be deleted |

**Tested:** three module combinations built; the default one ran on ares-64, controller included.

**Limits:** the headers only declare what the kit does. If the game asks for a missing function, the compiler says so. Reads inside interrupts, threads and BIOS events have to be redone in the game.
