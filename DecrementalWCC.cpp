// Decremental Weakly Connected Components (WCC) using lock-free skip lists.
//
// Graph: every vertex u has a lock-free skip list adj[u] holding its neighbours.
// Edges are treated as undirected (weak connectivity ignores direction),
// so edge (u,v) is stored as v in adj[u] AND u in adj[v].
//
// Decremental = edges are only ever DELETED. We keep component labels and,
// after each batch of deletions, re-check ONLY the components that lost an edge.

#include <iostream>
#include <iomanip>
#include <vector>
#include <thread>
#include <atomic>
#include <chrono>
#include <random>
#include <set>
#include <map>
#include <algorithm>
#include <memory>
#include <queue>
#include <numeric>
#include "SkipList_LockFree.hpp"

using namespace std;
using Clock = chrono::steady_clock;

class DecrementalWCC {
private:
    int n;
    vector<unique_ptr<LockFreeSkipList>> adj;  // neighbour set per vertex
    vector<int> comp;                          // component label of each vertex
    vector<atomic<int>> dirty;                 // dirty[label] = 1 if that component lost an edge
    int numComps = 0;

    // BFS from s, give every reached vertex label lab. Only call when no updates run.
    void bfsLabel(int s, int lab, vector<char>& seen) {
        queue<int> q;
        q.push(s);
        seen[s] = 1;
        while (!q.empty()) {
            int x = q.front();
            q.pop();
            comp[x] = lab;
            for (int y : adj[x]->toVector()) {
                if (!seen[y]) {
                    seen[y] = 1;
                    q.push(y);
                }
            }
        }
    }

public:
    DecrementalWCC(int n) : n(n), comp(n, -1), dirty(n) {
        for (int i = 0; i < n; i++) {
            adj.emplace_back(new LockFreeSkipList());
            dirty[i].store(0);
        }
    }

    // Thread-safe: uses lock-free skip list inserts.
    void addEdge(int u, int v) {
        if (u == v) return;
        adj[u]->insert(v);
        adj[v]->insert(u);
    }

    // Full BFS over the whole graph (used once, after building).
    void buildComponents() {
        vector<char> seen(n, 0);
        numComps = 0;
        for (int s = 0; s < n; s++)
            if (!seen[s]) bfsLabel(s, numComps++, seen);
    }

    // Thread-safe: lock-free skip list removes. Marks the component as dirty.
    bool removeEdge(int u, int v) {
        if (u == v) return false;
        bool a = adj[u]->remove(v);
        bool b = adj[v]->remove(u);
        if (a || b) dirty[comp[u]].store(1);  // comp[] is not modified during deletions
        return a || b;
    }

    // Call after a batch of deletions (no threads running).
    // Only vertices in dirty components are re-explored; others keep their label.
    void update() {
        vector<vector<int>> members(n);  // vertices of each dirty component (by old label)
        for (int v = 0; v < n; v++)
            if (dirty[comp[v]].load()) members[comp[v]].push_back(v);

        vector<char> seen(n, 0);
        for (int L = 0; L < n; L++) {
            if (members[L].empty()) continue;
            bool first = true;
            for (int v : members[L]) {
                if (seen[v]) continue;
                // first piece keeps the old label, other pieces get new labels
                int lab = first ? L : numComps++;
                first = false;
                bfsLabel(v, lab, seen);
            }
            dirty[L].store(0);
        }
    }

    bool connected(int u, int v) const { return comp[u] == comp[v]; }
    int count() const { return numComps; }
    int label(int v) const { return comp[v]; }
};

// ---------- simple union-find, only used to CHECK our answer ----------
struct DSU {
    vector<int> p;
    DSU(int n) : p(n) { iota(p.begin(), p.end(), 0); }
    int find(int x) {
        while (p[x] != x) x = p[x] = p[p[x]];
        return x;
    }
    void unite(int a, int b) { p[find(a)] = find(b); }
};

// Same number of components AND the same partition of vertices.
bool verify(DecrementalWCC& g, int n, const vector<pair<int, int>>& alive) {
    DSU d(n);
    for (auto& e : alive) d.unite(e.first, e.second);

    int roots = 0;
    for (int v = 0; v < n; v++)
        if (d.find(v) == v) roots++;
    if (roots != g.count()) return false;

    map<int, int> a2b, b2a;
    for (int v = 0; v < n; v++) {
        int a = g.label(v), b = d.find(v);
        if (a2b.count(a) && a2b[a] != b) return false;
        if (b2a.count(b) && b2a[b] != a) return false;
        a2b[a] = b;
        b2a[b] = a;
    }
    return true;
}

int main() {
    const int N = 2000;       // vertices
    const int M = 2400;       // edges (sparse, so deleting them splits components)
    const int THREADS = 4;
    const int ROUNDS = 6;     // deletion batches

    // 1. random unique undirected edges (fixed seed => repeatable output)
    mt19937 rng(42);
    set<pair<int, int>> uniq;
    while ((int)uniq.size() < M) {
        int u = rng() % N, v = rng() % N;
        if (u == v) continue;
        uniq.insert({min(u, v), max(u, v)});
    }
    vector<pair<int, int>> edges(uniq.begin(), uniq.end());
    shuffle(edges.begin(), edges.end(), rng);

    DecrementalWCC g(N);

    // 2. build graph concurrently
    auto t0 = Clock::now();
    {
        vector<thread> ts;
        for (int t = 0; t < THREADS; t++)
            ts.emplace_back([&, t]() {
                for (int i = t; i < M; i += THREADS) g.addEdge(edges[i].first, edges[i].second);
            });
        for (auto& th : ts) th.join();
    }
    auto t1 = Clock::now();
    g.buildComponents();
    cout << "Vertices: " << N << "  Edges: " << M << "  Threads: " << THREADS << "\n";
    cout << "Build time: " << chrono::duration_cast<chrono::milliseconds>(t1 - t0).count() << " ms\n";
    cout << "Initial components: " << g.count() << "\n\n";

    bool ok = verify(g, N, edges);
    cout << "Initial check: " << (ok ? "OK" : "FAIL") << "\n\n";

    cout << left << setw(8) << "Round" << setw(12) << "Deleted" << setw(12) << "EdgesLeft"
         << setw(12) << "Components" << setw(12) << "Time(us)" << "Check\n";
    cout << "------------------------------------------------------------\n";

    // 3. delete edges in batches (concurrent), then update components
    for (int r = 0; r < ROUNDS; r++) {
        int lo = r * M / ROUNDS, hi = (r + 1) * M / ROUNDS;

        vector<thread> ts;
        for (int t = 0; t < THREADS; t++)
            ts.emplace_back([&, t]() {
                for (int i = lo + t; i < hi; i += THREADS) g.removeEdge(edges[i].first, edges[i].second);
            });
        for (auto& th : ts) th.join();

        auto s = Clock::now();
        g.update();
        auto e = Clock::now();

        vector<pair<int, int>> alive(edges.begin() + hi, edges.end());
        bool good = verify(g, N, alive);
        ok = ok && good;

        cout << left << setw(8) << (r + 1) << setw(12) << (hi - lo) << setw(12) << alive.size()
             << setw(12) << g.count()
             << setw(12) << chrono::duration_cast<chrono::microseconds>(e - s).count()
             << (good ? "OK" : "FAIL") << "\n";
    }

    cout << "\nOverall: " << (ok ? "ALL CHECKS PASSED" : "SOMETHING FAILED") << "\n";
    return ok ? 0 : 1;
}
