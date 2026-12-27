// ball_sat.cpp: 違反1組の列から妨げの輪(K点)を広げて局所SATで解き、UNSATなら平原を歩いて再試行する
// Usage: ball_sat <file_list_or_single> <C> <K> <mode:0,1,2> <sec> <walk_rounds> <walk_steps> <seed> <sol_dir>
#include <cadical.hpp>
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <queue>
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

struct State {
    int n, C;
    vector<int> c; // 1..n
    vector<vector<array<int, 2>>> at;
    vector<array<int, 8>> K;
    long V;

    void init(const string& w, int colors) {
        n = (int)w.size();
        C = colors;
        c.assign(n + 1, 0);
        for (int i = 1; i <= n; ++i) c[i] = w[i - 1] - '0';
        at.assign(n + 1, {});
        for (int x = 1; x <= n; ++x) {
            for (int y = x; x + y <= n; ++y) {
                int z = x + y;
                if (x == y) { at[x].push_back({z, z}); at[z].push_back({x, x}); }
                else { at[x].push_back({y, z}); at[y].push_back({x, z}); at[z].push_back({x, y}); }
            }
        }
        K.assign(n + 1, array<int, 8>{});
        for (int v = 1; v <= n; ++v)
            for (auto& p : at[v])
                if (c[p[0]] == c[p[1]]) K[v][c[p[0]]]++;
        V = 0;
        for (int x = 1; x <= n; ++x) {
            int cx = c[x];
            for (int y = x; x + y <= n; ++y)
                if (c[y] == cx && c[x + y] == cx) V++;
        }
    }

    void mv(int v, int nk) {
        int o = c[v];
        if (o == nk) return;
        V += K[v][nk] - K[v][o];
        for (auto& p : at[v]) {
            int x = p[0], y = p[1];
            if (x == y) { K[x][o]--; K[x][nk]++; }
            else {
                if (c[y] == o) K[x][o]--; else if (c[y] == nk) K[x][nk]++;
                if (c[x] == o) K[y][o]--; else if (c[x] == nk) K[y][nk]++;
            }
        }
        c[v] = nk;
    }

    // Walk on the plateau (keep V <= 1) for `steps` moves; returns true if V == 0 reached!
    bool walk_plateau(int steps, mt19937_64& rng) {
        if (V == 0) return true;
        int last_v = -1;
        for (int s = 0; s < steps; ++s) {
            vector<pair<int, int>> moves;
            // Prioritize moves involving currently violating points, plus any neutral (V<=1) moves
            for (int v = 1; v <= n; ++v) {
                int cur = K[v][c[v]];
                for (int k = 0; k < C; ++k) {
                    if (k == c[v]) continue;
                    int d = K[v][k] - cur;
                    if (V + d == 0) { mv(v, k); return true; }
                    if (V + d <= 1) {
                        // Weight moves that change the violating triple higher so the violation actually moves!
                        if (v != last_v || moves.empty()) {
                            moves.push_back({v, k});
                            if (cur > 0) { moves.push_back({v, k}); moves.push_back({v, k}); }
                        }
                    }
                }
            }
            if (moves.empty()) break;
            auto [v, k] = moves[rng() % moves.size()];
            last_v = v;
            mv(v, k);
            if (V == 0) return true;
        }
        return (V == 0);
    }

    // Select K points forming the blocker ball around all violating triples
    vector<int> select_ball(int targetK, int mode, mt19937_64& rng) {
        vector<char> inS(n + 1, 0);
        vector<int> S;
        auto add_pt = [&](int v) {
            if (!inS[v] && (int)S.size() < targetK) {
                inS[v] = 1;
                S.push_back(v);
                return true;
            }
            return false;
        };

        // Start with all points in violating triples
        for (int x = 1; x <= n; ++x) {
            int cx = c[x];
            for (int y = x; x + y <= n; ++y) {
                if (c[y] == cx && c[x + y] == cx) {
                    add_pt(x); add_pt(y); add_pt(x + y);
                }
            }
        }
        if (S.empty()) add_pt(1);

        if (mode == 1) {
            // Priority-BFS: expand lowest-blocker-count (v, k) pairs first!
            // pq element: (blocker_count, tie_rand, v, k)
            using PQItem = tuple<int, uint64_t, int, int>;
            priority_queue<PQItem, vector<PQItem>, greater<PQItem>> pq;
            auto push_v = [&](int v) {
                for (int k = 0; k < C; ++k) {
                    if (k == c[v]) continue;
                    pq.push({K[v][k], rng(), v, k});
                }
            };
            for (int v : S) push_v(v);
            while (!pq.empty() && (int)S.size() < targetK) {
                auto [cnt, _, v, k] = pq.top();
                pq.pop();
                for (auto& p : at[v]) {
                    if (c[p[0]] == k && c[p[1]] == k) {
                        if (add_pt(p[0])) push_v(p[0]);
                        if ((int)S.size() >= targetK) break;
                        if (add_pt(p[1])) push_v(p[1]);
                        if ((int)S.size() >= targetK) break;
                    }
                }
            }
        } else {
            // mode 0: deterministic min-2-colors BFS; mode 2: randomized top-3-colors BFS
            size_t head = 0;
            while (head < S.size() && (int)S.size() < targetK) {
                int v = S[head++];
                vector<pair<int, int>> cols;
                for (int k = 0; k < C; ++k) if (k != c[v]) cols.push_back({K[v][k], k});
                sort(cols.begin(), cols.end());
                int pick_cnt = (mode == 0) ? min(2, (int)cols.size()) : min(3, (int)cols.size());
                if (mode == 2) shuffle(cols.begin(), cols.begin() + pick_cnt, rng);
                int use_cnt = (mode == 0) ? min(2, (int)cols.size()) : 1;
                for (int ci = 0; ci < use_cnt && (int)S.size() < targetK; ++ci) {
                    int k = cols[ci].second;
                    vector<int> blk;
                    for (auto& p : at[v]) {
                        if (c[p[0]] == k && c[p[1]] == k) {
                            blk.push_back(p[0]);
                            if (p[1] != p[0]) blk.push_back(p[1]);
                        }
                    }
                    if (mode == 2) shuffle(blk.begin(), blk.end(), rng);
                    for (int u : blk) {
                        add_pt(u);
                        if ((int)S.size() >= targetK) break;
                    }
                }
            }
        }
        // If still under targetK (disconnected), fill with random points
        while ((int)S.size() < targetK && (int)S.size() < n) {
            add_pt((int)(rng() % n) + 1);
        }
        return S;
    }

    // Solve local SAT freeing S, fixing all other points. Returns (code: 10=SAT, 20=UNSAT, 0=TIMEOUT, elapsed, sol_string)
    tuple<int, double, string> solve_local_sat(const vector<int>& S, double sec, int seed) {
        auto t0 = Cl::now();
        vector<int> idx(n + 1, -1);
        for (int i = 0; i < (int)S.size(); ++i) idx[S[i]] = i;
        int mS = (int)S.size();

        CaDiCaL::Solver s;
        s.set("quiet", 1);
        s.set("seed", seed);
        auto Q = [&](int i, int k) { return i * C + k + 1; };

        vector<array<char, 8>> forbid(mS, array<char, 8>{});
        // Check all triples involving at least one point in S
        // Fast scan: iterate over all x <= y, x+y <= n is O(n^2/4) ~ 800k for n=1779 (~2ms!)
        for (int x = 1; x <= n; ++x) {
            int ix = idx[x];
            for (int y = x; x + y <= n; ++y) {
                int z = x + y;
                int iy = idx[y], iz = idx[z];
                if (ix < 0 && iy < 0 && iz < 0) continue;
                int free_cnt = (ix >= 0) + (iy >= 0) + (iz >= 0);
                if (free_cnt == 1) {
                    int fi = (ix >= 0) ? ix : ((iy >= 0) ? iy : iz);
                    int c1 = (ix >= 0) ? c[y] : c[x];
                    int c2 = (iz >= 0) ? c[y] : c[z];
                    if (c1 == c2) forbid[fi][c1] = 1;
                } else if (free_cnt == 2) {
                    // 1 fixed (color fc), 2 free (u, v)
                    int fc, u, v;
                    if (ix < 0) { fc = c[x]; u = iy; v = iz; }
                    else if (iy < 0) { fc = c[y]; u = ix; v = iz; }
                    else { fc = c[z]; u = ix; v = iy; }
                    if (u == v) forbid[u][fc] = 1;
                    else { s.add(-Q(u, fc)); s.add(-Q(v, fc)); s.add(0); }
                } else {
                    // All 3 free
                    for (int k = 0; k < C; ++k) {
                        s.add(-Q(ix, k));
                        if (iy != ix) s.add(-Q(iy, k));
                        s.add(-Q(iz, k));
                        s.add(0);
                    }
                }
            }
        }
        for (int i = 0; i < mS; ++i) {
            for (int k = 0; k < C; ++k) {
                if (forbid[i][k]) { s.add(-Q(i, k)); s.add(0); }
            }
            bool any = false;
            for (int k = 0; k < C; ++k) {
                if (!forbid[i][k]) { s.add(Q(i, k)); any = true; }
            }
            s.add(0);
            if (!any) return {20, el(t0), ""};
            for (int k = 0; k < C; ++k)
                if (!forbid[i][k]) s.phase(k == c[S[i]] ? Q(i, k) : -Q(i, k));
        }

        Term tm;
        tm.e = Cl::now() + chrono::milliseconds((long)(sec * 1000));
        s.connect_terminator(&tm);
        int r = s.solve();
        s.disconnect_terminator();
        double dt = el(t0);
        if (r == 10) {
            vector<int> sol = c;
            for (int i = 0; i < mS; ++i)
                for (int k = 0; k < C; ++k)
                    if (!forbid[i][k] && s.val(Q(i, k)) > 0) { sol[S[i]] = k; break; }
            // Verify 0 violations
            long bad = 0;
            for (int x = 1; x <= n; ++x)
                for (int y = x; x + y <= n; ++y)
                    if (sol[x] == sol[y] && sol[x] == sol[x + y]) bad++;
            if (bad != 0) return {0, dt, ""};
            string z; z.reserve(n);
            for (int x = 1; x <= n; ++x) z += char('0' + sol[x]);
            return {10, dt, z};
        }
        return {r, dt, ""};
    }
};

int main(int argc, char** argv) {
    if (argc < 10) {
        cerr << "Usage: ball_sat <list_file> <C> <K> <mode> <sec> <rounds> <walk_steps> <seed> <sol_dir>\n";
        return 1;
    }
    string list_file = argv[1];
    int C = stoi(argv[2]);
    int K = stoi(argv[3]);
    int mode = stoi(argv[4]);
    double sec = stod(argv[5]);
    int rounds = stoi(argv[6]);
    int walk_steps = stoi(argv[7]);
    int seed = stoi(argv[8]);
    string sol_dir = argv[9];

    vector<string> files;
    ifstream fl(list_file);
    string line;
    while (getline(fl, line)) {
        if (!line.empty()) files.push_back(line);
    }

    mt19937_64 rng(seed * 1000003ULL + K * 97 + mode * 13);
    int n_sat = 0, n_unsat = 0, n_to = 0, n_walk_win = 0, tot_trials = 0;

    for (size_t fi = 0; fi < files.size(); ++fi) {
        string fp = files[fi];
        ifstream fin(fp);
        string w;
        fin >> w;
        if (w.empty()) continue;
        string bn = fp;
        auto sl = bn.rfind('/');
        if (sl != string::npos) bn = bn.substr(sl + 1);

        State st;
        st.init(w, C);
        bool solved = false;
        for (int rd = 0; rd < rounds && !solved; ++rd) {
            if (rd > 0) {
                if (st.walk_plateau(walk_steps, rng)) {
                    n_walk_win++;
                    string z; for (int x = 1; x <= st.n; ++x) z += char('0' + st.c[x]);
                    if (sol_dir != "-") save_atomic(sol_dir + "/WIN_walk_" + bn, z);
                    printf("WALK_WIN %s rd=%d n=%d C=%d\n", bn.c_str(), rd, st.n, C);
                    fflush(stdout);
                    solved = true;
                    break;
                }
            }
            auto S = st.select_ball(K, mode, rng);
            auto [code, dt, z] = st.solve_local_sat(S, sec, (int)(rng() % 1000000000 + 1));
            tot_trials++;
            if (code == 10) {
                n_sat++;
                if (sol_dir != "-") save_atomic(sol_dir + "/WIN_sat_K" + to_string(K) + "_m" + to_string(mode) + "_r" + to_string(rd) + "_" + bn, z);
                printf("SAT   %s rd=%d K=%d m=%d dt=%.2fs\n", bn.c_str(), rd, K, mode, dt);
                fflush(stdout);
                solved = true;
            } else if (code == 20) {
                n_unsat++;
            } else {
                n_to++;
            }
        }
    }
    printf("TOTAL files=%zu trials=%d SAT=%d WALK_WIN=%d UNSAT=%d TIMEOUT=%d (K=%d mode=%d sec=%.1f)\n",
           files.size(), tot_trials, n_sat, n_walk_win, n_unsat, n_to, K, mode, sec);
    fflush(stdout);
    return 0;
}
