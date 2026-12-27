#!/bin/sh
# 5色160 → 6色536 → 7色1778 と、直接飛ぶ
set -eu
cd "$(dirname "$0")"
P=${CADICAL_PREFIX:-/opt/homebrew}
c++ -O3 -std=c++17 -I"$P/include" jump.cpp "$P/lib/libcadical.a" -o jump
echo "own_160_k5.txt 6 39 536 5 4000 T 1 out_536.txt" | ./jump
echo "out_536.txt 7 2 1778 5 4000 T 1 out_1778.txt" | ./jump
python3 check.py out_536.txt
python3 check.py out_1778.txt
