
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
};
