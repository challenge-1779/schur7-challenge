// jump_bigT.cpp: 目標個数 n と一周 T (T >= n+1) を別々に指定できる jump 拡張版
// 1行入力: base_file C u n T sec IT_sym IT_asym seed out_file v1_file
// 違反数はすべて「実際の組数（鏡をまとめない数）」で出力する。
#include <cadical.hpp>
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <string>
#include <unistd.h>
#include <vector>

using namespace std;
typedef chrono::steady_clock Cl;
struct Term : CaDiCaL::Terminator {
    Cl::time_point e;
    bool terminate() override { return Cl::now() > e; }
};
static double el(Cl::time_point a) { return chrono::duration<double>(Cl::now() - a).count(); }

static long count_actual_viols(const vector<int>& c, int n) {
    long v = 0;
    for (int x = 1; x <= n; ++x) {
        int cx = c[x];
        for (int y = x; x + y <= n; ++y) {
            if (c[y] == cx && c[x + y] == cx) v++;
        }
    }
    return v;
}

static void save_atomic(const string& path, const string& z) {
    string tm = path + ".tmp";
    FILE* o = fopen(tm.c_str(), "w");
    if (!o) return;
    fprintf(o, "%s\n", z.c_str());
    fflush(o);
    fsync(fileno(o));
    fclose(o);
    rename(tm.c_str(), path.c_str());
}

int main() {
    char fn[4000], of[4000], v1f[4000];
    int C, u, n, T, IT_sym, IT_asym, seed;
    double sec;
    while (scanf("%3999s %d %d %d %d %lf %d %d %d %3999s %3999s",
                 fn, &C, &u, &n, &T, &sec, &IT_sym, &IT_asym, &seed, of, v1f) == 11) {
        auto t0 = Cl::now();
        mt19937_64 g(seed * 1000003ULL + (uint64_t)u * 7919 + (uint64_t)T * 131 + n);

        static char buf[9999];
        FILE* f = fopen(fn, "r");
        if (!f || fscanf(f, "%9998s", buf) != 1) return 1;
        fclose(f);
        string b = buf;
        int m = (int)b.size() + 1;
        string a;
        a.reserve(m - 1);
        for (int x = 1; x < m; ++x) a += b[(long)u * x % m - 1];

        // 1) Mirror pairing ONLY when both x and T-x are in [1, n]
        auto rep = [&](int x) {
            int y = T - x;
            if (y < 1 || y > n) return x;
            if (T % 3 == 0 && x == 2 * (T / 3)) return x;
            if (T % 3 == 0 && y == 2 * (T / 3)) return x;
            return min(x, y);
        };
        vector<int> id(n + 1, -1), R;
        for (int x = 1; x <= n; ++x) {
            if (rep(x) == x) {
                id[x] = (int)R.size();
                R.push_back(x);
            }
        }
        for (int x = 1; x <= n; ++x) id[x] = id[rep(x)];
        int nr = (int)R.size();

        // Initial coloring on representatives (and full 1..n)
        vector<int> c(nr);
        for (int i = 0; i < nr; ++i) {
            int x = R[i];
            int h = min(x, T - x);
            c[i] = (h >= 1 && h < m) ? (a[h - 1] - '0') : (C - 1);
        }
        vector<int> c_init(n + 1);
        for (int x = 1; x <= n; ++x) c_init[x] = c[id[x]];
        long v0_actual = count_actual_viols(c_init, n);

        // Stage 1: Symmetric tabu search on representatives (triples x+y <= n)
        vector<int> best_sym = c;
        if (IT_sym > 0 && v0_actual > 0) {
            vector<array<int, 3>> A;
            A.reserve((long)n * n / 4);
            for (int x = 1; x <= n; ++x) {
                for (int y = x; x + y <= n; ++y) {
                    array<int, 3> q = {id[x], id[y], id[x + y]};
                    if (q[0] > q[1]) swap(q[0], q[1]);
                    if (q[1] > q[2]) swap(q[1], q[2]);
                    if (q[0] > q[1]) swap(q[0], q[1]);
                    A.push_back(q);
                }
            }
            sort(A.begin(), A.end());
            A.erase(unique(A.begin(), A.end()), A.end());

            vector<vector<array<int, 2>>> at(nr);
            for (auto& q : A) {
                int x = q[0], y = q[1], z = q[2];
                if (x == y && y == z) continue;
                if (x == y) { at[x].push_back({z, z}); at[z].push_back({x, x}); }
                else if (y == z) { at[x].push_back({y, y}); at[y].push_back({x, x}); }
                else { at[x].push_back({y, z}); at[y].push_back({x, z}); at[z].push_back({x, y}); }
            }
            vector<array<int, 8>> K(nr, array<int, 8>{}), tb(nr, array<int, 8>{});
            for (int v = 0; v < nr; ++v)
                for (auto& p : at[v])
                    if (c[p[0]] == c[p[1]]) K[v][c[p[0]]]++;
            long V = 0;
            for (auto& q : A) V += (c[q[0]] == c[q[1]] && c[q[1]] == c[q[2]]);
            long bv = V;
            auto mv = [&](int v, int k) {
                int o = c[v];
                for (auto& p : at[v]) {
                    int x = p[0], y = p[1];
                    if (x == y) { K[x][o]--; K[x][k]++; }
                    else {
                        if (c[y] == o) K[x][o]--; else if (c[y] == k) K[x][k]++;
                        if (c[x] == o) K[y][o]--; else if (c[x] == k) K[y][k]++;
                    }
                }
                c[v] = k;
            };
            for (int it = 1; it <= IT_sym && bv > 0; ++it) {
                int bd = 1e9, bx = -1, bk = 0, ct = 0;
                for (int v = 0; v < nr; ++v) {
                    int o = K[v][c[v]];
                    if (o > 0) {
                        for (int k = 0; k < C; ++k) if (k != c[v]) {
                            int d = K[v][k] - o;
                            if (tb[v][k] > it && V + d >= bv) continue;
                            if (d < bd) { bd = d; bx = v; bk = k; ct = 1; }
                            else if (d == bd && g() % ++ct == 0) { bx = v; bk = k; }
                        }
                    }
                }
                if (bx < 0) break;
                tb[bx][c[bx]] = it + 8 + (int)(g() % 12);
                V += bd;
                mv(bx, bk);
                if (V < bv) { bv = V; best_sym = c; }
            }
        }

        // Expand to independent 1..n (break mirror!)
        vector<int> cf(n + 1);
        for (int x = 1; x <= n; ++x) cf[x] = best_sym[id[x]];
        long bv_actual = count_actual_viols(cf, n);
        vector<int> best_full = cf;

        // Stage 2: Independent (mirror-free) tabu search on 1..n
        if (IT_asym > 0 && bv_actual > 0) {
            vector<vector<array<int, 2>>> at(n + 1);
            for (int x = 1; x <= n; ++x) {
                for (int y = x; x + y <= n; ++y) {
                    int z = x + y;
                    if (x == y) {
                        at[x].push_back({z, z});
                        at[z].push_back({x, x});
                    } else {
                        at[x].push_back({y, z});
                        at[y].push_back({x, z});
                        at[z].push_back({x, y});
                    }
                }
            }
            vector<array<int, 8>> K(n + 1, array<int, 8>{}), tb(n + 1, array<int, 8>{});
            for (int v = 1; v <= n; ++v)
                for (auto& p : at[v])
                    if (cf[p[0]] == cf[p[1]]) K[v][cf[p[0]]]++;
            long V = bv_actual;
            auto mv = [&](int v, int k) {
                int o = cf[v];
                for (auto& p : at[v]) {
                    int x = p[0], y = p[1];
                    if (x == y) { K[x][o]--; K[x][k]++; }
                    else {
                        if (cf[y] == o) K[x][o]--; else if (cf[y] == k) K[x][k]++;
                        if (cf[x] == o) K[y][o]--; else if (cf[x] == k) K[y][k]++;
                    }
                }
                cf[v] = k;
            };
            for (int it = 1; it <= IT_asym && bv_actual > 0; ++it) {
                int bd = 1e9, bx = -1, bk = 0, ct = 0;
                for (int v = 1; v <= n; ++v) {
                    int o = K[v][cf[v]];
                    if (o > 0) {
                        for (int k = 0; k < C; ++k) if (k != cf[v]) {
                            int d = K[v][k] - o;
                            if (tb[v][k] > it && V + d >= bv_actual) continue;
                            if (d < bd) { bd = d; bx = v; bk = k; ct = 1; }
                            else if (d == bd && g() % ++ct == 0) { bx = v; bk = k; }
                        }
                    }
                }
                if (bx < 0) break;
                tb[bx][cf[bx]] = it + 8 + (int)(g() % 12);
                V += bd;
                mv(bx, bk);
                if (V < bv_actual) { bv_actual = V; best_full = cf; }
            }
        }

        double t1 = el(t0);
        int r = 0;
        if (bv_actual == 0) {
            r = 10;
        } else if (sec > 0 && ((C <= 6 && bv_actual <= 6) || (C == 7 && bv_actual <= 3))) {
            // Stage 3: Independent SAT with best_full as phase hint
            CaDiCaL::Solver s;
            s.set("quiet", 1);
            s.set("seed", seed);
            auto Q = [&](int i, int k) { return (i - 1) * C + k + 1; };
            for (int i = 1; i <= n; ++i) {
                for (int k = 0; k < C; ++k) s.add(Q(i, k));
                s.add(0);
            }
            for (int x = 1; x <= n; ++x) {
                for (int y = x; x + y <= n; ++y) {
                    int z = x + y;
                    for (int k = 0; k < C; ++k) {
                        s.add(-Q(x, k));
                        if (y != x) s.add(-Q(y, k));
                        s.add(-Q(z, k));
                        s.add(0);
                    }
                }
            }
            for (int i = 1; i <= n; ++i)
                for (int k = 0; k < C; ++k)
                    s.phase(k == best_full[i] ? Q(i, k) : -Q(i, k));
            Term tm;
            tm.e = Cl::now() + chrono::milliseconds((long)(sec * 1000));
            s.connect_terminator(&tm);
            r = s.solve();
            s.disconnect_terminator();
            if (r == 10) {
                for (int i = 1; i <= n; ++i)
                    for (int k = 0; k < C; ++k)
                        if (s.val(Q(i, k)) > 0) { best_full[i] = k; break; }
                bv_actual = count_actual_viols(best_full, n);
            }
        }

        string z;
        z.reserve(n);
        for (int x = 1; x <= n; ++x) z += char('0' + best_full[x]);
        long bad = count_actual_viols(best_full, n);
        if (r == 10 && bad == 0) {
            if (string(of) != "-") save_atomic(of, z);
        } else if (string(v1f) != "-" && ((C <= 6 && bad <= 2) || (C == 7 && bad <= 3))) {
            save_atomic(v1f, z);
        }

        string bn = fn;
        auto sl = bn.rfind('/');
        if (sl != string::npos) bn = bn.substr(sl + 1);
        printf("%s c=%d n=%d T=%d u=%d %s 種%d 実違反%ld>%ld 局所%.2f秒 計%.2f秒%s\n",
               (r == 10 && bad == 0) ? "解あり" : (r == 20 ? "解なし" : "時間切れ"),
               C, n, T, u, bn.c_str(), seed, v0_actual, bad, t1, el(t0),
               (r == 10 && bad == 0 && string(of) != "-") ? (string(" ") + of).c_str() :
               (bad == 1 && string(v1f) != "-") ? (string(" V1:") + v1f).c_str() : "");
        fflush(stdout);
    }
    return 0;
}
