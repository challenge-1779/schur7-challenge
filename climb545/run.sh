#!/bin/sh
# 自作の5色160から、6色545と7色1727を作り直す
set -eu
cd "$(dirname "$0")"
P=${CADICAL_PREFIX:-/opt/homebrew}
for x in engine fix; do c++ -O3 -std=c++17 -I"$P/include" $x.cpp "$P/lib/libcadical.a" -o $x; done
rm -rf matches
python3 -B reproduce.py
