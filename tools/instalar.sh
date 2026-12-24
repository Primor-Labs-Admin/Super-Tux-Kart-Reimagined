#!/bin/sh
# Instala o SuperTuxKart Reimagined sobre uma copia do SuperTuxKart 1.5 oficial.
# Uso: sh instalar.sh [SuperTuxKart-1.5-linux-x86_64.tar.gz] [pasta de destino]
# Sem argumentos, procura o pacote oficial em Downloads e, se nao achar, baixa.
set -e
aqui=$(dirname "$(readlink -f "$0")")
nome=SuperTuxKart-1.5-linux-x86_64
oficial=$1
destino=${2:-$HOME/Jogos/SuperTuxKart-Reimagined}
if [ -z "$oficial" ]; then
    for d in "$HOME/Downloads" "$HOME/downloads" "$HOME"; do
        [ -f "$d/$nome.tar.gz" ] && oficial="$d/$nome.tar.gz" && break
    done
fi
if [ -z "$oficial" ]; then
    oficial="$HOME/$nome.tar.gz"
    echo "Baixando o SuperTuxKart 1.5 oficial (735 MB)..."
    curl -fL -C - -o "$oficial.parte" "https://github.com/supertuxkart/stk-code/releases/download/1.5/$nome.tar.gz"
    mv "$oficial.parte" "$oficial"
fi
echo "Instalando em $destino"
mkdir -p "$destino"
tar -xzf "$oficial" -C "$destino" --strip-components=1
cp -r "$aqui/jogo/." "$destino/"
echo "Pronto. Para jogar: $destino/jogar.sh"
