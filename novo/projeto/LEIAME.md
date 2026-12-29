# @NOME@: projeto de N64

Saiu do conversor sem nenhuma compressão e sem ROM montada. São @MB@ MB em arquivos. Daqui em diante é com você.

## O que há aqui

| Pasta ou arquivo | O que é |
|---|---|
| `codigo/` | O jogo traduzido (`.S`). Pode mexer à mão. `relatorio.txt` lista o que não deu para traduzir |
| `filesystem/d/` | Os arquivos do disco, iguais aos originais. Vão para a ROM |
| `audio/` | Falas e músicas do CD em WAV. `lista.txt` diz de onde veio cada uma |
| `filmes/` | Filmes no formato original (`.str`). Não vão para a ROM desse jeito |
| `ajustes.mk` | Som, tamanho do cartucho e medidor |
| `jogo.json` | Ajustes da tradução. Depois de mudar: `make traduz` |
| `main.c` | O programa do N64 |
| `kit/` | Cópia dos módulos do kit. Mexer aqui só afeta este projeto |

## Montar

`make N64_INST=/caminho/da/libdragon`. Se não couber no cartucho, o `make` para e mostra os maiores arquivos.

`make traduz` escreve por cima de `codigo/`: guarde antes o que você mudou à mão lá dentro.

## Fazer caber

- **Tirar:** apague de `filesystem/d/` o que não quer na ROM. O jogo recebe zeros no lugar e o log avisa qual arquivo ele pediu. Se for uma sala que ele precisa, a tela fica preta.
- **Dados:** `mkasset -c 1 -o PASTA ARQUIVO` comprime um arquivo; ponha o resultado no lugar do original, com o mesmo nome. Ele passa a ser aberto inteiro na memória, então serve para arquivos pequenos.
- **Som:** `AUDIO` em `ajustes.mk`, para todos ou para um só. Gravação fora de `AUDIO_ENTRA` passa calada, no mesmo tempo.
- **Filmes:** converta com `kit/dados/filme.py`, ou com o seu próprio comando do ffmpeg e do `videoconv64`, e ponha em `filesystem/v/` como `00.h264` e `00.wav64`, com o número de `filmes/lista.txt`. Filme que não está lá é pulado.
- **Cenários e texturas:** ficam no formato do jogo, dentro dos arquivos do disco.

## Velocidade (`jogo.json`, em `"ponte"` e `"rsp"`)

- `"ritmo": { "telas_por_quadro": 2, "seguidos": 1, "desenho": ["0x80012345"] }`: com o jogo atrasado, pula as funções que só desenham. `seguidos` é quantas imagens pode pular em sequência: 1 deixa o movimento mais liso, mais que isso segura a velocidade e a imagem salta.
- `"rsp": { "lacos": ["0x80023456"] }`: funções que montam polígonos num laço passam para o RSP. O que não serve fica na CPU, com o motivo em `codigo/relatorio.txt`.
- `"rsp": { "confere": true }` mais `EXTRA = -DLACO_CONFERE`: roda na CPU e no RSP e compara. Use uma vez para cada laço novo.
- `ordem.ld`: lugar de cada função na memória. Ver `kit/ordem/README.md`.
- `EXTRA = -DPONTE_MEDE`: mede os quadros.

O conteúdo destas pastas pertence ao jogo: não publique.
