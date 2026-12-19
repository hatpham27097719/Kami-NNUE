#!/bin/sh
# Bien dich cong cu dau A/B cung ma nguon, khac cau hinh NNUE. Dung: sh nnue/build_nngame.sh  -> build/nngame
set -e; cd "$(dirname "$0")/.."; mkdir -p build
cp engine.h build/engine_b.h; echo "// b" >> build/engine_b.h   # #pragma once: can ban sao rieng cho ben B
F="-O3 -ffp-contract=off -fno-fast-math -std=c++17 -pthread -DKAMI_TT_BITS=20 -DKAMI_TUNE"
g++ $F -c -Dkami=kamiA engine.cpp -o build/nA.o
g++ $F -c -Dkami=kamiB engine.cpp -o build/nB.o
g++ -O3 -std=c++17 -pthread -DKAMI_TUNE nnue/nngame.cpp build/nA.o build/nB.o -o build/nngame
