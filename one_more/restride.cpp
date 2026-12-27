// restride.cpp: 保存された列 w (長さ n, 一周 T) を自分の一周 T で全歩幅 r に読み替え、もう一度直す
// Usage: restride <w_file> <C> <n> <T> <max_r_try> <IT_asym> <sec> <sol_dir> <v1_dir>
#include <cadical.hpp>
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <numeric>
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

static long count_actual(const vector<int>& c, int n) {
    long v = 0;
    for (int x = 1; x <= n; ++x) {
        int cx = c[x];
        for (int y = x; x + y <= n; ++y)
            if (c[y] == cx && c[x + y] == cx) v++;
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

int main(int argc, char** argv) {
    if (argc < 10) {
        cerr << "Usage: restride <w_file> <C> <n> <T> <max_r_try> <IT_asym> <sec> <sol_dir> <v1_dir>\n";
        return 1;
    }
    string wf = argv[1];
    int C = stoi(argv[2]);
    int n = stoi(argv[3]);
    int T = stoi(argv[4]);
    int max_r = stoi(argv[5]);
    int IT = stoi(argv[6]);
    double sec = stod(argv[7]);
    string sol_dir = argv[8];
    string v1_dir = argv[9];

    ifstream fin(wf);
    string w;
    fin >> w;
    if ((int)w.size() != n) { cerr << "len mismatch\n"; return 1; }
    string bn = wf;
    auto sl = bn.rfind('/');
    if (sl != string::npos) bn = bn.substr(sl + 1);

    // Precompute adjacency for 1..n
    vector<vector<array<int, 2>>> at(n + 1);
    for (int x = 1; x <= n; ++x) {
        for (int y = x; x + y <= n; ++y) {
            int z = x + y;
            if (x == y) { at[x].push_back({z, z}); at[z].push_back({x, x}); }
            else { at[x].push_back({y, z}); at[y].push_back({x, z}); at[z].push_back({x, y}); }
        }
    }

    // Score all coprime strides r in [1, T/2] by initial violation count after greedy fill of missing points
    vector<pair<long, int>> strides;
    for (int r = 1; r <= T / 2; ++r) {
        if (std::gcd(r, T) != 1) continue;
        vector<int> c(n + 1, -1);
        vector<int> missing;
        for (int x = 1; x <= n; ++x) {
            int idx = (int)((long long)r * x % T);
            if (idx >= 1 && idx <= n) c[x] = w[idx - 1] - '0';
            else missing.push_back(x);
        }
        // Greedy color for missing points
        for (int x : missing) {
            int bestk = 0, bestv = 1e9;
            for (int k = 0; k < C; ++k) {
                int v = 0;
                for (auto& p : at[x]) if (c[p[0]] == k && c[p[1]] == k) v++;
                if (v < bestv) { bestv = v; bestk = k; }
            }
            c[x] = bestk;
        }
        long v0 = count_actual(c, n);
        strides.push_back({v0, r});
    }
    sort(strides.begin(), strides.end());
    int lim = min((int)strides.size(), max_r);

    long global_best = 1e9;
    int v1_cnt = 0, v0_cnt = 0;
    mt19937_64 g(1234567ULL + T * 97 + n);

    for (int si = 0; si < lim; ++si) {
        int r = strides[si].second;
        long v0 = strides[si].first;
        vector<int> cf(n + 1, -1);
        vector<int> missing;
        for (int x = 1; x <= n; ++x) {
            int idx = (int)((long long)r * x % T);
            if (idx >= 1 && idx <= n) cf[x] = w[idx - 1] - '0';
            else missing.push_back(x);
        }
        for (int x : missing) {
            int bestk = 0, bestv = 1e9;
            for (int k = 0; k < C; ++k) {
                int v = 0;
                for (auto& p : at[x]) if (cf[p[0]] == k && cf[p[1]] == k) v++;
                if (v < bestv) { bestv = v; bestk = k; }
            }
            cf[x] = bestk;
        }

        // Tabu search
        vector<array<int, 8>> K(n + 1, array<int, 8>{}), tb(n + 1, array<int, 8>{});
        for (int v = 1; v <= n; ++v)
            for (auto& p : at[v])
                if (cf[p[0]] == cf[p[1]]) K[v][cf[p[0]]]++;
        long V = count_actual(cf, n), bv = V;
        vector<int> best_full = cf;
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
        for (int it = 1; it <= IT && bv > 0; ++it) {
            int bd = 1e9, bx = -1, bk = 0, ct = 0;
            for (int v = 1; v <= n; ++v) {
                int o = K[v][cf[v]];
                if (o > 0) {
                    for (int k = 0; k < C; ++k) if (k != cf[v]) {
                        int d = K[v][k] - o;
                        if (tb[v][k] > it && V + d >= bv) continue;
                        if (d < bd) { bd = d; bx = v; bk = k; ct = 1; }
                        else if (d == bd && g() % ++ct == 0) { bx = v; bk = k; }
                    }
                }
            }
            if (bx < 0) break;
            tb[bx][cf[bx]] = it + 8 + (int)(g() % 12);
            V += bd;
            mv(bx, bk);
            if (V < bv) { bv = V; best_full = cf; }
        }

        if (bv > 0 && sec > 0 && ((C <= 6 && bv <= 1) || (C == 7 && bv <= 1))) {
            CaDiCaL::Solver s;
            s.set("quiet", 1);
            s.set("seed", (int)(r * 31 + 7));
            auto Q = [&](int i, int k) { return (i - 1) * C + k + 1; };
            for (int i = 1; i <= n; ++i) {
                for (int k = 0; k < C; ++k) s.add(Q(i, k));
                s.add(0);
            }
            for (int x = 1; x <= n; ++x)
                for (int y = x; x + y <= n; ++y)
                    for (int k = 0; k < C; ++k) {
                        s.add(-Q(x, k)); if (y != x) s.add(-Q(y, k)); s.add(-Q(x + y, k)); s.add(0);
                    }
            for (int i = 1; i <= n; ++i)
                for (int k = 0; k < C; ++k)
                    s.phase(k == best_full[i] ? Q(i, k) : -Q(i, k));
            Term tm; tm.e = Cl::now() + chrono::milliseconds((long)(sec * 1000));
            s.connect_terminator(&tm);
            int res = s.solve();
            s.disconnect_terminator();
            if (res == 10) {
                for (int i = 1; i <= n; ++i)
                    for (int k = 0; k < C; ++k)
                        if (s.val(Q(i, k)) > 0) { best_full[i] = k; break; }
                bv = count_actual(best_full, n);
            }
        }

        if (bv < global_best) global_best = bv;
        if (bv == 0) {
            v0_cnt++;
            string z; for (int x = 1; x <= n; ++x) z += char('0' + best_full[x]);
            string of = sol_dir + "/WIN_c" + to_string(C) + "_n" + to_string(n) + "_T" + to_string(T) + "_r" + to_string(r) + "_" + bn;
            save_atomic(of, z);
            printf("WIN c=%d n=%d T=%d r=%d %s 実違反%ld>0 %s\n", C, n, T, r, bn.c_str(), v0, of.c_str());
            fflush(stdout);
            break;
        } else if (bv == 1) {
            v1_cnt++;
            string z; for (int x = 1; x <= n; ++x) z += char('0' + best_full[x]);
            string of = v1_dir + "/v1_c" + to_string(C) + "_n" + to_string(n) + "_T" + to_string(T) + "_r" + to_string(r) + "_" + bn;
            save_atomic(of, z);
            printf("V1  c=%d n=%d T=%d r=%d %s 実違反%ld>1 %s\n", C, n, T, r, bn.c_str(), v0, of.c_str());
            fflush(stdout);
        }
    }
    printf("SUMMARY %s c=%d n=%d T=%d tried_r=%d/%zu best_bv=%ld v0=%d v1=%d\n",
           bn.c_str(), C, n, T, lim, strides.size(), global_best, v0_cnt, v1_cnt);
    fflush(stdout);
    return 0;
}
