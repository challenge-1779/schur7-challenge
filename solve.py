"""問題を式にして解く部分 / builds one problem and solves it.

色 c の点 x,y,z で x+y=z となる組 (x=y も含む) を禁じる。
Forbids x+y=z (x=y allowed) inside each colour.
"""
import os
from math import gcd

HERE = os.path.dirname(os.path.abspath(__file__))


def read_colouring(path):
    with open(path, encoding="ascii") as f:
        s = "".join(f.read().split())
    if not s or not s.isdigit():
        raise ValueError("塗り方のファイルは数字だけで書いてください / digits only: " + path)
    return s


def violations(s, limit=10):
    """同じ色で x+y=z となる組を、全部の組を調べて返す / brute-force check."""
    n, out = len(s), []
    for x in range(1, n // 2 + 1):
        for y in range(x, n - x + 1):
            if s[x - 1] == s[y - 1] == s[x + y - 1]:
                out.append((x, y, x + y))
                if len(out) >= limit:
                    return out
    return out


def violations2(s):
    """別の方法での検算：色ごとにビット列をずらして重ねる / independent check."""
    ordered = same = 0                     # x と y を入れ替えた組も数える
    for c in set(s):
        bits = sum(1 << i for i, k in enumerate(s, 1) if k == c)
        for i, k in enumerate(s, 1):
            if k == c:
                ordered += bin((bits << i) & bits).count("1")
                same += bits >> (2 * i) & 1
    return (ordered + same) // 2


def domains(N, k, p):
    """各数に使える色の一覧を作る。None は「使える色がない数がある」。"""
    allowed = [set(range(k)) for _ in range(N + 1)]
    if "clock" in p:                       # 歩幅の時計 / clock condition
        M = N + 1
        for item in p["clock"].split(","):
            c, u, w = map(int, item.split(":"))
            for x in range(1, N + 1):
                r = u * x % M
                if min(r, M - r) < w:
                    allowed[x].discard(c)
    if "base" in p:                        # 両端固定 / fixed ends
        b = read_colouring(os.path.join(HERE, "materials", "bases", os.path.basename(p["base"]) + ".txt"))
        M, u, m = len(b) + 1, int(p["u"]), int(p["m"])
        if gcd(u, M) != 1:
            raise ValueError("u と土台の長さ+1 が互いに素ではありません")
        d = [None] + [int(b[u * x % M - 1]) for x in range(1, M)]
        bad = set()                        # 折り返すと違反になる位置は固定しない
        for x in range(1, M):
            for y in range(x, M):
                z = (x + y) % M
                if z and d[x] == d[y] == d[z]:
                    bad.update((x, y, z))
        for x in range(1, m + 1):
            if x not in bad:
                allowed[x] &= {d[x]}
                allowed[N + 1 - x] &= {d[x]}
    return allowed


def propagate(N, k, allowed):
    """色が1つに決まった数から、使えない色を消していく。矛盾なら False。"""
    fixed = [[] for _ in range(k)]
    todo = [x for x in range(1, N + 1) if len(allowed[x]) <= 1]
    seen = set()
    while todo:
        x = todo.pop()
        if x in seen:
            continue
        if not allowed[x]:
            return False
        seen.add(x)
        c = next(iter(allowed[x]))
        fixed[c].append(x)
        hit = set()
        for y in fixed[c]:
            hit.add(x + y)
            hit.add(abs(x - y))
        if x % 2 == 0:
            hit.add(x // 2)
        for z in hit:
            if 1 <= z <= N and c in allowed[z]:
                allowed[z].discard(c)
                if not allowed[z]:
                    return False
                if len(allowed[z]) == 1:
                    todo.append(z)
    return True


def solve(p):
    """戻り値 / returns: ("found", 塗り方) か ("none", None)"""
    from pysat.solvers import Cadical300
    N, k = int(p.get("N", 1779)), int(p.get("k", 7))
    allowed = domains(N, k, p)
    if not propagate(N, k, allowed):
        return "none", None
    sym = p.get("sym") == "1"              # 左右対称 / palindromic
    M = N + 1
    if sym:
        for x in range(1, M // 2 + 1):
            if 3 * x != M and x != M - x:
                both = allowed[x] & allowed[M - x]
                allowed[x], allowed[M - x] = set(both), set(both)
        if not propagate(N, k, allowed):
            return "none", None

    def rep(x):
        return M - x if sym and 2 * x > M and 3 * x != 2 * M else x

    var, n = {}, 0
    for x in range(1, N + 1):
        if rep(x) == x:
            for c in sorted(allowed[x]):
                n += 1
                var[x, c] = n
    s = Cadical300()
    s.configure({"seed": int(p.get("seed", 1))})
    for x in range(1, N + 1):
        if rep(x) == x:
            s.add_clause([var[x, c] for c in sorted(allowed[x])])
    for c in range(k):
        v = [0] * (N + 1)
        for x in range(1, N + 1):
            v[x] = var.get((rep(x), c), 0)
        A = [x for x in range(1, N + 1) if v[x]]
        for i, x in enumerate(A):
            vx = v[x]
            if 2 * x > N:
                break
            for y in A[i:]:
                z = x + y
                if z > N:
                    break
                if v[z]:
                    s.add_clause([-q for q in {vx, v[y], v[z]}])
    ok = s.solve()
    if not ok:
        return "none", None
    true = {q for q in s.get_model() if q > 0}
    out = "".join(str(next(c for c in sorted(allowed[rep(x)]) if var[rep(x), c] in true)) for x in range(1, N + 1))
    return "found", out
