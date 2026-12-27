"""問題一覧を作る / builds problems.tsv.

両端固定：最初の探索で、どの土台でも時間切れになりやすかった並べ替え u を集めた。
"ends" family: multipliers u that stayed undecided for many bases in our first search.
"""
import glob
import os
import random

U = {
    545: [19, 137, 145, 181, 269, 277, 365, 401, 409, 523, 527],
    538: [1, 34, 38, 109, 148, 241, 298, 362, 391, 430, 505, 538],
    537: [1, 43, 135, 241, 257, 281, 297, 403, 495, 537],
    536: [40, 134, 148, 236, 245, 292, 301, 389, 403, 497],
}


def main():
    rows, skipped = [], 0
    for path in sorted(glob.glob("materials/bases/*.txt")):
        s = open(path).read().strip()
        name, M = os.path.basename(path)[:-4], len(s) + 1
        seen = set()
        for u in U.get(len(s), []):
            t = "".join(s[u * x % M - 1] for x in range(1, M))
            if t in seen:                  # 左右対称の土台では u と M-u が同じ問題
                skipped += 1
                continue
            seen.add(t)
            rows.append((name, u))
    random.Random(1779).shuffle(rows)      # どの番号を選んでも、いろいろな土台が混ざる
    with open("problems.tsv", "w") as f:
        f.write("id\tstrategy\tseconds\tparams\n")
        for i, (name, u) in enumerate(rows, 1):
            f.write("%d\tends\t1800\tbase=%s u=%d m=330\n" % (i, name, u))
    print(len(rows), "problems,", skipped, "mirror duplicates removed")


if __name__ == "__main__":
    main()
