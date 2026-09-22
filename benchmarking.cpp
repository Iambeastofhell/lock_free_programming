#include <iostream>
#include <vector>
#include <thread>
#include <random>
#include <chrono>
#include <iomanip>
#include "LinkedList_lock.hpp"
#include "LinkedList_FineGrain.hpp"
#include "SkipList_lock.hpp"
#include "SkipList_FineGrain.hpp"
#include "LinkedList_LockFree.hpp"
#include "SkipList_LockFree.hpp"

using namespace std;
using namespace chrono;

const int OPERATIONS = 100000;

template<typename List>
void worker(List& list, int seed) {
    mt19937 gen(seed);
    uniform_int_distribution<int> value_dist(1, 1000);
    uniform_int_distribution<int> operation_dist(0, 2);

    for (int i = 0; i < OPERATIONS; i++) {
        int value = value_dist(gen);
        int operation = operation_dist(gen);

        if (operation == 0) list.contains(value);
        else if (operation == 1) list.push(value);
        else list.pop(value);
    }
}

template<typename List>
double runBenchmark(const string& name, int numThreads) {
    List list;
    for (int i = 0; i < 1000; i++) list.push(i);

    vector<thread> threads;
    auto start = high_resolution_clock::now();

    for (int i = 0; i < numThreads; i++) threads.emplace_back(worker<List>, ref(list), i + 1);
    for (auto& t : threads) t.join();

    auto end = high_resolution_clock::now();
    auto duration = duration_cast<milliseconds>(end - start).count();
    long long totalOperations = 1LL * numThreads * OPERATIONS;
    double throughput = duration > 0 ? (double)totalOperations / duration * 1000.0 : 0.0;

    cout << left << setw(22) << name << setw(10) << numThreads
         << setw(12) << duration << setw(15) << (long long)throughput << '\n' << flush;

    return throughput;
}

int main() {
    vector<int> threadCounts = {1, 4};

    cout << "Linked List / Skip List Lock Comparison\n";
    cout << "========================================\n";
    cout << left << setw(22) << "Structure" << setw(10) << "Threads"
         << setw(12) << "Time(ms)" << setw(15) << "Ops/sec" << '\n';
    cout << string(59, '-') << '\n';

    for (int t : threadCounts) {
        runBenchmark<CoarseLinkedList>("LinkedList Coarse", t);
        runBenchmark<FineGrainLinkedList>("LinkedList Fine", t);
        runBenchmark<CoarseSkipList>("SkipList Coarse", t);
        runBenchmark<FineGrainSkipList>("SkipList Fine", t);
        runBenchmark<LockFreeLinkedList>("LinkedList LockFree", t);
        runBenchmark<LockFreeSkipList>("SkipList LockFree", t);
        cout << string(59, '-') << '\n';
    }

    return 0;
}
