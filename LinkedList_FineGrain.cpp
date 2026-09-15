#include <iostream>
#include <vector>
#include <thread>
#include "LinkedList_FineGrain.hpp"

using namespace std;

int main() {
    FineGrainLinkedList list;
    vector<thread> threads;

    for (int i = 0; i < 4; i++) {
        threads.emplace_back([&list, i]() {
            for (int j = 0; j < 1000; j++) list.push(i * 1000 + j);
        });
    }
    for (auto& t : threads) t.join();
    cout << "Finished inserting.\n";
    threads.clear();

    for (int i = 0; i < 4; i++) {
        threads.emplace_back([&list, i]() {
            for (int j = 0; j < 1000; j++) list.contains(i * 1000 + j);
        });
    }
    for (auto& t : threads) t.join();
    cout << "Finished contains operations.\n";
    threads.clear();

    for (int i = 0; i < 4; i++) {
        threads.emplace_back([&list, i]() {
            for (int j = 0; j < 500; j++) list.pop(i * 1000 + j);
        });
    }
    for (auto& t : threads) t.join();
    cout << "Finished popping.\n";

    list.print();
    cout << "\n";

    return 0;
}
