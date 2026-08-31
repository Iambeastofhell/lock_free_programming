#include <bits/stdc++.h>
#include <mutex>
#include <thread>

using namespace std;

class Node {
public:
  int value;
  vector<Node *> next;

  Node(int value, int level) {
    this->value = value;
    next.resize(level + 1, nullptr);
  }
};

class SkipList {
private:
  int maxLevel;
  int level;
  Node *head;
  mutex mtx;

  int getLevel() {
    int lvl = 0;
    while (rand() % 2 && lvl < maxLevel) {
      lvl++;
    }
    return lvl;
  }

public:
  SkipList() {
    maxLevel = 6;
    level = 0;
    head = new Node(-1, maxLevel);
    srand(time(nullptr));
  }

  void insert(int value) {
    lock_guard<mutex> lock(mtx);

    vector<Node *> prev(maxLevel + 1);
    Node *node = head;

    for (int i = level; i >= 0; i--) {
      while (node->next[i] && node->next[i]->value < value) {
        node = node->next[i];
      }
      prev[i] = node;
    }

    node = node->next[0];

    if (node && node->value == value) {
      return;
    }

    int lvl = getLevel();
    if (lvl > level) {
      for (int i = level + 1; i <= lvl; i++) {
        prev[i] = head;
      }
      level = lvl;
    }

    Node *newNode = new Node(value, lvl);

    for (int i = 0; i <= lvl; i++) {
      newNode->next[i] = prev[i]->next[i];
      prev[i]->next[i] = newNode;
    }
  }

  bool contains(int value) {
    lock_guard<mutex> lock(mtx);

    Node *node = head;
    for (int i = level; i >= 0; i--) {
      while (node->next[i] && node->next[i]->value < value) {
        node = node->next[i];
      }
    }

    node = node->next[0];
    return node && node->value == value;
  }

  bool remove(int value) {
    lock_guard<mutex> lock(mtx);

    vector<Node *> prev(maxLevel + 1);
    Node *node = head;

    for (int i = level; i >= 0; i--) {
      while (node->next[i] && node->next[i]->value < value) {
        node = node->next[i];
      }
      prev[i] = node;
    }

    node = node->next[0];

    if (node == nullptr || node->value != value) {
      return false;
    }

    for (int i = 0; i <= level; i++) {
      if (prev[i]->next[i] != node) {
        break;
      }
      prev[i]->next[i] = node->next[i];
    }

    delete node;

    while (level > 0 && head->next[level] == nullptr) {
      level--;
    }

    return true;
  }

  void print() {
    lock_guard<mutex> lock(mtx);

    Node *node = head->next[0];
    if (node == nullptr) {
      cout << "Empty list\n";
      return;
    }

    while (node) {
      cout << node->value << ' ';
      node = node->next[0];
    }
  }
};

int main() {
  SkipList sl;
  vector<thread> threads;

  for (int i = 0; i < 4; i++) {
    threads.emplace_back([&sl, i]() {
      for (int j = 0; j < 1000; j++) {
        sl.insert(i * 1000 + j);
      }
    });
  }

  for (auto &t : threads) {
    t.join();
  }

  cout << "Finished inserting.\n";

  threads.clear();

  for (int i = 0; i < 4; i++) {
    threads.emplace_back([&sl, i]() {
      for (int j = 0; j < 1000; j++) {
        sl.contains(i * 1000 + j);
      }
    });
  }

  for (auto &t : threads) {
    t.join();
  }

  cout << "Finished contains operations.\n";

  threads.clear();

  for (int i = 0; i < 4; i++) {
    threads.emplace_back([&sl, i]() {
      for (int j = 0; j < 500; j++) {
        sl.remove(i * 1000 + j);
      }
    });
  }

  for (auto &t : threads) {
    t.join();
  }

  cout << "Finished removing.\n";

  sl.print();
  cout << "\n";

  return 0;
}
