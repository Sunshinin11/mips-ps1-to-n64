# laco: laços de desenho do jogo no RSP

Todo jogo de PS1 tem funções que repetem a mesma coisa para cada polígono: carregam vértices, chamam o GTE, montam o pacote e o penduram na lista de desenho. `laco.py` pega o código de máquina de uma função dessas e escreve o microcódigo equivalente. A CPU só manda o trabalho e pendura os pacotes prontos.

## Como usar

No JSON do jogo:

```json
"rsp": { "lacos": ["0x80023456", "0x80023A00"], "confere": false }
```

- O laço que não serve continua na CPU e o tradutor escreve o motivo.
- Laço novo: ponha `"confere": true` e compile com `-DLACO_CONFERE`. Ele roda na CPU e no RSP e o log mostra qualquer diferença. Desligue depois.
- Laços que não cabem juntos no RSP são divididos em vários microcódigos.

## Limites

- Até 860 instruções por microcódigo e 2.400 bytes de dados por laço.
- A CPU ainda espera o RSP terminar cada chamada. O ganho é parcial.
- As funções são escolhidas por você: o conversor não procura sozinho.

## Conferido

Quatro laços do Resident Evil 3 em 2.500 chamadas durante o jogo, sem diferença. O quadro desenhado caiu de 4,96 para 4,65 milhões de ciclos. Medido no emulador ares-64, não num N64 real.
