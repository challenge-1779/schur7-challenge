#!/bin/sh
# 自作の536個から、違反1組の1779を作る（1〜2分）。CaDiCaL が必要: brew install cadical
set -e
cd "$(dirname "$0")"; rm -rf out; mkdir -p out/near out/sol
P=${CADICAL_PREFIX:-$(brew --prefix cadical)}
for p in jump_bigT restride; do c++ -O3 -std=c++17 -I"$P/include" $p.cpp -o out/$p -L"$P/lib" -lcadical; done
# 1. 一周1787の円で塗り、先頭の1779個だけ残す（違反2〜3組の列ができる）
u=1; while [ $u -le 60 ]; do echo "../materials/own_536_6colors.txt 7 $u 1779 1787 0.5 20000 20000 1 out/zero_$u.txt out/near_$u.txt"; u=$((u+1)); done | ./out/jump_bigT
# 2. できた列を、一周1787のいろいろな歩幅で読み替えて、もう一度直す
for f in $(ls out/near_*.txt | head -3); do ./out/restride "$f" 7 1779 1787 60 15000 0.2 out/sol out/near & done; wait
cat out/near/*.txt > out/all.txt && python3 check.py out/all.txt
