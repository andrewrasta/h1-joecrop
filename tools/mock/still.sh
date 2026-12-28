#!/bin/sh
# The three displays of still.c, side by side: build/mock/still.gif, each alone, and a sheet of stills.
set -e
cd "$(dirname "$0")/../.."
mkdir -p build/mock
clang -std=c99 -O2 -Wall -Wextra -Wdouble-promotion -Wshadow -Wcast-align -Werror=cast-align -ffp-contract=off \
    tools/mock/still.c core/gfx.c -o build/mock/still
for s in 0 1 2; do
    rm -rf "build/mock/still$s"
    mkdir -p "build/mock/still$s"
    build/mock/still $s "build/mock/still$s" 25 14.4 &
done
wait
python3 tools/mock/still.py
