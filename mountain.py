"""塗り方の難所を数え、2つの塗り方が同じ山かどうかを比べる。
使い方: python3 mountain.py A.txt [B.txt]
ファイルは、1から順に色を0〜6で書いた文字列。
"""
import sys
from math import gcd, sqrt

BINS = 240

def load(path):
    s = "".join(open(path).read().split())
    if not s or set(s) - set("0123456"):
        sys.exit(f"{path}: 0〜6だけの文字列にしてください")
    N = len(s)
    c = [None] + [int(k) for k in s]
    for x in range(1, N + 1):
        for y in range(x, N - x + 1):
            if c[x] == c[y] == c[x + y]:
                sys.exit(f"{path}: 違反 {x}+{y}={x + y}")
    return N, c

def keystones(N, c):
    """その数の色だけを替えても、違反ができない色がほかにある数"""
    cls = [{x for x in range(1, N + 1) if c[x] == k} for k in range(7)]
    out = []
    for x in range(1, N + 1):
        for k in range(7):
            m = cls[k]
            if k == c[x] or 2 * x in m or (x % 2 == 0 and x // 2 in m):
                continue
            if any(y + x in m or x - y in m for y in m):
                continue
            out.append(x)
            break
    return out

def patterns(T, K):
    out = set()
    for w in range(1, T // 2 + 1):
        if gcd(w, T) == 1:
            b = 0
            for x in K:
                p = w * x % T
                b |= 1 << min(2 * min(p, T - p) * BINS // T, BINS - 1)
            out.add(b)
    return out

def likeness(P, Q):
    best = -1.0
    q = [(b, b.bit_count()) for b in Q]
    for a in P:
        n = a.bit_count()
        for b, m in q:
            v = n * (BINS - n) * m * (BINS - m)
            if v:
                best = max(best, (BINS * (a & b).bit_count() - n * m) / sqrt(v))
    return best

if __name__ == "__main__":
    if len(sys.argv) not in (2, 3):
        sys.exit(__doc__)
    P = []
    for f in sys.argv[1:]:
        N, c = load(f)
        K = keystones(N, c)
        print(f"{f}: 長さ {N}、難所 {len(K)} 個")
        P.append(patterns(N + 1, K))
    if len(P) == 2:
        r = likeness(*P)
        print(f"難所の位置の似方 {r:.2f}：" + ("同じ山" if r >= 0.8 else "別の山" if r < 0.5 else "どちらとも決められない"))
