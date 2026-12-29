# ordem: o lugar de cada função na memória

O cache de código do N64 tem 16 KB, e cada endereço só cabe num lugar dele. Duas funções usadas juntas, a um múltiplo de 16 KB uma da outra, se expulsam a cada chamada.
`ordem.py` lê um traço do que o processador executou, passa por um cache simulado e procura a ordem com menos recargas. Serve para qualquer port.

1. Compile o port. O `.map` fica na pasta `build`.
2. Grave o traço de uma cena pesada: `ares-test ordem/traco.js jogo.z64 cena.traco 90 0.5 "20:Start 28:A"`. Precisa do ares-64 compilado com `ARES_ENABLE_DEBUG_TOOLS`. Use duas ou mais cenas para a ordem não valer só para uma.
3. `python3 ordem/ordem.py build/jogo.map cena.traco outra.traco ordem.ld --segundos 400`
4. Compile de novo: `kit.mk` usa o `ordem.ld` da pasta do port (ou o que estiver em `KIT_ORDEM`).

`kit.mk` já usa `padrao.ld` quando o projeto não tem `ordem.ld`. Ele só arruma as funções do conversor e foi achado com cenas de mais de um jogo (`--kit`, e cada traço de outro projeto como `cena.traco,build/outro.map`). Um `ordem.ld` do próprio jogo rende mais.

O arquivo só tem nomes de funções. Se o código mudar, ele continua valendo, mas vale refazer a busca.
