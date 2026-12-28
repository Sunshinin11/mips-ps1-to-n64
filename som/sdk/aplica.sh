#!/bin/bash
# aplica.sh PASTA_DO_SDK [INSTALACAO] : poe as correcoes de som no codigo do SDK (libdragon / RDK) e reinstala a biblioteca e o conversor
set -e
S=$(cd "$1" && pwd); P=$(cd "$(dirname "$0")" && pwd)/som.patch
export N64_INST=${2:-${N64_INST:?diga onde o SDK esta instalado: N64_INST ou segundo argumento}}
cd "$S"
if git apply --reverse --check "$P" 2>/dev/null; then echo "correcoes ja aplicadas"
elif git apply --check "$P" 2>/dev/null; then git apply "$P"; echo "correcoes aplicadas"
else echo "o SDK mudou nesses trechos; veja som.patch e aplique a mao" >&2; exit 1; fi
make -j"$(nproc)" >/dev/null; make install >/dev/null; make -j"$(nproc)" -C tools audioconv64 >/dev/null; cp tools/audioconv64/audioconv64 "$N64_INST/bin/"
echo "pronto: audioconv64 aceita --wav-compress vadpcm,search=true"
