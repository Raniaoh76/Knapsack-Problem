// Executeur de benchmarks : repetitions, moyennes, timeouts, pic memoire, sortie CSV.
// Compilation : g++ -std=c++14 -O2 benchmark.cpp -o benchmark
// Usage       : ./benchmark exh|dp|greedy <dossier_donnees> <n> > res.csv
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <deque>
#include <fstream>
#include <map>
#include <new>
#include <numeric>
#include <sstream>
#include <stack>
#include <string>
#include <vector>
#include <sys/wait.h>
#include <unistd.h>
using ll = long long;
using Clock = std::chrono::steady_clock;

// ---------- Mesure memoire : compteur sur operator new / delete ----------
static size_t cur = 0, peak = 0;
static const size_t LIMIT = 1500000000u;
void* operator new(size_t s) {
    if (cur + s > LIMIT) throw std::bad_alloc();
    size_t* p = (size_t*)std::malloc(s + 16);
    if (!p) throw std::bad_alloc();
    *p = s; cur += s; if (cur > peak) peak = cur;
    return (char*)p + 16;
}
void operator delete(void* q) noexcept {
    if (!q) return;
    size_t* p = (size_t*)((char*)q - 16); cur -= *p; std::free(p);
}
void operator delete(void* q, size_t) noexcept { operator delete(q); }

struct Instance { std::string id, family; int rep = 0; std::vector<int> values, weights; int W = 0; };
struct Result { ll value = 0; std::vector<int> items; };

struct Timeout {};
static Clock::time_point deadline;
static unsigned long long ticks = 0;
static inline void tick() { if ((++ticks & 0xFFFF) == 0 && Clock::now() > deadline) throw Timeout(); }

// ---------- Recherche exhaustive ----------
static void rec(const Instance& in, int i, int w, ll v, std::vector<int>& chosen, Result& best) {
    tick();
    if (i == (int)in.values.size()) { if (v > best.value) { best.value = v; best.items = chosen; } return; }
    if (w + in.weights[i] <= in.W) {
        chosen.push_back(i);
        rec(in, i + 1, w + in.weights[i], v + in.values[i], chosen, best);
        chosen.pop_back();
    }
    rec(in, i + 1, w, v, chosen, best);
}
Result dfsRec(const Instance& in) { Result b; std::vector<int> c; rec(in, 0, 0, 0, c, b); return b; }

struct State { int i, w; ll v; std::vector<int> chosen; };
Result dfsIt(const Instance& in) {
    Result b; std::stack<State> st; st.push(State{0, 0, 0, {}});
    while (!st.empty()) {
        tick();
        State s = std::move(st.top()); st.pop();
        if (s.i == (int)in.values.size()) { if (s.v > b.value) { b.value = s.v; b.items = std::move(s.chosen); } continue; }
        st.push(State{s.i + 1, s.w, s.v, s.chosen});
        if (s.w + in.weights[s.i] <= in.W) {
            std::vector<int> next = s.chosen; next.push_back(s.i);
            st.push(State{s.i + 1, s.w + in.weights[s.i], s.v + in.values[s.i], std::move(next)});
        }
    }
    return b;
}
Result bfs(const Instance& in) {
    Result b; std::deque<State> q; q.push_back(State{0, 0, 0, {}});
    while (!q.empty()) {
        tick();
        State s = std::move(q.front()); q.pop_front();
        if (s.i == (int)in.values.size()) { if (s.v > b.value) { b.value = s.v; b.items = std::move(s.chosen); } continue; }
        if (s.w + in.weights[s.i] <= in.W) {
            std::vector<int> next = s.chosen; next.push_back(s.i);
            q.push_back(State{s.i + 1, s.w + in.weights[s.i], s.v + in.values[s.i], std::move(next)});
        }
        q.push_back(State{s.i + 1, s.w, s.v, s.chosen});
    }
    return b;
}

// ---------- Programmation dynamique ----------
using Table = std::vector<std::vector<ll>>;
static ll topRec(const Instance& in, Table& m, int i, int w) {
    if (i == (int)in.values.size() || w == 0) return 0;
    tick();
    ll& r = m[i][w];
    if (r != -1) return r;
    r = topRec(in, m, i + 1, w);
    if (in.weights[i] <= w) r = std::max(r, in.values[i] + topRec(in, m, i + 1, w - in.weights[i]));
    return r;
}
Result topDown(const Instance& in) {
    int n = in.values.size(); Table m(n + 1, std::vector<ll>(in.W + 1, -1));
    Result r; int w = in.W; r.value = topRec(in, m, 0, w);
    for (int i = 0; i < n; i++)
        if (topRec(in, m, i, w) != topRec(in, m, i + 1, w)) { r.items.push_back(i); w -= in.weights[i]; }
    return r;
}
Result bottomUp(const Instance& in) {
    int n = in.values.size(); Table d(n + 1, std::vector<ll>(in.W + 1, 0));
    for (int i = 1; i <= n; i++) {
        tick();
        for (int w = 0; w <= in.W; w++) {
            d[i][w] = d[i - 1][w];
            if (in.weights[i - 1] <= w) d[i][w] = std::max(d[i][w], in.values[i - 1] + d[i - 1][w - in.weights[i - 1]]);
        }
    }
    Result r; int w = in.W; r.value = d[n][w];
    for (int i = n; i >= 1; i--)
        if (d[i][w] != d[i - 1][w]) { r.items.push_back(i - 1); w -= in.weights[i - 1]; }
    return r;
}

// ---------- Gloutons (sac a dos fractionnaire) ----------
double greedy(const Instance& in, int mode, std::vector<double>& frac) {
    int n = in.values.size(); std::vector<int> o(n); std::iota(o.begin(), o.end(), 0);
    auto ratio = [&](int i) { return in.weights[i] == 0 ? 1e18 : (double)in.values[i] / in.weights[i]; };
    std::sort(o.begin(), o.end(), [&](int a, int b) {
        if (mode == 0) return in.values[a] > in.values[b];
        if (mode == 1) return in.weights[a] < in.weights[b];
        return ratio(a) > ratio(b);
    });
    frac.assign(n, 0.0); double left = in.W, val = 0;
    for (int i : o) {
        if (left <= 0) break;
        double t = std::min(1.0, left / in.weights[i]);
        frac[i] = t; val += t * in.values[i]; left -= t * in.weights[i];
    }
    return val;
}

static std::vector<std::string> split(std::string l) {
    if (!l.empty() && l.back() == '\r') l.pop_back();
    std::vector<std::string> c; std::stringstream s(l); std::string x;
    while (std::getline(s, x, ',')) c.push_back(x);
    return c;
}
static std::vector<Instance> load(const std::string& root, int n) {
    char tag[16]; std::snprintf(tag, sizeof tag, "n%04d", n);
    std::string dir = root + "/knapsack_" + tag + "/";
    std::ifstream a(dir + "instances_" + tag + ".csv"), b(dir + "items_" + tag + ".csv");
    std::vector<Instance> v; std::map<std::string, size_t> idx; std::string l;
    std::getline(a, l);
    while (std::getline(a, l)) {
        auto c = split(l); Instance in; in.id = c[0]; in.family = c[1];
        in.rep = std::stoi(c[3]); in.W = std::stoi(c[4]); idx[in.id] = v.size(); v.push_back(in);
    }
    std::getline(b, l);
    while (std::getline(b, l)) {
        auto c = split(l); Instance& in = v[idx.at(c[0])];
        in.weights.push_back(std::stoi(c[2])); in.values.push_back(std::stoi(c[3]));
    }
    return v;
}
static bool valid(const Instance& in, const Result& r) {
    ll v = 0, w = 0; for (int i : r.items) { v += in.values[i]; w += in.weights[i]; }
    return v == r.value && w <= in.W;
}

int main(int argc, char** argv) {
    if (argc < 4) return 1;
    std::string mode = argv[1]; int n = std::atoi(argv[3]);
    auto all = load(argv[2], n);
    if (mode == "greedy") {
        for (auto& in : all) {
            double val[3], ms[3], kb[3]; std::vector<double> f[3];
            for (int s = 0; s < 3; s++) {
                size_t base = cur; peak = cur; auto t0 = Clock::now();
                for (int k = 0; k < 5; k++) val[s] = greedy(in, s, f[s]);
                ms[s] = std::chrono::duration<double, std::milli>(Clock::now() - t0).count() / 5;
                kb[s] = (peak - base) / 1024.0;
            }
            for (int s = 0; s < 3; s++)
                std::printf("g%d,%d,%s,%s,%.6f,%.2f,%.4f,%d\n", s + 1, n, in.family.c_str(), in.id.c_str(), ms[s], kb[s], val[s],
                            f[s] == f[2] ? 1 : 0);
        }
        return 0;
    }
    bool exh = mode == "exh";
    typedef Result (*Fn)(const Instance&);
    std::vector<std::pair<std::string, Fn>> algos;
    if (exh) algos = {{"dfs_rec", dfsRec}, {"dfs_it", dfsIt}, {"bfs", bfs}};
    algos.push_back({"dp_bu", bottomUp});
    algos.push_back({"dp_td", topDown});
    for (auto& in : all) {
        if (in.rep > (exh ? 1 : 3)) continue;
        if (argc > 5 && (&in - &all[0]) / 100 / std::atoi(argv[5]) != std::atoi(argv[4])) continue;
        for (auto& al : algos) {
            std::fflush(stdout);
            if (fork() != 0) { wait(nullptr); continue; }  // un processus par mesure
            double total = 0; int done = 0; Result r; std::string status = "ok"; double kb = 0;
            try {
                deadline = Clock::now() + std::chrono::seconds(60);
                for (int k = 0; k < 3; k++) {
                    size_t base = cur; peak = cur; auto t0 = Clock::now();
                    r = al.second(in);
                    double t = std::chrono::duration<double, std::milli>(Clock::now() - t0).count();
                    kb = (peak - base) / 1024.0; total += t; done++;
                    if (t > 1000) break;
                }
                if (!valid(in, r)) status = "invalid";
            } catch (const Timeout&) { status = "timeout"; }
            catch (const std::bad_alloc&) { status = "memout"; }
            std::printf("%s,%d,%s,%s,%.6f,%.2f,%lld,%s\n", al.first.c_str(), n, in.family.c_str(), in.id.c_str(),
                        done ? total / done : 0.0, status == "ok" ? kb : 0.0, status == "ok" ? r.value : -1, status.c_str());
            std::fflush(stdout);
            _exit(0);
        }
    }
}
