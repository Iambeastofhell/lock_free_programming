// Week 4: mixed-workload benchmarks.
//
// Compares three designs on random transaction streams:
//   A) HybridStore (this project: buffered + sorted array, CPU build)
//   B) Lock-free skip list alone (CPU-only baseline)
//   C) Coarse-lock ordered set (std::set + one mutex, one baseline)
// Workloads: 90% search / 10% update, and 50% / 50%.
// Also sweeps T_flush to show flush-cost tuning.

#include <algorithm>
#include <cstdio>
#include <functional>
#include <mutex>
#include <numeric>
#include <random>
#include <set>
#include <vector>

#include "BufferedStore.hpp"
#include "SkipList_LockFree.hpp"

// ---- baseline C: coarse-lock ordered set ----
struct CoarseSet {
    std::set<int> s;
    std::mutex m;
    void insertBatch(const std::vector<int>& k) {
        std::lock_guard<std::mutex> l(m);
        for (int x : k) s.insert(x);
    }
    void deleteBatch(const std::vector<int>& k) {
        std::lock_guard<std::mutex> l(m);
        for (int x : k) s.erase(x);
    }
    void searchBatch(const std::vector<int>& q, std::vector<char>& out) {
        std::lock_guard<std::mutex> l(m);
        out.resize(q.size());
        for (size_t i = 0; i < q.size(); i++) out[i] = (char)s.count(q[i]);
    }
};

// ---- baseline B: lock-free skip list alone ----
struct LfSet {
    LockFreeSkipList sl;
    int nt = 4;
    void build(const std::vector<int>& v) {
        BufferedStore::parallelFor(v.size(), nt,
            [&](size_t lo, size_t hi) { for (size_t i = lo; i < hi; i++) sl.insert(v[i]); });
    }
    void insertBatch(const std::vector<int>& k) {
        BufferedStore::parallelFor(k.size(), nt,
            [&](size_t lo, size_t hi) { for (size_t i = lo; i < hi; i++) sl.insert(k[i]); });
    }
    void deleteBatch(const std::vector<int>& k) {
        BufferedStore::parallelFor(k.size(), nt,
            [&](size_t lo, size_t hi) { for (size_t i = lo; i < hi; i++) sl.remove(k[i]); });
    }
    void searchBatch(const std::vector<int>& q, std::vector<char>& out) {
        out.resize(q.size());
        BufferedStore::parallelFor(q.size(), nt,
            [&](size_t lo, size_t hi) { for (size_t i = lo; i < hi; i++) out[i] = sl.contains(q[i]); });
    }
};

// Minimal hybrid for the CPU benchmark: sorted main + skip-list buffers
// (same idea as HybridStore.cu; CUDA parts excluded so this file is plain C++).
struct HybridCpu {
    std::vector<int> main_;
    LockFreeSkipList ins, del;
    size_t t_flush;
    size_t buf = 0;
    int nt = 4;
    explicit HybridCpu(std::vector<int> m, size_t tf) : main_(std::move(m)), t_flush(tf) {}
    bool one(int k) {
        if (del.contains(k)) return false;
        if (ins.contains(k)) return true;
        return std::binary_search(main_.begin(), main_.end(), k);
    }
    void searchBatch(const std::vector<int>& q, std::vector<char>& out) {
        out.resize(q.size());
        BufferedStore::parallelFor(q.size(), nt,
            [&](size_t lo, size_t hi) { for (size_t i = lo; i < hi; i++) out[i] = one(q[i]); });
    }
    void insertBatch(const std::vector<int>& k) {
        BufferedStore::parallelFor(k.size(), nt, [&](size_t lo, size_t hi) {
            for (size_t i = lo; i < hi; i++) { del.remove(k[i]); ins.insert(k[i]); }
        });
        buf += k.size();
        if (buf >= t_flush) flush();
    }
    void deleteBatch(const std::vector<int>& k) {
        BufferedStore::parallelFor(k.size(), nt, [&](size_t lo, size_t hi) {
            for (size_t i = lo; i < hi; i++) { ins.remove(k[i]); del.insert(k[i]); }
        });
        buf += k.size();
        if (buf >= t_flush) flush();
    }
    void flush() {
        auto vi = ins.toVector(), vd = del.toVector();
        std::sort(vi.begin(), vi.end());
        vi.erase(std::unique(vi.begin(), vi.end()), vi.end());
        std::sort(vd.begin(), vd.end());
        vd.erase(std::unique(vd.begin(), vd.end()), vd.end());
        std::vector<int> tmp;
        tmp.reserve(main_.size() + vi.size());
        std::set_union(main_.begin(), main_.end(), vi.begin(), vi.end(), std::back_inserter(tmp));
        std::vector<int> res;
        res.reserve(tmp.size());
        std::set_difference(tmp.begin(), tmp.end(), vd.begin(), vd.end(), std::back_inserter(res));
        main_.swap(res);
        for (int x : vi) ins.remove(x);
        for (int x : vd) del.remove(x);
        buf = 0;
    }
};

struct Workload {
    std::string name;
    double pSearch; // fraction of transactions that are searches
};

static double runMixed(const Workload& w, int seed, const std::string& which, size_t tFlush) {
    const int N = 100000;
    std::vector<int> main_(N);
    std::iota(main_.begin(), main_.end(), 0);

    HybridCpu hyb(main_, tFlush);
    LfSet lf;
    lf.build(main_);
    CoarseSet cs;
    cs.s = std::set<int>(main_.begin(), main_.end());

    std::mt19937 rng(seed);
    std::uniform_int_distribution<int> keys(-N / 2, 2 * N);
    std::uniform_real_distribution<double> pick(0, 1);

    // Pre-generate the transaction stream so every design runs the same work.
    struct Txn { bool isSearch, isInsert; std::vector<int> k; };
    std::vector<Txn> stream;
    for (int i = 0; i < 40; i++) {
        Txn t;
        double p = pick(rng);
        t.k.resize(2000);
        for (auto& x : t.k) x = keys(rng);
        if (p < w.pSearch) { t.isSearch = true; }
        else { t.isSearch = false; t.isInsert = (p < w.pSearch + (1 - w.pSearch) / 2); }
        stream.push_back(std::move(t));
    }

    auto t0 = std::chrono::high_resolution_clock::now();
    std::vector<char> out;
    for (auto& t : stream) {
        if (t.isSearch) {
            if (which == "hybrid") hyb.searchBatch(t.k, out);
            else if (which == "lockfree") lf.searchBatch(t.k, out);
            else cs.searchBatch(t.k, out);
        } else if (t.isInsert) {
            if (which == "hybrid") hyb.insertBatch(t.k);
            else if (which == "lockfree") lf.insertBatch(t.k);
            else cs.insertBatch(t.k);
        } else {
            if (which == "hybrid") hyb.deleteBatch(t.k);
            else if (which == "lockfree") lf.deleteBatch(t.k);
            else cs.deleteBatch(t.k);
        }
    }
    if (which == "hybrid") hyb.flush();
    return std::chrono::duration<double, std::milli>(
               std::chrono::high_resolution_clock::now() - t0).count();
}

int main(int argc, char** argv) {
    bool csv = argc > 1 && std::string(argv[1]) == "--csv";
    std::vector<Workload> workloads = {{"90% search / 10% update", 0.9},
                                       {"50% search / 50% update", 0.5}};
    if (csv) {
        printf("section,workload,design,t_flush,time_ms\n");
        for (auto& w : workloads) {
            for (const char* design : {"hybrid", "lockfree", "coarse"}) {
                double t = runMixed(w, 11, design, 20000);
                printf("workload,%s,%s,20000,%.1f\n",
                       w.name.c_str(), design, t);
            }
        }
        for (size_t tf : {2000, 8000, 20000, 80000}) {
            double t = runMixed(workloads[0], 11, "hybrid", tf);
            printf("flush,90%% search / 10%% update,hybrid,%zu,%.1f\n", tf, t);
        }
        return 0;
    }

    printf("%-28s %12s %12s %12s\n", "workload", "hybrid", "lockfree", "coarse");
    printf("----------------------------------------------------------------\n");
    for (auto& w : workloads) {
        double th = runMixed(w, 11, "hybrid", 20000);
        double tl = runMixed(w, 11, "lockfree", 20000);
        double tc = runMixed(w, 11, "coarse", 20000);
        printf("%-28s %9.1f ms %9.1f ms %9.1f ms\n", w.name.c_str(), th, tl, tc);
    }
    printf("\nT_flush sweep (90/10 workload, hybrid only):\n");
    Workload w = workloads[0];
    for (size_t tf : {2000, 8000, 20000, 80000}) {
        double th = runMixed(w, 11, "hybrid", tf);
        printf("  T_flush=%6zu : %9.1f ms\n", tf, th);
    }
    printf("DONE\n");
    return 0;
}
