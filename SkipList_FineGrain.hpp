#ifndef SKIPLIST_FINEGRAIN_HPP
#define SKIPLIST_FINEGRAIN_HPP

#include <iostream>
#include <vector>
#include <mutex>
#include <atomic>
#include <random>
#include <algorithm>
#include <climits>

/*
    Fine-grained skip list.

    contains(): hand-over-hand locking along the single forward
    path actually walked (same idea as the fine-grain linked list).

    insert()/remove(): lock-free search for candidate predecessors,
    then lock only the distinct predecessor nodes involved, validate
    they are unchanged, and retry on conflict (optimistic locking).
*/

namespace fgsl {

using namespace std;

class Node {
public:
    int value;
    vector<Node*> next;
    mutex mtx;
    atomic<bool> marked;

    Node(int value, int level) : value(value), next(level + 1, nullptr), marked(false) {}
};

class SkipList {
private:
    static const int MAX_LEVEL = 6;

    Node* head;
    atomic<int> level;
    mutex retireMtx;
    vector<Node*> retired;

    int randomLevel() {
        thread_local mt19937 gen(random_device{}());
        thread_local uniform_int_distribution<int> coin(0, 1);
        int lvl = 0;
        while (coin(gen) && lvl < MAX_LEVEL) lvl++;
        return lvl;
    }

    void findPreds(int value, vector<Node*>& preds, vector<Node*>& succs) {
        Node* node = head;
        int top = level.load();
        for (int i = top; i >= 0; i--) {
            while (node->next[i] && node->next[i]->value < value) node = node->next[i];
            preds[i] = node;
            succs[i] = node->next[i];
        }
    }

    void raiseLevel(int lvl) {
        int cur = level.load();
        while (lvl > cur && !level.compare_exchange_weak(cur, lvl)) {}
    }

    // contains()/findPreds() walk next-pointers without holding a lock, so a
    // removed node can't be freed immediately (a reader could be mid-dereference).
    // Instead it is unlinked and parked here, reclaimed when the list is destroyed.
    void retire(Node* node) {
        lock_guard<mutex> lock(retireMtx);
        retired.push_back(node);
    }

public:
    SkipList() : level(0) {
        head = new Node(INT_MIN, MAX_LEVEL);
    }

    ~SkipList() {
        Node* node = head;
        while (node) { Node* next = node->next[0]; delete node; node = next; }
        for (auto* n : retired) delete n;
    }

    void push(int value) { insert(value); }
    int pop(int value) { return remove(value) ? value : -1; }

    void insert(int value) {
        while (true) {
            vector<Node*> preds(MAX_LEVEL + 1, head), succs(MAX_LEVEL + 1, nullptr);
            findPreds(value, preds, succs);

            if (succs[0] && succs[0]->value == value && !succs[0]->marked.load()) return;

            int lvl = randomLevel();
            vector<Node*> locked;
            bool valid = true;

            for (int i = 0; i <= lvl && valid; i++) {
                Node* pred = preds[i];
                if (find(locked.begin(), locked.end(), pred) == locked.end()) {
                    pred->mtx.lock();
                    locked.push_back(pred);
                }
                valid = !pred->marked.load() && pred->next[i] == succs[i];
            }

            if (!valid) {
                for (auto* n : locked) n->mtx.unlock();
                continue;
            }

            raiseLevel(lvl);

            Node* newNode = new Node(value, lvl);
            for (int i = 0; i <= lvl; i++) newNode->next[i] = succs[i];
            for (int i = 0; i <= lvl; i++) preds[i]->next[i] = newNode;

            for (auto* n : locked) n->mtx.unlock();
            return;
        }
    }

    bool remove(int value) {
        while (true) {
            vector<Node*> preds(MAX_LEVEL + 1, head), succs(MAX_LEVEL + 1, nullptr);
            findPreds(value, preds, succs);

            Node* target = succs[0];
            if (!target || target->value != value || target->marked.load()) return false;

            int topLevel = (int)target->next.size() - 1;

            target->mtx.lock();
            if (target->marked.load()) {
                target->mtx.unlock();
                return false;
            }
            target->marked.store(true);
            target->mtx.unlock();

            vector<Node*> locked;
            bool valid = true;

            for (int i = 0; i <= topLevel && valid; i++) {
                Node* pred = preds[i];
                if (find(locked.begin(), locked.end(), pred) == locked.end()) {
                    pred->mtx.lock();
                    locked.push_back(pred);
                }
                valid = !pred->marked.load() && pred->next[i] == target;
            }

            if (!valid) {
                for (auto* n : locked) n->mtx.unlock();
                target->marked.store(false);
                continue;
            }

            for (int i = 0; i <= topLevel; i++) preds[i]->next[i] = target->next[i];

            for (auto* n : locked) n->mtx.unlock();
            retire(target);
            return true;
        }
    }

    bool contains(int value) {
        Node* node = head;
        int top = level.load();
        for (int i = top; i >= 0; i--) {
            while (node->next[i] && node->next[i]->value < value) node = node->next[i];
        }
        node = node->next[0];
        return node && node->value == value && !node->marked.load();
    }

    void print() {
        Node* node = head->next[0];
        if (node == nullptr) { cout << "Empty list\n"; return; }
        while (node) { cout << node->value << ' '; node = node->next[0]; }
    }
};

} // namespace fgsl

using FineGrainSkipList = fgsl::SkipList;

#endif
