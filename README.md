# Lock-Free Programming

* Vishesh Srivastava        — 112301037
* Zeeshan Mohammed Rangrej  — 112301040

Benchmarking and implementing five variations of a linked list, ranging from coarse-grained and fine-grained locking to opportunistic, lazy, and lock-free approaches.

The aim of this project is to gain a deeper understanding of lock-free programming and concurrent data structures, while also evaluating the performance of different synchronization strategies to determine which approach is best suited for different workloads.

## Week 1

### Coarse-Grained Locking

In Week 1, we implemented a **coarse-grained locked linked list**.

In this approach, a single mutex is used to protect the **entire linked list**. Only one thread can access or modify the list at a time.

### Implemented Operations

We implemented three basic operations:

1. **`push()`** — Write-heavy operation that inserts a new node at the beginning of the linked list.
2. **`pop()`** — Write-heavy operation that removes a node from the linked list.
3. **`contains()`** — Read-heavy operation that searches for a given value in the linked list.

## Week 2

### Fine-Grained Locking

In Week 2, we implemented a **fine-grained locked linked list** using **per-node mutexes**.

Unlike the coarse-grained approach, where a single mutex protects the entire linked list, each node has its own mutex. We use **hand-over-hand locking (lock coupling)** while traversing the list: the next node is locked before releasing the lock on the current node.

### Implemented Operations

1. **`push()`** — Inserts a new node at the beginning of the linked list.
2. **`pop()`** — Removes the first node from the linked list.
3. **`contains()`** — Searches for a given value using hand-over-hand locking.
4. **`pop(value)`** — Searches for and removes a node with the specified value.

### Skip List

We also implemented a **Skip List** as part of Week 2.

A Skip List is a probabilistic data structure that uses multiple levels of forward pointers to skip over nodes, providing faster average-case search compared to a normal linked list.

Our implementation currently uses a **single mutex** to protect the entire Skip List.

### Implemented Operations

1. **`insert()`** — Inserts a value into the Skip List.
2. **`contains()`** — Searches for a value using the different levels of the Skip List.
3. **`remove()`** — Removes a value and updates the required forward pointers.
4. **`print()`** — Prints the elements of the Skip List.

## Week 3

### Benchmarking

In Week 3, we added benchmarking support for the **coarse-grained** and **fine-grained** linked lists.

The benchmark runs concurrent operations using:

* **1 thread**
* **4 threads**
* **8 threads**

It measures the **execution time** and **throughput (operations/second)** for each configuration.

We also updated the coarse-grained and fine-grained implementations to separate the data-structure code into header files, making them easier to reuse with the benchmarking code.

## Week 4

### Fine grained skip lists

added fine grained version of the skip list.

## edits to benchmark to include skip list

example output of

```bash
make compare 
```

Structure             Threads   Time(ms)    Ops/sec
-----------------------------------------------------------

LinkedList Coarse     1         100         1000000
LinkedList Fine       1         556         179856
SkipList Coarse       1         12          8333333
SkipList Fine         1         22          4545454
-----------------------------------------------------------

LinkedList Coarse     4         840         476190
LinkedList Fine       4         2216        180505
SkipList Coarse       4         124         3225806
SkipList Fine         4         27          14814814
-----------------------------------------------------------

LinkedList Coarse     8         2822        283486
LinkedList Fine       8         3114        256904
SkipList Coarse       8         317         2523659
SkipList Fine         8         38          21052631
-----------------------------------------------------------
