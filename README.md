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

Unlike the coarse-grained approach, where a single mutex protects the entire list, each node in the linked list has its own mutex. This allows multiple threads to operate on different parts of the list concurrently, reducing contention.

For list traversal, we use **hand-over-hand locking (lock coupling)**. A thread locks the current node, then acquires the lock on the next node before releasing the lock on the current node. This ensures that the node being accessed remains valid while the thread moves through the list.

### Implemented Operations

We implemented the same basic operations as in Week 1:

1. **`push()`** — Inserts a new node at the beginning of the linked list while protecting the head pointer.
2. **`pop()`** — Removes the first node while safely synchronizing access to the head.
3. **`contains()`** — Traverses the list using hand-over-hand locking, acquiring the lock for the next node before releasing the current node.
4. **`pop(value)`** — Searches for and removes a node with the specified value using hand-over-hand locking.

### Key Difference from Coarse-Grained Locking

The main difference between the two approaches is the **granularity of locking**:

* **Coarse-grained:** One mutex protects the entire list.
* **Fine-grained:** Each node has its own mutex, allowing concurrent operations on different parts of the list.

The fine-grained implementation introduces more locking and unlocking operations, but it can provide greater concurrency by allowing multiple threads to access different nodes simultaneously.
