#ifndef LINKEDLIST_LOCKFREE_HPP
#define LINKEDLIST_LOCKFREE_HPP

#include <iostream>
#include <atomic>
#include <cstdint>
#include <climits>
#include <mutex>
#include <vector>

/*
    Harris lock-free linked list.

    Next pointers are packed with a mark bit in the low bit:
        unmarked = still in the list
        marked   = logically deleted

    insert/remove/contains use CAS. Physically unlinking a marked
    node is done by find() so later operations help complete deletes.
    Nodes are retired (not immediately freed) so a concurrent reader
    cannot dereference a deleted next pointer.
*/

namespace lfll {

using namespace std;

class Node {
public:
    int value;
    atomic<uintptr_t> next;

    Node(int value) : value(value), next(0) {}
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

class LinkedList {
private:
    Node* head;
    mutex retireMtx;
    vector<Node*> retired;

    void retire(Node* node) {
        lock_guard<mutex> lock(retireMtx);
        retired.push_back(node);
    }

    // Returns true if value is present. preds/currs are the window at the
    // bottom of the search: pred->next should point at curr (unmarked).
    bool find(int value, Node*& pred, Node*& curr) {
        while (true) {
            pred = head;
            curr = ptrOf(pred->next.load());
            bool retry = false;

            while (curr != nullptr) {
                uintptr_t currNext = curr->next.load();
                Node* succ = ptrOf(currNext);

                if (marked(currNext)) {
                    uintptr_t expected = pack(curr, false);
                    if (!pred->next.compare_exchange_strong(expected, pack(succ, false))) {
                        retry = true;
                        break;
                    }
                    retire(curr);
                    curr = succ;
                    continue;
                }

                if (curr->value >= value) {
                    return curr->value == value;
                }

                pred = curr;
                curr = succ;
            }

            if (retry) continue;
            return false;
        }
    }

public:
    LinkedList() {
        head = new Node(INT_MIN);
        head->next.store(pack(nullptr, false));
    }

    ~LinkedList() {
        Node* node = head;
        while (node) {
            Node* next = ptrOf(node->next.load());
            delete node;
            node = next;
        }
        for (auto* n : retired) delete n;
    }

    void push(int value) {
        Node* newNode = new Node(value);
        while (true) {
            Node* pred = nullptr;
            Node* curr = nullptr;
            bool found = find(value, pred, curr);
            if (found) {
                delete newNode;
                return;
            }
            newNode->next.store(pack(curr, false));
            uintptr_t expected = pack(curr, false);
            if (pred->next.compare_exchange_strong(expected, pack(newNode, false))) {
                return;
            }
        }
    }

    bool contains(int value) {
        Node* node = ptrOf(head->next.load());
        while (node && node->value < value) {
            node = ptrOf(node->next.load());
        }
        return node && node->value == value && !marked(node->next.load());
    }

    int pop() {
        while (true) {
            Node* first = ptrOf(head->next.load());
            if (first == nullptr) return -1;

            uintptr_t firstNext = first->next.load();
            if (marked(firstNext)) {
                Node* pred = nullptr;
                Node* curr = nullptr;
                find(first->value, pred, curr);
                continue;
            }

            Node* succ = ptrOf(firstNext);
            if (!first->next.compare_exchange_strong(firstNext, pack(succ, true))) {
                continue;
            }

            uintptr_t expected = pack(first, false);
            if (head->next.compare_exchange_strong(expected, pack(succ, false))) {
                retire(first);
            } else {
                Node* pred = nullptr;
                Node* curr = nullptr;
                find(first->value, pred, curr);
            }
            return first->value;
        }
    }

    int pop(int value) {
        while (true) {
            Node* pred = nullptr;
            Node* curr = nullptr;
            if (!find(value, pred, curr)) return -1;

            uintptr_t currNext = curr->next.load();
            Node* succ = ptrOf(currNext);
            if (marked(currNext)) continue;

            if (!curr->next.compare_exchange_strong(currNext, pack(succ, true))) {
                continue;
            }

            uintptr_t expected = pack(curr, false);
            if (pred->next.compare_exchange_strong(expected, pack(succ, false))) {
                retire(curr);
            } else {
                find(value, pred, curr);
            }
            return value;
        }
    }

    void print() {
        Node* node = ptrOf(head->next.load());
        if (node == nullptr) {
            cout << "Empty list\n";
            return;
        }
        while (node) {
            if (!marked(node->next.load())) cout << node->value << ' ';
            node = ptrOf(node->next.load());
        }
    }
};

} // namespace lfll

using LockFreeLinkedList = lfll::LinkedList;

#endif
