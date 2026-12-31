#!/bin/sh
# Run in a fresh checkout. No engine installation is needed on the host.
set -eu
src=Unreal/Source/RuinsOfStalingrad/Private
g++ -std=c++20 -pthread -O2 -fno-fast-math -Wall -Wextra -Wpedantic -I"$src" "$src"/Art/*.cpp "$src"/Play/*.cpp Field/Worker.cpp -o Field/ruins-field
npm ci --prefix Field --ignore-scripts --omit=dev --no-audit --no-fund
node Field/Prove.mjs
node Field/HouseProof.mjs
