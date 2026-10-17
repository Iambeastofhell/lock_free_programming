// Week 2: CPU buffered store.
//
//   main  : sorted vector<int>  (the "GPU array", mirrored on host)
//   ins   : lock-free skip list of keys added since last flush
//   del   : lock-free skip list of keys deleted since last flush
//
// Search(k): del? miss : ins? hit : binary_search(main).
// Transactions of one type run one at a time; ops inside a transaction
// run in parallel over `nthreads` CPU threads.

#ifndef BUFFERED_STORE_HPP
#define BUFFERED_STORE_HPP

#include <algorithm>
#include <thread>
#include <vector>

#include "SkipList_LockFree.hpp"

class BufferedStore {
public:
    std::vector<int> main_;   // always kept sorted
    LockFreeSkipList ins;     // buffered inserts
    LockFreeSkipList del;     // buffered deletes
    int nthreads = 4;

    explicit BufferedStore(std::vector<int> sortedMain, int nt = 4)
        : main_(std::move(sortedMain)), nthreads(nt) {}

    static void parallelFor(size_t n, int nthreads, const std::function<void(size_t, size_t)>& f) {
        if (n == 0) return;
        std::vector<std::thread> ts;
        size_t chunk = (n + nthreads - 1) / (size_t)nthreads;
        for (int t = 0; t < nthreads; t++) {
            size_t lo = (size_t)t * chunk, hi = std::min(lo + chunk, n);
            if (lo >= hi) break;
            ts.emplace_back([=, &f] { f(lo, hi); });
        }
        for (auto& th : ts) th.join();
    }

    bool searchOne(int k) {
        if (del.contains(k)) return false;
        if (ins.contains(k)) return true;
        return std::binary_search(main_.begin(), main_.end(), k);
    }

    void searchBatch(const std::vector<int>& keys, std::vector<char>& out) {
        out.resize(keys.size());
        // Safe: transactions run one at a time, so no thread mutates the
        // buffers during a search batch.
        parallelFor(keys.size(), nthreads, [&](size_t lo, size_t hi) {
            for (size_t i = lo; i < hi; i++) out[i] = searchOne(keys[i]);
        });
    }

    void insertBatch(const std::vector<int>& keys) {
        parallelFor(keys.size(), nthreads, [&](size_t lo, size_t hi) {
            for (size_t i = lo; i < hi; i++) {
                del.remove(keys[i]);   // cancel a pending delete
                ins.insert(keys[i]);
            }
        });
    }

    void deleteBatch(const std::vector<int>& keys) {
        parallelFor(keys.size(), nthreads, [&](size_t lo, size_t hi) {
            for (size_t i = lo; i < hi; i++) {
                ins.remove(keys[i]);   // cancel a pending insert
                del.insert(keys[i]);
            }
        });
    }
};

#endif
