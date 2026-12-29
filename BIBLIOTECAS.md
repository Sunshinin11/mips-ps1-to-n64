# As bibliotecas do PS1 no kit

[🇺🇸 English](#english)

O jogo decompilado inclui `<libgpu.h>`, `<libsnd.h>` ou `<psxsdk/libgs.h>` e encontra as funções pelos nomes de sempre. Todo o código foi escrito para o kit; não há nada copiado da Sony. A lista de nomes e parâmetros veio dos cabeçalhos do [psyz](https://github.com/Xeeynamo/psyz) (MIT): 955 funções, das quais **31 faltam de verdade**. Outras 76 não aparecem aqui porque são da linguagem C, que o SDK do N64 já traz, preenchimento interno da `libsnd` (`dmy_*`) ou nomes do próprio psyz.

| Biblioteca | Onde está | Situação |
|---|---|---|
| `libgte` | `gte/` | completa, menos `PhongLine`, `pers_map`, `SubPol3`, `SubPol4`, `RotMeshH`, `RotColorMatDpq` e `p2otz` |
| `libgpu` | `desenho/` | completa, menos `OpenTMD` e `ReadTMD` (os modelos TMD entram pela `libgs`) |
| `libgs` | `desenho/psyq_gs` | completa, menos PMD (`GsLinkObject3`, `GsSortObject3`). A divisão automática de polígonos pelo atributo é ignorada |
| `libsnd`, `libspu` | `som/` | completas, com as ressalvas abaixo |
| `libcd`, `libds` | `sistema/` | completas, lendo os arquivos do disco |
| `libpress` | `dados/` | MDEC e codificador de som |
| `libmcrd`, `libcard` | `sistema/` | completas, no Controller Pak |
| `libapi`, `libetc` | `sistema/` | eventos, linhas de execução, contadores, controle |
| `libhmd` | não há | faltam as 20 funções |

## Respondem, mas não fazem

Existem para o jogo compilar e seguir em frente:

- **Aparelhos que o N64 não tem:** `libsio` (cabo serial), `libcomb` (cabo entre consoles), `libgun` (pistola), `libmcx` (PocketStation) e `mcgui`.
- **Som:** `SpuSt*` (som tocado enquanto o disco lê), interrupção do chip (`SpuSetIRQ*`), modulação entre vozes (`SpuSetPitchLFOVoice`), `SsSeqSkip` e o endereço das amostras (`SsUtGetVagAddr*`).
- **Eco:** `SpuSetReverbModeDelayTime` e `Feedback` guardam o valor, mas os tempos do eco são fixos por modo.
- **Texto japonês:** `KanjiFnt*` escreve números e letras; os ideogramas saem como `?`, porque a fonte está na BIOS.

## Conferido

`sh testes/roda.sh` roda no computador, sem o SDK do N64.

| O quê | Como | Resultado |
|---|---|---|
| 14 funções da `libgte` | contra o código original dentro de um jogo, 3.000 casos cada | nenhuma diferença |
| MDEC (`libpress`) | 2.109 imagens de um jogo, contra o ffmpeg | todas abrem; diferença média de 0,45 em 255 |
| linhas de execução, eventos e contadores | teste próprio | certo |
| `libgs`, `Divide*`, `libmcrd`, `St*`, `malloc3`, `SpuMalloc`, parte da `libsnd` e `libspu` | contas que têm de fechar: 55 conferências | certo |

**Ainda não conferido:** `libds`, `libpress` codificando, controle múltiplo e boa parte das variantes de `libsnd`, `libspu` e `libgpu` só compilam. Nada desta leva rodou no ares nem num N64.

## Mudanças para quem já usa o kit

- **Seno exato.** `RotMatrix` e parentes agora dão o mesmo que a biblioteca 4.4 do PS1. Antes havia diferença de até 13 em 4096. Se o seu jogo foi acertado com a tabela antiga, compile com `-DGTE64_SENO_ANTIGO`.
- **Jogo com endereço fixo.** `KIT_RAM_PS1 = 1` no Makefile deixa livres os primeiros 2 MB, onde o PS1 tinha a memória, e põe o programa acima deles. Pede o Expansion Pak.
- **Filme em `St*`.** O arquivo precisa entrar na pasta do disco: `--com "*.STR"`. É lento; o caminho bom continua sendo `dados/filme.py`.
- **SDK sem o remendo do eco.** O som agora funciona nele, só que sem eco.
- **`novo/prepara.py`** copia os fontes de uma decompilação, troca as macros `gte_*` em assembly pelas do kit e lista o que ainda falta.

---

<a id="english"></a>

# The PS1 libraries in the kit (English)

The decompiled game includes `<libgpu.h>`, `<libsnd.h>` or `<psxsdk/libgs.h>` and finds the usual function names. All the code was written for the kit; nothing is copied from Sony. The list of names and parameters came from the [psyz](https://github.com/Xeeynamo/psyz) headers (MIT): 955 functions, of which **31 are really missing**. Another 76 are left out because they belong to the C language, which the N64 SDK already has, are internal `libsnd` filler (`dmy_*`), or are psyz's own names.

| Library | Where | Status |
|---|---|---|
| `libgte` | `gte/` | complete except `PhongLine`, `pers_map`, `SubPol3`, `SubPol4`, `RotMeshH`, `RotColorMatDpq` and `p2otz` |
| `libgpu` | `desenho/` | complete except `OpenTMD` and `ReadTMD` (TMD models go through `libgs`) |
| `libgs` | `desenho/psyq_gs` | complete except PMD (`GsLinkObject3`, `GsSortObject3`). Automatic polygon division by attribute is ignored |
| `libsnd`, `libspu` | `som/` | complete, with the caveats below |
| `libcd`, `libds` | `sistema/` | complete, reading the loose disc files |
| `libpress` | `dados/` | MDEC and sound encoder |
| `libmcrd`, `libcard` | `sistema/` | complete, on the Controller Pak |
| `libapi`, `libetc` | `sistema/` | events, threads, counters, controller |
| `libhmd` | none | all 20 functions missing |

**These answer but do nothing:** `libsio`, `libcomb`, `libgun`, `libmcx`, `mcgui`, `SpuSt*`, `SpuSetIRQ*`, `SpuSetPitchLFOVoice`, `SsSeqSkip`, `SsUtGetVagAddr*`. Reverb delay and feedback are stored, but the times are fixed per mode. `KanjiFnt*` prints digits and letters only.

**Checked** with `sh testes/roda.sh`, on a computer: 14 `libgte` functions against the original code inside a game (no differences), 2,109 MDEC images against ffmpeg (mean difference 0.45 out of 255), threads and events, and 55 consistency checks over `libgs`, `Divide*`, `libmcrd`, `St*`, the allocators and part of the sound libraries. **Not checked yet:** `libds`, the sound encoder, multitap and many `libsnd`, `libspu` and `libgpu` variants only compile. None of this batch has run on ares or on a real N64.

**Changes for existing users:** rotations now use the exact PS1 4.4 sine (`-DGTE64_SENO_ANTIGO` brings the old table back); `KIT_RAM_PS1 = 1` keeps the first 2 MB free for games with fixed addresses and needs the Expansion Pak; `St*` movies must be packed with `--com "*.STR"`; an SDK without the reverb patch now plays sound, without reverb; `novo/prepara.py` prepares decompiled sources and lists what is missing.
