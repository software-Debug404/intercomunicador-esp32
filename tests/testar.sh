#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

for nome in Alcance Protoboard Sinal; do
    echo "Testando $nome"
    "${CXX:-c++}" -std=c++17 -Wall -Wextra -Itests/sim -I. \
        -DSKETCH="\"$nome/$nome.ino\"" -D"PROGRAMA_$nome" \
        tests/radio.cpp -o "$tmp/$nome"
    "$tmp/$nome"
done
echo "Testes de rádio aprovados"
