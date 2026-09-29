#ifndef SKIPLIST_LOCKFREE_HPP
#define SKIPLIST_LOCKFREE_HPP

#include <iostream>
#include <vector>
#include <atomic>
#include <cstdint>
#include <climits>
#include <mutex>
#include <memory>
#include <random>

/*
    Lock-free skip list.

    Each level is a Harris-style lock-free list. Next pointers store a
    mark bit in the low bit. A node is first marked at every level, then
    physically unlinked with CAS. Search helps complete pending unlinks.
*/

namespace lfsl {

using namespace std;

class Node {
public:
    int value;
    int topLevel;
    unique_ptr<atomic<uintptr_t>[]> next;

    Node(int value, int level) : value(value), topLevel(level), next(new atomic<uintptr_t>[level + 1]) {
        for (int i = 0; i <= level; i++) next[i].store(0);
    }
};

inline Node* ptrOf(uintptr_t v) {
    return reinterpret_cast<Node*>(v & ~uintptr_t(1));
}

inline bool marked(uintptr_t v) {
    return (v & 1) != 0;
}

inline uintptr_t pack(Node* p, bool mark) {
    return reinterpret_cast<uintptr_t>(p) | (mark ? uintptr_t(1) : uintptr_t(0));
}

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

    void retire(Node* node) {
        lock_guard<mutex> lock(retireMtx);
        retired.push_back(node);
    }

    void raiseLevel(int lvl) {
        int cur = level.load();
        while (lvl > cur && !level.compare_exchange_weak(cur, lvl)) {}
    }

    bool find(int value, vector<Node*>& preds, vector<Node*>& succs) {
        while (true) {
            Node* pred = head;
            bool retry = false;

            for (int i = MAX_LEVEL; i >= 0; i--) {
                uintptr_t predNext = pred->next[i].load();
                Node* curr = ptrOf(predNext);

                while (curr != nullptr) {
                    uintptr_t currNext = curr->next[i].load();
                    Node* succ = ptrOf(currNext);

                    if (marked(currNext)) {
                        uintptr_t expected = pack(curr, false);
                        if (!pred->next[i].compare_exchange_strong(expected, pack(succ, false))) {
                            retry = true;
                            break;
                        }
                        curr = succ;
                        continue;
                    }

                    if (curr->value < value) {
                        if (marked(pred->next[i].load())) {
                            retry = true;
                            break;
                        }
                        pred = curr;
                        curr = succ;
                    } else {
                        break;
                    }
                }

                if (retry) break;
                preds[i] = pred;
                succs[i] = curr;
            }

            if (retry) continue;
            return succs[0] && succs[0]->value == value && !marked(succs[0]->next[0].load());
        }
    }

public:
    SkipList() : level(0) {
        head = new Node(INT_MIN, MAX_LEVEL);
        Node* tail = new Node(INT_MAX, MAX_LEVEL);
        for (int i = 0; i <= MAX_LEVEL; i++) {
            head->next[i].store(pack(tail, false));
            tail->next[i].store(pack(nullptr, false));
        }
    }

    ~SkipList() {
        Node* node = head;
        while (node) {
            Node* next = ptrOf(node->next[0].load());
            delete node;
            node = next;
        }
        for (auto* n : retired) delete n;
    }

    void push(int value) { insert(value); }
    int pop(int value) { return remove(value) ? value : -1; }

    // Returns true if this thread inserted the value, false if it was already present.
    bool insert(int value) {
        int lvl = randomLevel();
        Node* newNode = new Node(value, lvl);
        vector<Node*> preds(MAX_LEVEL + 1, nullptr);
        vector<Node*> succs(MAX_LEVEL + 1, nullptr);

        while (true) {
            if (find(value, preds, succs)) {
                delete newNode;
                return false;
            }

            for (int i = 0; i <= lvl; i++) {
                newNode->next[i].store(pack(succs[i], false));
            }

            uintptr_t expected = pack(succs[0], false);
            if (!preds[0]->next[0].compare_exchange_strong(expected, pack(newNode, false))) {
                continue;
            }

            for (int i = 1; i <= lvl; i++) {
                while (true) {
                    if (marked(newNode->next[0].load())) return true;
                    if (ptrOf(preds[i]->next[i].load()) == newNode) break;

                    expected = pack(succs[i], false);
                    if (preds[i]->next[i].compare_exchange_strong(expected, pack(newNode, false))) {
                        break;
                    }
                    find(value, preds, succs);
                    if (succs[i] == newNode) break;
                    newNode->next[i].store(pack(succs[i], false));
                }
            }

            raiseLevel(lvl);
            return true;
        }
    }

    bool remove(int value) {
        vector<Node*> preds(MAX_LEVEL + 1, nullptr);
        vector<Node*> succs(MAX_LEVEL + 1, nullptr);

        if (!find(value, preds, succs)) return false;
        Node* target = succs[0];

        for (int i = target->topLevel; i >= 1; i--) {
            uintptr_t nxt = target->next[i].load();
            while (!marked(nxt)) {
                if (!target->next[i].compare_exchange_strong(nxt, pack(ptrOf(nxt), true))) {
                    nxt = target->next[i].load();
                }
            }
        }

        uintptr_t nxt = target->next[0].load();
        while (!marked(nxt)) {
            if (target->next[0].compare_exchange_strong(nxt, pack(ptrOf(nxt), true))) {
                find(value, preds, succs);
                retire(target);
                return true;
            }
            nxt = target->next[0].load();
        }
        return false;
    }

    bool contains(int value) {
        Node* pred = head;
        for (int i = MAX_LEVEL; i >= 0; i--) {
            Node* curr = ptrOf(pred->next[i].load());
            while (curr && curr->value < value) {
                uintptr_t nxt = curr->next[i].load();
                if (!marked(nxt)) pred = curr;
                curr = ptrOf(nxt);
            }
        }
        Node* node = ptrOf(pred->next[0].load());
        return node && node->value == value && !marked(node->next[0].load());
    }

    void print() {
        Node* node = ptrOf(head->next[0].load());
        if (node == nullptr || node->value == INT_MAX) {
            cout << "Empty list\n";
            return;
        }
        while (node && node->value != INT_MAX) {
            if (!marked(node->next[0].load())) cout << node->value << ' ';
            node = ptrOf(node->next[0].load());
        }
    }
    //This fn is specifically for our decremental wc.
    vector<int> toVector() {
        vector<int> out;
        Node* node = ptrOf(head->next[0].load());
        while (node && node->value != INT_MAX) {
            if (!marked(node->next[0].load())) out.push_back(node->value);
            node = ptrOf(node->next[0].load());
        }
        return out;
    }
};

} // namespace lfsl

using LockFreeSkipList = lfsl::SkipList;

#endif
