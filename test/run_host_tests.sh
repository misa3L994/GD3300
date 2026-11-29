#!/bin/sh
# Prueba el lector de tramas en la computadora, sin placa ni PlatformIO.
# Requiere g++. Uso: test/run_host_tests.sh
set -e
DIR=$(cd "$(dirname "$0")" && pwd)
OUT=$(mktemp -d)
g++ -std=c++11 -Wall -Wextra -I"$DIR/host" -I"$DIR/../src" \
    "$DIR/test_parser.cpp" "$DIR/../src/GD3300.cpp" -o "$OUT/test_parser"
"$OUT/test_parser"
