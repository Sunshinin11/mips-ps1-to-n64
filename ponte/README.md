# ponte: o jogo traduzido usa os módulos do kit

🇧🇷 Português | [🇺🇸 English](#english)

O [tradutor](../TRADUTOR.md) leva o código do jogo; os módulos do kit fazem o papel do aparelho (som, disco, save, controle, tela). A ponte liga os dois. O jogo chama `SpuSetVoiceAttr` ou `CdRead` como no PS1, e a chamada chega ao módulo com os dados já na ordem do N64. Não é preciso escrever nada para cada jogo.

## Como usar

No JSON do tradutor:

```json
"ponte": { "simbolos": "symbol_addrs.txt", "exe": "SLUS_000.00" }
```

`simbolos` é a lista de nomes da decompilação (`nome = 0x80012345;`) ou a saída de `nm`. No `Makefile`, com `MODULOS = gte desenho som seq sistema dados mdec ponte` e `KIT_RAM_PS1 = 1`, o `kit.mk` traduz e liga tudo. O programa inteiro do port:

```c
int main(void) {
    dfs_init(DFS_DEFAULT_LOCATION);
    ponte_init(&(PonteCfg){ .som = "rom:/s", .xa = "rom:/x", .cartao = "ABCD" });
    ponte_roda();
}
```

[`testes/ponte`](../testes/ponte) é um projeto completo.

## O que ela resolve

- **783 funções das bibliotecas**, na tabela `tabela.txt`, tirada dos cabeçalhos de `psx/`. Cada estrutura é convertida campo a campo, e cada bloco de dados é trocado de ordem no lugar.
- **BIOS sem nomes:** as chamadas são reconhecidas pelo número (textos, memória, eventos, linhas de execução, memory card).
- **Interrupções:** no PS1 elas mudavam variáveis enquanto o jogo esperava num laço. O tradutor reconhece esses laços e chama os avisos dali.
- **Pilha:** a interrupção do N64 usa pilha própria. A do jogo pode ter poucos bytes ou estar no scratchpad.
- **Módulos de código** carregados do disco são reconhecidos pelo conteúdo e ligados sozinhos.
- **O que o tradutor recusa** e existe no kit vai para o módulo. O que sobra aparece na lista, com o motivo.

## Conferido

`testes/ponte` é um programa em código de PS1 que usa todos os módulos pelo tradutor: 129 funções, 83 conferências, nenhum erro no emulador ares-64. As outras ligações compilam e encontram a função do módulo, mas ainda não foram exercitadas.

## O que falta

- **Bibliotecas sem nomes.** Sem a lista de símbolos, só a BIOS, `InitGeom` e `GetGp` são reconhecidas.
- **Jogos que falam direto com o aparelho,** sem a biblioteca. O tradutor diz em quais funções isso acontece.
- **Executável chamado por outro:** `Load` e `Exec` existem, sem teste.
- Nada disto rodou ainda num N64 real.

---

<a id="english"></a>

# ponte: the translated game uses the kit's modules

The [translator](../TRADUTOR.md#english) carries the game's code; the kit's modules play the hardware (sound, disc, saves, controller, screen). This bridge connects them. The game calls `SpuSetVoiceAttr` or `CdRead` as on the PS1, and the call reaches the module with its data already in N64 order. Nothing has to be written per game.

Add `"ponte": { "simbolos": "symbol_addrs.txt", "exe": "SLUS_000.00" }` to the translator's JSON and `ponte` to `MODULOS`; `kit.mk` does the rest. The port's `main` is the three lines shown above, and [`testes/ponte`](../testes/ponte) is a complete project.

- **783 library functions**, from a table built out of the `psx/` headers. Structures are converted field by field, data blocks are swapped in place.
- **BIOS calls need no names:** they are recognised by number.
- **Interrupts:** loops that wait for a variable to change are detected, and callbacks run from there.
- **Stacks:** N64 interrupts use their own, so the game's can be tiny or live in the scratchpad.
- **Overlays** are recognised by content and bound on load.
- Functions the translator refuses go to the kit when it has them; the rest is listed with the reason.

**Checked:** `testes/ponte`, a program in PS1 machine code, uses every module through the translator: 129 functions, 83 checks, no errors on the ares-64 emulator. The other links compile and resolve but have not been exercised.

**Missing:** recognising Sony libraries without a symbol list, games that touch the hardware directly (the translator says where), testing of `Load`/`Exec`, and any run on a real N64.

## Disco, sons e filmes

Quem prepara é o [`converte.py`](../converte.py), que entrega um projeto em arquivos soltos: nada comprimido, nada escolhido por você e nenhuma ROM montada. A ponte procura sozinha `rom:/d` (arquivos do CD), `rom:/x` (falas e músicas) e `rom:/v` (filmes convertidos por `dados/filme.py`). O que não estiver lá não trava o jogo: dado vira zeros, fala passa calada no mesmo tempo, filme é pulado, e o log diz o que faltou.

## Módulos do jogo (overlays)

As imagens sem `"resident"` no JSON ficam na ROM (`modulos.py`) e só entram na memória quando o jogo carrega aquele módulo. O código sai quando o jogo escreve outra coisa por cima e nenhuma pilha ainda aponta para ele.
O `.dfs` do port precisa depender de `$(KIT_DADOS)`:

```make
$(BUILD_DIR)/jogo.dfs: $(KIT_DADOS)
```

Compile com `-DPONTE_MEDE` para ver no log quantos quadros o jogo entregou a cada 5 segundos e quanto do tempo foi em espera, avisos de tela, lista de desenho e fim do desenho. Com `-DPONTE_OLHA=0x8003C734,0x80073060`, o log mostra o valor desses endereços do jogo sempre que um deles muda.

## Biblioteca que o tradutor não reconhece

Há jogos com uma revisão da biblioteca da Sony que não está em nenhum SDK público. Se o jogo tem decompilação, `aprende.py` ensina essa revisão ao kit, e os outros jogos que a usam passam a ser reconhecidos:

```bash
python3 ponte/aprende.py EXECUTAVEL SIMBOLOS LIBGPU 0x80012434 0x80015138
```

Os endereços são o começo e o fim do objeto da biblioteca. Só ficam guardados o tamanho, um hash e os nomes, em `marcas_mais.json`: nenhum código.

## Ritmo: a velocidade do PS1 mesmo quando o desenho nao acompanha

```json
"ponte": { "ritmo": { "telas_por_quadro": 2, "seguidos": 4, "desenho": ["0x800254AC"] } }
```

- `telas_por_quadro`: quantas telas (1/60 s) cada quadro do jogo dura no PS1. 2 = 30 por segundo.
- `desenho`: funcoes do jogo que so montam desenho. Quando ele atrasa, a logica do quadro roda inteira e essas funcoes sao puladas.
- `seguidos`: quantos quadros seguidos podem ficar sem desenho (padrao 4). O jogo anda na velocidade certa e a imagem atualiza menos vezes.
- Uma funcao que tambem mexe com a logica nao pode entrar na lista. A escolha ainda e feita a mao.

## Modulos

As imagens do JSON sem `resident` (overlays) viram arquivos em `m/` na ROM e so ocupam memoria enquanto o jogo usa cada uma.
