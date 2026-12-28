#!/bin/sh
# The CHORDS river mock-up (river.c) as build/mock/river.gif and a sheet of stills. Needs clang and Pillow.
set -e
cd "$(dirname "$0")/../.."
rm -rf build/mock/frames
mkdir -p build/mock/frames
clang -std=c99 -O2 -Wall -Wextra -Wdouble-promotion -Wshadow -Wcast-align -Werror=cast-align -ffp-contract=off \
    tools/mock/river.c core/gfx.c -o build/mock/river
build/mock/river build/mock/frames 25 22.4
python3 tools/mock/river.py
