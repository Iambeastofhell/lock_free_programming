// Week 2 test: bulk insert/delete/search on BufferedStore, verified vs std::set.
#include <algorithm>
#include <cstdio>
#include <numeric>
#include <random>
#include <set>
#include <functional>

#include "BufferedStore.hpp"

int main() {
    const int N = 200000;
    std::vector<int> main_(N);
    std::iota(main_.begin(), main_.end(), 0);

    BufferedStore store(main_, 4);
    std::set<int> ref(main_.begin(), main_.end());

    std::mt19937 rng(7);
    std::uniform_int_distribution<int> dist(-N / 2, 2 * N);

    for (int round = 0; round < 20; round++) {
        // random insert batch + random delete batch
        std::vector<int> bi(2000), bd(2000);
        for (auto& x : bi) x = dist(rng);
        for (auto& x : bd) x = dist(rng);
        store.insertBatch(bi);
        for (int x : bi) ref.insert(x);
        store.deleteBatch(bd);
        for (int x : bd) ref.erase(x);

        // random search batch
        std::vector<int> q(5000);
        for (auto& x : q) x = dist(rng);
        std::vector<char> got;
        store.searchBatch(q, got);
        int bad = 0;
        for (size_t i = 0; i < q.size(); i++)
            bad += (got[i] != (char)ref.count(q[i]));
        if (bad) {
            printf("round %d: FAIL (%d mismatches)\n", round, bad);
            return 1;
        }
    }
    printf("BufferedStore: 20 rounds of insert/delete/search batches all match std::set. OK\n");
    return 0;
}
