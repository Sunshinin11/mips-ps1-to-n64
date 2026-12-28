# @NOME@ no Nintendo 64

Port em andamento, montado com o kit [mips-ps1-to-n64](https://github.com/Sunshinin11/mips-ps1-to-n64).

```sh
make N64_INST=/caminho/da/libdragon
```

O jogo não está aqui: use os arquivos do seu próprio disco.

## Por onde seguir

1. **Código:** ponha os fontes decompilados em `src/` e renomeie o `main` do jogo para `jogo_main`. Os `#include <libgpu.h>` e parecidos já acham o kit.
2. **Dados:** gere `filesystem/disco.pak` e os bancos de som (linhas comentadas no `Makefile`).
3. **Ordem dos bytes:** o PS1 é little-endian e o N64, big-endian. Número lido de arquivo precisa ser invertido; é a causa mais comum de tela errada no começo.
4. **Quadro:** chame `port_quadro()` uma vez por quadro, no lugar do que o jogo fazia na interrupção de tela.
5. **Desempenho:** o módulo `desenho` é uma camada do PS1, para o jogo aparecer cedo. Modelo 3D vai para o `malha`, que é nativo.
