#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <map>
#include <algorithm>
#include <chrono>
#include <string>
#include <iomanip>
#include <cmath>
#include <cctype>
#include <new>
#include <filesystem>
using namespace std;
using ll = long long;
namespace fs = std::filesystem;

static const double MEM_LIMIT_BYTES = 1.5e9;  // au-dela : MEMOUT sans allouer

// ---------- Interface commune (values, weights, W) ----------
struct Instance {
    string id;
    vector<ll> values, weights;
    ll W = 0;
    bool hasOpt = false;
    ll opt = 0;
};

struct Result {
    ll value = 0;
    vector<int> items;  // indices (0-indexes) des objets choisis
};

// ---------- Lecture CSV ----------
string trim(string s) {
    if (s.size() >= 3 && (unsigned char)s[0] == 0xEF && (unsigned char)s[1] == 0xBB && (unsigned char)s[2] == 0xBF)
        s = s.substr(3);  // BOM
    size_t a = 0, b = s.size();
    while (a < b && (isspace((unsigned char)s[a]) || s[a] == '"')) a++;
    while (b > a && (isspace((unsigned char)s[b - 1]) || s[b - 1] == '"')) b--;
    return s.substr(a, b - a);
}
string lower(string s) { for (auto& c : s) c = (char)tolower((unsigned char)c); return s; }

struct Csv {
    vector<string> header;
    vector<vector<string>> rows;
};

bool readCsv(const fs::path& p, Csv& csv) {
    ifstream in(p);
    if (!in) return false;
    string line;
    char delim = ',';
    bool first = true;
    while (getline(in, line)) {
        if (trim(line).empty()) continue;
        if (first) {
            size_t c = count(line.begin(), line.end(), ',');
            size_t s = count(line.begin(), line.end(), ';');
            delim = (s > c) ? ';' : ',';
        }
        vector<string> cells;
        string cell;
        stringstream ss(line);
        while (getline(ss, cell, delim)) cells.push_back(trim(cell));
        if (first) { csv.header = cells; first = false; }
        else csv.rows.push_back(cells);
    }
    return !csv.header.empty();
}

// premier index dont l'en-tete (minuscule) contient l'un des mots-cles, sinon -1
int findCol(const vector<string>& h, const vector<string>& keys, const vector<string>& exact = {}) {
    for (size_t i = 0; i < h.size(); i++) {
        string x = lower(h[i]);
        for (auto& e : exact) if (x == e) return (int)i;
    }
    for (size_t i = 0; i < h.size(); i++) {
        string x = lower(h[i]);
        for (auto& k : keys) if (x.find(k) != string::npos) return (int)i;
    }
    return -1;
}

ll toLL(const string& s) {
    if (s.find('.') != string::npos) return llround(stod(s));
    return stoll(s);
}

// Charge toutes les instances d'un dossier. Retourne false et remplit err en cas de probleme.
bool loadDataset(const fs::path& dir, vector<Instance>& out, string& err) {
    fs::path fi, ft;
    for (auto& e : fs::directory_iterator(dir)) {
        string n = lower(e.path().filename().string());
        if (n.rfind("instances", 0) == 0) fi = e.path();
        else if (n.rfind("items", 0) == 0) ft = e.path();
    }
    if (fi.empty() || ft.empty()) { err = "fichiers instances_*.csv / items_*.csv introuvables"; return false; }
    Csv ci, ct;
    if (!readCsv(fi, ci) || !readCsv(ft, ct)) { err = "lecture CSV impossible"; return false; }

    int iId = findCol(ci.header, {"inst"}, {"id"});
    int iCap = findCol(ci.header, {"capac", "cap"}, {"w", "c"});
    int iOpt = findCol(ci.header, {"opt", "best", "ref", "sol"});
    int tId = findCol(ct.header, {"inst"});
    int tW = findCol(ct.header, {"weight", "poids", "wt"}, {"w"});
    int tV = findCol(ct.header, {"value", "profit", "valeur", "price"}, {"v", "p"});
    if (iCap < 0 || tW < 0 || tV < 0) {
        err = "colonnes capacite/poids/valeur non reconnues";
        return false;
    }

    map<string, size_t> index;  // id -> position dans out
    for (size_t r = 0; r < ci.rows.size(); r++) {
        auto& row = ci.rows[r];
        if ((int)row.size() <= iCap) continue;
        Instance inst;
        inst.id = (iId >= 0 && (int)row.size() > iId) ? row[iId] : to_string(r);
        inst.W = toLL(row[iCap]);
        if (iOpt >= 0 && (int)row.size() > iOpt && !row[iOpt].empty()) {
            try { inst.opt = toLL(row[iOpt]); inst.hasOpt = true; } catch (...) {}
        }
        index[inst.id] = out.size();
        out.push_back(inst);
    }
    if (out.empty()) { err = "aucune instance dans instances_*.csv"; return false; }

    for (auto& row : ct.rows) {
        if ((int)row.size() <= max(tW, tV)) continue;
        size_t pos = 0;
        if (tId >= 0 && (int)row.size() > tId) {
            auto it = index.find(row[tId]);
            if (it == index.end()) continue;
            pos = it->second;
        } else if (out.size() > 1) {
            err = "items sans colonne d'instance alors qu'il y a plusieurs instances";
            return false;
        }
        out[pos].values.push_back(toLL(row[tV]));
        out[pos].weights.push_back(toLL(row[tW]));
    }
    return true;
}

// ---------- Top-Down (memoisation) ----------
// f(i, w) = valeur max avec les objets i..n-1 et capacite restante w
// f(n, w) = 0 ; f(i, 0) = 0
// f(i, w) = max( f(i+1, w), v_i + f(i+1, w - w_i) )  si w_i <= w
static const Instance* G;
static vector<vector<ll>> memo;

// Limite de temps : verifiee tous les ~1 million d'appels recursifs
struct TimeoutEx {};
static chrono::steady_clock::time_point deadline;
static unsigned long long calls = 0;

ll topDownRec(int i, ll w) {
    if (i == (int)G->values.size() || w == 0) return 0;
    if ((++calls & 0xFFFFF) == 0 && chrono::steady_clock::now() > deadline) throw TimeoutEx();
    ll& res = memo[i][w];
    if (res != -1) return res;
    res = topDownRec(i + 1, w);                       // exclure i
    if (G->weights[i] <= w)                           // inclure i
        res = max(res, G->values[i] + topDownRec(i + 1, w - G->weights[i]));
    return res;
}

Result knapsackTopDown(const Instance& inst) {
    G = &inst;
    int n = (int)inst.values.size();
    memo.assign(n + 1, vector<ll>(inst.W + 1, -1));
    Result r;
    r.value = topDownRec(0, inst.W);
    // Reconstruction : l'objet i est pris si f(i,w) != f(i+1,w)
    ll w = inst.W;
    for (int i = 0; i < n; i++) {
        if (topDownRec(i, w) != topDownRec(i + 1, w)) {
            r.items.push_back(i);
            w -= inst.weights[i];
        }
    }
    vector<vector<ll>>().swap(memo);
    return r;
}

bool checkSolution(const Instance& inst, const Result& r) {
    ll sv = 0, sw = 0;
    for (int i : r.items) { sv += inst.values[i]; sw += inst.weights[i]; }
    return sv == r.value && sw <= inst.W;
}

// Resume par dossier (une ligne par taille n) : c'est ce fichier qu'on met dans le rapport
struct Agg {
    string dataset;
    size_t n = 0;
    int total = 0, ok = 0, timeout = 0, memout = 0, invalid = 0;
    double wsum = 0, sum = 0, sumsq = 0, mn = 1e300, mx = 0;
};

void writeSummary(const vector<Agg>& aggs) {
    ofstream s("summary_topdown.csv");
    s << "dataset,n,instances_testees,ok,timeout,memout,solutions_invalides,"
         "W_moyen,temps_moyen_ms,ecart_type_ms,temps_min_ms,temps_max_ms\n";
    for (auto& a : aggs) {
        s << a.dataset << "," << a.n << "," << a.total << "," << a.ok << "," << a.timeout << ","
          << a.memout << "," << a.invalid << "," << (a.total ? a.wsum / a.total : 0) << ",";
        if (a.ok > 0) {
            double mean = a.sum / a.ok;
            double var = max(0.0, a.sumsq / a.ok - mean * mean);
            s << mean << "," << sqrt(var) << "," << a.mn << "," << a.mx;
        } else s << ",,,";  // aucune instance resolue : pas de temps (on n'invente rien)
        s << "\n";
    }
}

int main(int argc, char** argv) {
    string root = "datasets";
    int reps = 1;
    int maxInst = 5;       // nombre max d'instances traitees par dossier
    double timeoutSec = 60; // limite de temps par instance (toutes repetitions comprises)
    bool doPeek = false;
    int pos = 0;
    for (int i = 1; i < argc; i++) {
        string a = argv[i];
        if (a == "--peek") doPeek = true;
        else if (pos == 0) { root = a; pos++; }
        else if (pos == 1) { reps = max(1, stoi(a)); pos++; }
        else if (pos == 2) { maxInst = max(1, stoi(a)); pos++; }
        else if (pos == 3) { timeoutSec = max(1.0, stod(a)); pos++; }
    }
    cout << unitbuf;  // affichage immediat dans le terminal
    if (!fs::is_directory(root)) {
        cerr << "Dossier introuvable : " << root << " (lancer depuis le dossier Knapsack-DP)\n";
        return 1;
    }
    vector<fs::path> dirs;
    for (auto& e : fs::directory_iterator(root))
        if (e.is_directory()) dirs.push_back(e.path());
    sort(dirs.begin(), dirs.end());

    if (doPeek) {
        for (auto& d : dirs) {
            cout << "== " << d.filename().string() << "\n";
            for (auto& e : fs::directory_iterator(d)) {
                Csv c;
                if (readCsv(e.path(), c)) {
                    cout << "  " << e.path().filename().string() << " : " << c.rows.size() << " lignes | en-tete :";
                    for (auto& h : c.header) cout << " [" << h << "]";
                    cout << "\n";
                }
            }
        }
        return 0;
    }

    ofstream csv("results_topdown.csv");
    csv << "dataset,instance,n,W,statut,valeur,temps_ms,solution_valide,valeur_reference,egale_reference\n";

    vector<Agg> aggs;
    for (auto& d : dirs) {
        vector<Instance> insts;
        string err;
        if (!loadDataset(d, insts, err)) {
            cout << "[ignore] " << d.filename().string() << " : " << err << "\n";
            continue;
        }
        aggs.push_back(Agg());
        Agg& ag = aggs.back();
        ag.dataset = d.filename().string();
        ag.n = insts[0].values.size();
        int done = 0;
        for (auto& inst : insts) {
            if (done++ >= maxInst) break;
            string name = d.filename().string() + " / instance " + inst.id;
            cout << "\n" << name << "  n=" << inst.values.size() << "  W=" << inst.W << "\n";
            string status = "OK";
            ll value = -1;
            double ms = 0;
            bool valid = false;
            vector<int> items;
            double bytes = (double)(inst.values.size() + 1) * (double)(inst.W + 1) * sizeof(ll);
            if (bytes > MEM_LIMIT_BYTES) status = "MEMOUT";
            else {
                try {
                    deadline = chrono::steady_clock::now() + chrono::milliseconds((long long)(timeoutSec * 1000));
                    double total = 0;
                    Result r;
                    for (int k = 0; k < reps; k++) {
                        auto t0 = chrono::steady_clock::now();
                        r = knapsackTopDown(inst);
                        auto t1 = chrono::steady_clock::now();
                        total += chrono::duration<double, milli>(t1 - t0).count();
                    }
                    value = r.value; ms = total / reps; items = r.items;
                    valid = checkSolution(inst, r);
                } catch (const bad_alloc&) { status = "MEMOUT"; vector<vector<ll>>().swap(memo); }
                catch (const TimeoutEx&) { status = "TIMEOUT"; vector<vector<ll>>().swap(memo); }
            }
            ag.total++;
            ag.wsum += (double)inst.W;
            if (status == "OK") {
                ag.ok++; ag.sum += ms; ag.sumsq += ms * ms;
                ag.mn = min(ag.mn, ms); ag.mx = max(ag.mx, ms);
                if (!valid) ag.invalid++;
            } else if (status == "TIMEOUT") ag.timeout++;
            else ag.memout++;
            if (status == "OK") {
                cout << "  Top-Down : valeur=" << value << "  temps=" << fixed << setprecision(3) << ms
                     << " ms  objets=" << items.size() << "  valide=" << (valid ? "oui" : "NON");
                if (inst.hasOpt) cout << "  reference=" << inst.opt << (inst.opt == value ? " (OK)" : " (DIFFERENT !)");
                cout << "\n";
                if (items.size() <= 25) {
                    cout << "  Objets :";
                    for (int i : items) cout << " " << i;
                    cout << "\n";
                }
            } else cout << "  Top-Down : " << status << "\n";
            csv << d.filename().string() << "," << inst.id << "," << inst.values.size() << "," << inst.W << ","
                << status << ",";
            if (status == "OK") {
                csv << value << "," << ms << "," << (valid ? 1 : 0) << ",";
                if (inst.hasOpt) csv << inst.opt << "," << (inst.opt == value ? 1 : 0);
                else csv << ",";
            } else csv << ",,,,";
            csv << "\n";
            csv.flush();
        }
        writeSummary(aggs);  // reecrit apres chaque dossier : utilisable meme si on fait Ctrl+C
    }
    cout << "\nTermine. Detail : results_topdown.csv | Resume pour le rapport : summary_topdown.csv\n";
    return 0;
}

