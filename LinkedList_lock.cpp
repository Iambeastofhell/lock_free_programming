
#include <bits/stdc++.h>
using namespace std;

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
    public:
        
        LinkedList(){
            head = nullptr;
        }

        void push(int value){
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
            Node* node = head;
            while(node){
                if(node -> value == value) return true;
                node = node ->  next;
            }
            return false;
        }
        int pop(){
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
        int pop(int value){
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
