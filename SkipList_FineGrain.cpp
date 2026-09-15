#include <iostream>
#include <vector>
#include <thread>
#include "SkipList_FineGrain.hpp"

using namespace std;

int main() {
    FineGrainSkipList sl;
    vector<thread> threads;

    for (int i = 0; i < 4; i++) {
        threads.emplace_back([&sl, i]() {
            for (int j = 0; j < 1000; j++) sl.insert(i * 1000 + j);
        });
    }
    for (auto& t : threads) t.join();
    cout << "Finished inserting.\n";
    threads.clear();

    for (int i = 0; i < 4; i++) {
        threads.emplace_back([&sl, i]() {
            for (int j = 0; j < 1000; j++) sl.contains(i * 1000 + j);
        });
    }
    for (auto& t : threads) t.join();
    cout << "Finished contains operations.\n";
    threads.clear();

    for (int i = 0; i < 4; i++) {
        threads.emplace_back([&sl, i]() {
            for (int j = 0; j < 500; j++) sl.remove(i * 1000 + j);
        });
    }
    for (auto& t : threads) t.join();
    cout << "Finished removing.\n";

    sl.print();
    cout << "\n";

    return 0;
}
