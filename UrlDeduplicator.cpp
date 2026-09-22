#include <iostream>
#include <vector>
#include <thread>
#include <string>
#include <atomic>
#include <chrono>
#include <functional>
#include <climits>
#include "SkipList_LockFree.hpp"

using namespace std;

/*
    Concurrent URL / request de-duplicator.

    Several worker threads see overlapping URLs (crawler, CDN origin fetch,
    thumbnail pipeline). Before doing expensive work they:

      1. Skip if the URL is already in `seen` (finished earlier).
      2. Try to insert into `inFlight`. Only the winner performs the fetch.
      3. After the fetch, insert into `seen` and remove from `inFlight`.

    The lock-free skip list is the shared index: O(log n) lookup/insert/remove
    without a process-wide mutex.
*/

int urlKey(const string& url) {
    size_t h = hash<string>{}(url);
    int key = static_cast<int>(h & 0x7fffffff);
    if (key <= 0 || key == INT_MAX) key = 1;
    return key;
}

void fakeFetch(const string& url) {
    (void)url;
    this_thread::sleep_for(chrono::microseconds(80));
}

void worker(int id,
            const vector<string>& jobs,
            LockFreeSkipList& seen,
            LockFreeSkipList& inFlight,
            atomic<int>& fetches,
            atomic<int>& skippedSeen,
            atomic<int>& skippedInFlight) {
    for (const string& url : jobs) {
        int key = urlKey(url);

        if (seen.contains(key)) {
            skippedSeen++;
            continue;
        }

        if (!inFlight.insert(key)) {
            skippedInFlight++;
            continue;
        }

        fakeFetch(url);
        fetches++;
        seen.insert(key);
        inFlight.remove(key);
    }
    (void)id;
}

int main() {
    const vector<string> catalog = {
        "https://cdn.example/img/hero.jpg",
        "https://cdn.example/img/logo.png",
        "https://api.example/users/42",
        "https://api.example/users/7",
        "https://static.example/app.js",
        "https://static.example/app.css",
        "https://media.example/video/intro.mp4",
        "https://docs.example/week5",
        "https://shop.example/sku/1001",
        "https://shop.example/sku/1002"
    };

    const int workers = 4;
    const int jobsPerWorker = 200;

    vector<string> workload;
    workload.reserve(workers * jobsPerWorker);
    for (int i = 0; i < workers * jobsPerWorker; i++) {
        workload.push_back(catalog[i % catalog.size()]);
    }

    LockFreeSkipList seen;
    LockFreeSkipList inFlight;
    atomic<int> fetches{0}, skippedSeen{0}, skippedInFlight{0};

    auto start = chrono::high_resolution_clock::now();
    vector<thread> threads;
    int chunk = jobsPerWorker;
    for (int w = 0; w < workers; w++) {
        vector<string> jobs(workload.begin() + w * chunk,
                            workload.begin() + (w + 1) * chunk);
        threads.emplace_back(worker, w, jobs, ref(seen), ref(inFlight),
                             ref(fetches), ref(skippedSeen), ref(skippedInFlight));
    }
    for (auto& t : threads) t.join();
    auto ms = chrono::duration_cast<chrono::milliseconds>(
                  chrono::high_resolution_clock::now() - start)
                  .count();

    cout << "URL / request de-duplicator (lock-free skip list)\n";
    cout << "Workers:            " << workers << '\n';
    cout << "Jobs submitted:     " << workers * jobsPerWorker << '\n';
    cout << "Unique catalog URLs:" << catalog.size() << '\n';
    cout << "Actual fetches:     " << fetches.load() << '\n';
    cout << "Skipped (already seen):      " << skippedSeen.load() << '\n';
    cout << "Skipped (fetch in flight):   " << skippedInFlight.load() << '\n';
    cout << "Elapsed ms:         " << ms << '\n';
    cout << "Without de-dup we would fetch every job; with the skip list "
         << "only about one fetch per unique URL happens.\n";
    return 0;
}
