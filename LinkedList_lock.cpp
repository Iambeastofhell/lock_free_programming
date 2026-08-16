#include <bits/stdc++.h>
#include <thread>
#include <mutex>

using namespace std;

/*
    Coarse Gain: In this approach, a single lock is used to protect the entire linked list. Only one thread can access or modify the list at a time.
*/
class Node{
    public:
        int value;
        Node* next;
        Node(int value){
            this -> value = value;
            this -> next = nullptr;
        }
};

class LinkedList{
    private:
        Node* head;
        mutex  mtx;
    public:
        
        LinkedList(){
            head = nullptr;
        }

        void push(int value){
            lock_guard<mutex> lock(mtx);
            Node* newNode = new Node(value);
            if(head == nullptr ){
                head = newNode;
                return; 
            }
            
            newNode -> next = head;
            head = newNode;
            return; 
        }

        void print(){
            
            lock_guard<mutex> lock(mtx);
            
            Node* node = head;
            if(node == nullptr){
                cout << "Empty list\n";
                return;
            }
            while(node){
                cout << node ->value << ' ';
                node = node -> next;
            }
        }
        
        bool contains(int value){
            
            lock_guard<mutex> lock(mtx);
            
            Node* node = head;
            while(node){
                if(node -> value == value) return true;
                node = node ->  next;
            }
            return false;
        }

        int pop(){
            
            lock_guard<mutex> lock(mtx);
            if(head == nullptr){
                return -1;
            }
            Node* node = head;
            int value = node ->value;
            head = head -> next;
            delete node;
            return value; 
        }

        int pop(int value){
            
            lock_guard<mutex> lock(mtx);
            Node* node = head, *prev = nullptr;
            while(node){
                if(node -> value == value){
                    Node* store = node;
                    prev -> next = node -> next;
                    int value = store -> value;
                    delete store;
                    return value;
                }
                prev = node;
                node = node -> next;
            }   
            return -1;
        }
};

int main() {
    LinkedList ll;

    vector<thread> threads;
    
    /*
        For pushing

        Thread 0 --> 0 ... 999
        Thread 1 --> 1000 ... 1999
        Thread 2 --> 2000 ... 2999
        Thread 3 --> 3000 ... 3999
    */


    // Multiple threads pushing
    for (int i = 0; i < 4; i++) {
        //emplace_back(), because we dont want to make a new copy.
        threads.emplace_back([&ll, i]() {
            for (int j = 0; j < 1000; j++) {
                ll.push(i * 1000 + j);
            }
        });
    }

    // Wait for all push threads
    for (auto& t : threads) {
        t.join();
    }

    cout << "Finished pushing.\n";

    ll.print();
    cout << "\n";

    threads.clear();

    // Multiple threads checking values
    for (int i = 0; i < 4; i++) {
        threads.emplace_back([&ll, i]() {
            for (int j = 0; j < 1000; j++) {
                ll.contains(i * 1000 + j);
            }
        });
    }

    // Wait for all contains threads
    for (auto& t : threads) {
        t.join();
    }

    cout << "Finished contains operations.\n";

    threads.clear();

    // Multiple threads popping from the front
    for (int i = 0; i < 4; i++) {
        threads.emplace_back([&ll]() {
            for (int j = 0; j < 500; j++) {
                ll.pop();
            }
        });
    }

    for (auto& t : threads) {
        t.join();
    }

    cout << "Finished popping.\n";

    ll.print();
    cout << "\n";

    return 0;
}
