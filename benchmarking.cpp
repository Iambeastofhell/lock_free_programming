#include <bits/stdc++.h>
#include <thread>
#include <chrono>

//Currently for FineGrain version.
#include "LinkedList_lock.hpp"

// #include "LinkedList_FineGrain.hpp"

using namespace std;
using namespace chrono;

const int OPERATIONS = 100000;

void worker(LinkedList& list, int seed) {
    mt19937 gen(seed);
    uniform_int_distribution<int> value_dist(1, 1000);
    uniform_int_distribution<int> operation_dist(0, 2);

    for (int i = 0; i < OPERATIONS; i++) {
        int value = value_dist(gen);
        int operation = operation_dist(gen);

        if (operation == 0) {
            list.contains(value);
        }
        else if (operation == 1) {
            list.push(value);
        }
        else {
            list.pop(value);
        }
    }
}

void benchmark(int numThreads) {

    LinkedList list;

    // Initial data
    for (int i = 0; i < 1000; i++) {
        list.push(i);
    }

    vector<thread> threads;

    auto start = high_resolution_clock::now();

    for (int i = 0; i < numThreads; i++) {
        threads.emplace_back(worker, ref(list), i + 1);
    }

    for (auto& t : threads) {
        t.join();
    }

    auto end = high_resolution_clock::now();

    auto duration =
        duration_cast<milliseconds>(end - start).count();

    long long totalOperations =
        1LL * numThreads * OPERATIONS;

    double throughput =
        (double)totalOperations / duration * 1000.0;

    cout << "Threads      : " << numThreads << '\n';
    cout << "Operations   : " << totalOperations << '\n';
    cout << "Time         : " << duration << " ms\n";
    cout << "Throughput   : " << throughput
         << " ops/sec\n";

    cout << "-----------------------------\n";
}

int main() {

    cout << "Fine-Grained Linked List Benchmark\n";
    cout << "===================================\n";

    benchmark(1);
    benchmark(4);
    // benchmark(8);

    return 0;
}
