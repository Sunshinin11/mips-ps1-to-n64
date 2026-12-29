#!/bin/sh
# roda.sh: confere o kit no computador, sem o SDK do N64. Pede gcc-mips-linux-gnu, qemu-user e, para a segunda parte, o executavel de um jogo seu
#     sh testes/roda.sh
#     sh testes/roda.sh SLUS_009.23 symbol_addrs.txt      confere tambem a libgte com a que esta dentro do jogo
set -e; cd "$(dirname "$0")/.."; T=$(mktemp -d); trap 'rm -rf "$T"' EXIT
I="-Itestes/falso -Ipsx -Igte -Idesenho -Isom -Isistema -Idados"; M="mips-linux-gnu-gcc -O1 -static -mabi=32 -march=mips32r2 -fno-strict-aliasing -fwrapv -w $I"
$M testes/tarefa.c sistema/tarefa64.c sistema/tarefa64_troca.S sistema/bios64.c -o "$T/tarefa"; qemu-mips "$T/tarefa"
$M -DCOM_SEQ testes/bibliotecas.c gte/gte64.c gte/psyq_gte.c desenho/psyq_gpu.c desenho/psyq_gs.c desenho/psyq_divide.c som/psyq_som.c som/psyq_som2.c som/seq64.c sistema/mcrd64.c sistema/st64.c sistema/libc64.c -o "$T/bibliotecas" -lm; qemu-mips "$T/bibliotecas"
[ -z "$2" ] || { gcc -O2 -w -shared -fPIC -fno-strict-aliasing -fwrapv $I testes/gte_lib.c -o "$T/libg.so" -lm; python3 testes/confere_libgte.py "$1" "$T/libg.so" "$2"; }
