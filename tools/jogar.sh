#!/bin/sh
# Abre o SuperTuxKart Reimagined. As opcoes extras vao para o jogo.
raiz=$(dirname "$(readlink -f "$0")")
export SUPERTUXKART_DATADIR="$raiz" SUPERTUXKART_ASSETS_DIR="$raiz/data/"
export LD_LIBRARY_PATH="$raiz/lib:$LD_LIBRARY_PATH"
cd "$raiz"
exec "$raiz/bin/supertuxkart-reimagined" "$@"
