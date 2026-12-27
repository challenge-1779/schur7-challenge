# 塗り方の検算：同じ色の x、y、x+y がないかを、2つの方法で数える
import sys
s = open(sys.argv[1]).read().strip()
n = len(s)
a = [(x, y, x + y) for x in range(1, n) for y in range(x, n - x + 1) if s[x-1] == s[y-1] == s[x+y-1]]
groups = {}
for i, c in enumerate(s, 1):
    groups.setdefault(c, set()).add(i)
b = sum(z - x in g for g in groups.values() for z in g for x in g if 2 * x <= z)
assert len(a) == b
print(f"{sys.argv[1]}: {n}個、{len(groups)}色、違反{b}組", a[:5])
