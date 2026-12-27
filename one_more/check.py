# 使い方: python3 check.py ファイル…   1行に1つの塗り方。「-」は空き。残っている違反の組を数えます。
import sys
from collections import Counter
for f in sys.argv[1:]:
    C = Counter()
    for s in open(f).read().split():
        n = len(s)
        v = [(x, y, x + y) for x in range(1, n // 2 + 1) for y in range(x, n - x + 1)
             if s[x-1] != '-' and s[x-1] == s[y-1] == s[x+y-1]]
        C[n, len(set(s) - {'-'}), s.count('-'), len(v)] += 1
    for (n, k, b, v), m in sorted(C.items()):
        print(f'{f}: {n}個 {k}色 空き{b} 違反{v}組 … {m}本')
