#!/bin/sh
set -eu
for suite in test interaction_test release_test v2_test; do
  gcc -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=all "$suite.c" -lm -o verify
  ASAN_OPTIONS=detect_leaks=0 ./verify
done
gcc panel_test.c -lm -l:libcairo.so.2 -o layout
./layout
file SnowTale.exe
objdump -p SnowTale.exe | grep -Ei 'D3D11CreateDevice|D2D1CreateFactory|UpdateLayeredWindow'
