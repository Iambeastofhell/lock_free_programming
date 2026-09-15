#ifndef LINKEDLIST_FINEGRAIN_HPP
#define LINKEDLIST_FINEGRAIN_HPP

#include <bits/stdc++.h>
#include <thread>
#include <mutex>

namespace fgll {

using namespace std;

/*
    Fine Grain Locking / Hand-over-Hand Locking:

    Each node has its own lock.

    While traversing:
        1. Lock the current node.
        2. Lock the next node.
        3. Unlock the current node.
        4. Move to the next node.

    This ensures that the node we are moving to cannot be
    deleted or modified before we acquire its lock.
*/

class Node {
public:
    int value;
    Node* next;
    mutex mtx;

    Node(int value) {
        this->value = value;
        this->next = nullptr;
    }
};

class LinkedList {
private:
    Node* head;
    mutex head_mtx;

public:

    LinkedList() {
        head = nullptr;
    }

    /*
        Insert at the front.

        Only head needs to be protected because we are not
        traversing the list.
    */
    void push(int value) {

        Node* newNode = new Node(value);

        lock_guard<mutex> lock(head_mtx);

        newNode->next = head;
        head = newNode;
    }

    /*
        Traverse using hand-over-hand locking.

        Lock current -> lock next -> unlock current -> move next.
    */
    void print() {

        Node* curr;

        {
            lock_guard<mutex> lock(head_mtx);
            curr = head;

            if (curr == nullptr) {
                cout << "Empty list\n";
                return;
            }

            curr->mtx.lock();
        }

        while (curr) {

            cout << curr->value << ' ';

            Node* next = curr->next;

            if (next != nullptr) {
                next->mtx.lock();
            }

            curr->mtx.unlock();

            curr = next;
        }
    }

    /*
        Search using hand-over-hand locking.
    */
    bool contains(int value) {

        Node* curr;

        {
            lock_guard<mutex> lock(head_mtx);
            curr = head;

            if (curr != nullptr) {
                curr->mtx.lock();
            }
        }

        while (curr) {

            if (curr->value == value) {
                curr->mtx.unlock();
                return true;
            }

            Node* next = curr->next;

            if (next != nullptr) {
                next->mtx.lock();
            }

            curr->mtx.unlock();

            curr = next;
        }

        return false;
    }

    /*
        Remove the first node.

        head_mtx protects the head pointer and the first node
        is locked before it is removed.
    */
    int pop() {

        lock_guard<mutex> head_lock(head_mtx);

        if (head == nullptr) {
            return -1;
        }

        Node* node = head;

        node->mtx.lock();

        int value = node->value;

        head = node->next;

        node->mtx.unlock();

        delete node;

        return value;
    }

    /*
        Remove a node with a particular value.

        Hand-over-hand locking:

            prev locked
                |
                v
            curr locked
                |
                v
            release prev
                |
                v
            continue
    */
    int pop(int value) {

        Node* prev = nullptr;
        Node* curr = nullptr;

        {
            lock_guard<mutex> head_lock(head_mtx);

            curr = head;

            if (curr == nullptr) {
                return -1;
            }

            curr->mtx.lock();
        }

        while (curr) {

            // Found the node.
            if (curr->value == value) {

                if (prev == nullptr) {
                    // Removing head.
                    lock_guard<mutex> head_lock(head_mtx);

                    head = curr->next;

                    curr->mtx.unlock();
                    int result = curr->value;

                    delete curr;

                    return result;
                }

                // prev and curr are both locked here.
                prev->next = curr->next;

                int result = curr->value;

                curr->mtx.unlock();
                prev->mtx.unlock();

                delete curr;

                return result;
            }

            // Move forward.
            Node* next = curr->next;

            if (next != nullptr) {
                next->mtx.lock();
            }

            if (prev != nullptr) {
                prev->mtx.unlock();
            }

            prev = curr;
            curr = next;
        }

        // Reached end without finding value.
        if (prev != nullptr) {
            prev->mtx.unlock();
        }

        return -1;
    }
};

} // namespace fgll

using FineGrainLinkedList = fgll::LinkedList;

#endif
