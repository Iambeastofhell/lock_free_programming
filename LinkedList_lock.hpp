#ifndef LINKEDLIST_LOCK_HPP
#define LINKEDLIST_LOCK_HPP

#include <iostream>
#include <mutex>

namespace cll {

using namespace std;

/*
    Coarse Grain Locking:

    A single lock protects the entire linked list.
    Only one thread can access the list at a time.
*/

class Node {
public:
    int value;
    Node* next;

    Node(int value) {
        this->value = value;
        this->next = nullptr;
    }
};

class LinkedList {
private:
    Node* head;
    mutex mtx;

public:

    LinkedList() {
        head = nullptr;
    }

    void push(int value) {
        lock_guard<mutex> lock(mtx);

        Node* newNode = new Node(value);

        newNode->next = head;
        head = newNode;
    }

    void print() {
        lock_guard<mutex> lock(mtx);

        Node* node = head;

        if (node == nullptr) {
            cout << "Empty list\n";
            return;
        }

        while (node) {
            cout << node->value << ' ';
            node = node->next;
        }
    }

    bool contains(int value) {
        lock_guard<mutex> lock(mtx);

        Node* node = head;

        while (node) {
            if (node->value == value)
                return true;

            node = node->next;
        }

        return false;
    }

    int pop() {
        lock_guard<mutex> lock(mtx);

        if (head == nullptr)
            return -1;

        Node* node = head;

        int value = node->value;

        head = head->next;

        delete node;

        return value;
    }

    int pop(int value) {
        lock_guard<mutex> lock(mtx);

        Node* node = head;
        Node* prev = nullptr;

        while (node) {

            if (node->value == value) {

                // Removing head
                if (prev == nullptr) {
                    head = node->next;
                }
                else {
                    prev->next = node->next;
                }

                int result = node->value;

                delete node;

                return result;
            }

            prev = node;
            node = node->next;
        }

        return -1;
    }
};

} // namespace cll

using CoarseLinkedList = cll::LinkedList;

#endif
