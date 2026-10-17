# Lock-Free Programming

* Vishesh Srivastava        — 112301037
* Zeeshan Mohammed Rangrej  — 112301040

Benchmarking and implementing five variations of a linked list, ranging from coarse-grained and fine-grained locking to opportunistic, lazy, and lock-free approaches.

The aim of this project is to gain a deeper understanding of lock-free programming and concurrent data structures, while also evaluating the performance of different synchronization strategies to determine which approach is best suited for different workloads.

### Project timeline

```mermaid
flowchart LR
    W1["Week 1<br/>Linked list<br/>coarse lock"]
    W2A["Week 2<br/>Linked list<br/>fine-grain"]
    W2B["Week 2<br/>Skip list<br/>coarse lock"]
    W3["Week 3<br/>Benchmark<br/>lists"]
    W4A["Week 4<br/>Skip list<br/>fine-grain"]
    W4B["Week 4<br/>Benchmark<br/>skip lists"]
    W5A["Week 5<br/>Lock-free<br/>list + skip list"]
    W5B["Week 5<br/>URL de-duplicator"]

    W1 --> W2A --> W3
    W1 --> W2B --> W4A --> W4B --> W5A --> W5B
```

| Step | What we built | Sync |
|------|----------------|------|
| 1 | Linked list | one mutex for the whole list |
| 2 | Linked list | per-node locks (hand-over-hand) |
| 3 | Skip list | one mutex for the whole skip list |
| 4 | Benchmarks | compare coarse vs fine lists (then skip lists) |
| 5 | Skip list | fine-grain / optimistic node locks |
| 6 | Linked list + skip list | lock-free CAS + mark bits |
| 7 | URL / request de-duplicator | lock-free skip list as a concurrent set |

```
lock-based list  -->  fine-grain list  -->  skip list (coarse)
                                              |
                                              v
                              skip list (fine)  -->  lock-free list & skip list
                                                              |
                                                              v
                                                    URL de-duplicator (app)
```

## Week 1-2

### Coarse-Grained Locking

In Week 1, we implemented a **coarse-grained locked linked list**.

In this approach, a single mutex is used to protect the **entire linked list**. Only one thread can access or modify the list at a time.

### Implemented Operations

We implemented three basic operations:

1. **`push()`** — Write-heavy operation that inserts a new node at the beginning of the linked list.
2. **`pop()`** — Write-heavy operation that removes a node from the linked list.
3. **`contains()`** — Read-heavy operation that searches for a given value in the linked list.

## Week 3-4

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

## Week 5

### Benchmarking

In Week 3, we added benchmarking support for the **coarse-grained** and **fine-grained** linked lists.

The benchmark runs concurrent operations using:

* **1 thread**
* **4 threads**
* **8 threads**

It measures the **execution time** and **throughput (operations/second)** for each configuration.

We also updated the coarse-grained and fine-grained implementations to separate the data-structure code into header files, making them easier to reuse with the benchmarking code.

## Week 6

### Fine grained skip lists

added fine grained version of the skip list.

## edits to benchmark to include skip list

example output of

```bash
make compare 
```
<!---->
<!-- Structure             Threads   Time(ms)    Ops/sec -->
<!-- ----------------------------------------------------------- -->
<!---->
<!-- LinkedList Coarse     1         100         1000000 -->
<!-- LinkedList Fine       1         556         179856 -->
<!-- SkipList Coarse       1         12          8333333 -->
<!-- SkipList Fine         1         22          4545454 -->
<!-- ----------------------------------------------------------- -->
<!---->
<!-- LinkedList Coarse     4         840         476190 -->
<!-- LinkedList Fine       4         2216        180505 -->
<!-- SkipList Coarse       4         124         3225806 -->
<!-- SkipList Fine         4         27          14814814 -->
<!-- ----------------------------------------------------------- -->
<!---->
<!-- LinkedList Coarse     8         2822        283486 -->
<!-- LinkedList Fine       8         3114        256904 -->
<!-- SkipList Coarse       8         317         2523659 -->
<!-- SkipList Fine         8         38          21052631 -->
<!-- ----------------------------------------------------------- -->
<!---->

### Lock-free linked list and skip list

In Week 5 we implemented **lock-free** versions of the linked list and skip list using **compare-and-swap (CAS)** instead of mutexes.

Both structures pack a **mark bit** into the low bit of each next pointer (Harris-style):

* An unmarked pointer means the node is still in the structure.
* A marked pointer means the node is **logically deleted**. Later searches physically unlink it with CAS, so concurrent operations help finish a delete.

Nodes are **retired** rather than freed immediately, so a thread that still holds a pointer to a deleted node cannot crash on a use-after-free.

### Lock-free linked list

A sorted singly linked list with a sentinel head. Operations:

1. **`push()`** — CAS the predecessor's next pointer to insert a node (duplicate values are ignored).
2. **`contains()`** — Walk unmarked nodes until the value is found or passed.
3. **`pop()` / `pop(value)`** — Mark the target next pointer, then CAS it out of the list.

### Lock-free skip list

Each level is a lock-free list. Insert links level 0 first, then higher levels. Remove marks higher levels first, then level 0, then unlinks.

1. **`insert()`** — Random height, then CAS at each level.
2. **`contains()`** — Search from the top level down, skipping marked nodes.
3. **`remove()`** — Logical mark, then physical unlink.

### Running

Standalone demos (linked list, then skip list):

```bash
make lockFree
```

Full comparison including lock-free structures (1 and 4 threads):

```bash
make compare
```

Example output:

```
Structure             Threads   Time(ms)    Ops/sec
-----------------------------------------------------------
LinkedList Coarse     1         651         153609
LinkedList Fine       1         7084        14116
SkipList Coarse       1         64          1562500
SkipList Fine         1         113         884955
LinkedList LockFree   1         282         354609
SkipList LockFree     1         95          1052631
-----------------------------------------------------------
LinkedList Coarse     4         7771        51473
LinkedList Fine       4         35409       11296
SkipList Coarse       4         1070        373831
SkipList Fine         4         249         1606425
LinkedList LockFree   4         564         709219
SkipList LockFree     4         236         1694915
-----------------------------------------------------------
```

Fine-grained linked list is the worst: it takes the most time and has the lowest throughput at both 1 and 4 threads, because hand-over-hand locking adds a lot of mutex overhead. Coarse skip list is fastest with one thread, but at 4 threads it slows down as everyone fights for one lock. Lock-free linked list beats both locked lists, especially at 4 threads (about 709k ops/sec vs 51k coarse). Fine-grained and lock-free skip lists scale the best; lock-free skip list is the overall winner at 4 threads (least time, highest ops/sec).

We already benchmarked skip lists in `make compare` (table above). They perform well: even the coarse skip list is much faster than either linked list, and at 4 threads the lock-free skip list is the fastest structure we measured. Because of that, the application below uses the **lock-free skip list**, not extra application-level benchmarking.

### Application: concurrent URL / request de-duplicator

This is a common systems problem: many threads want to **fetch or process the same URL** (web crawler, CDN origin pull, image thumbnailer, API client). Doing the network work twice is wasteful and can stampede a backend. We keep a shared index of URLs that are **already done** (`seen`) and URLs that are **currently being fetched** (`inFlight`).

#### What the algorithm is

Each URL is hashed to a 31-bit integer key (the skip list stores `int`, like the rest of this project). Workers then:

1. **`seen.contains(key)`** — if we already finished this URL, skip it.
2. **`inFlight.insert(key)`** — insert is now *try-insert*: it returns `true` only if this thread created the node. If another worker already inserted the same key, we skip (someone else is fetching).
3. Perform the fake fetch (short sleep standing in for HTTP).
4. **`seen.insert(key)`** then **`inFlight.remove(key)`** — remember completion and drop the in-flight marker so the structure does not grow without bound.

No global mutex around the index. Progress for one URL does not block lookups of other URLs the way a single coarse lock would.

#### Why a skip list (what we get)

* **Expected O(log n) search/insert/delete**, not O(n) like a linked list. A crawler or CDN can hold thousands of in-flight and millions of seen keys; a list would crawl.
* **Ordered keys** come for free (sorted by hash). That matches how production skip lists are used as in-memory ordered maps, not only as sets.
* **Lock-free updates** so readers are not blocked by a writer and writers do not serialize on one lock. Our Week 5 numbers showed lock-free skip list pulling ahead at 4 threads (~1.69M ops/sec vs ~374k for coarse skip list).
* **Duplicate insert is a no-op for the loser**, which is exactly “only one owner of this fetch.”

The demo (`UrlDeduplicator.cpp`) submits **800 jobs** (4 workers × 200) over a catalog of **10 URLs**, so the same URLs are heavily overlapped on purpose. Almost all jobs should be skipped; only about one fetch per unique URL should run (hash collisions on `int` are possible but unlikely on 10 strings).

```bash
make urlDedup
```

#### Notes

* This is an **in-memory** de-dup cache for one process, not a distributed bloom filter or Redis cluster. The same *idea* (shared concurrent set of keys) is what CDNs use so two edge threads do not both pull the same origin object.
* Keys are hashes of URL strings. A production version would use 64-bit keys or store the string in the node to avoid hash collisions.
* `seen` is never compacted in the demo; a real crawler would shard, expire, or spill to disk.
* Memory reclamation is still the Harris-style **retire list** in our skip list: nodes are unlinked with CAS, freed later.

#### Who uses skip lists (or the same idea) in real software

* **Redis** encodes sorted sets (`ZADD` / `ZRANGE`) with a skip list plus a hash table so range queries stay logarithmic. See the Redis sorted-set docs and the `t_zset.c` implementation ([sorted sets](https://redis.io/docs/latest/develop/data-types/sorted-sets/), [source](https://github.com/redis/redis/blob/unstable/src/t_zset.c)).
* **LevelDB** (Google) uses a skip list as the **memtable**: all recent writes land in a concurrent-friendly in-memory skip list before they are compacted to SSTables ([`db/skiplist.h`](https://github.com/google/leveldb/blob/main/db/skiplist.h)).
* **RocksDB** (Meta) does the same with an inline skip list memtable ([`memtable/inlineskiplist.h`](https://github.com/facebook/rocksdb/blob/main/memtable/inlineskiplist.h)).
* **Java `ConcurrentSkipListMap` / `ConcurrentSkipListSet`** (`java.util.concurrent`) is a lock-free-ish concurrent skip list map used as a concurrent ordered map in the JDK; systems such as Apache Cassandra have historically used concurrent skip-list maps for in-memory indexes ([OpenJDK ConcurrentSkipListMap](https://github.com/openjdk/jdk/blob/master/src/java.base/share/classes/java/util/concurrent/ConcurrentSkipListMap.java)).

None of these products is “our homework skip list,” but they are the same family: **in-memory ordered sets/maps with cheap concurrent lookup**, which is what the URL de-duplicator is doing with hashed request keys.

## Week 7

### Application 2: Decremental Weakly Connected Components (WCC)

#### What is it?

A **weakly connected component (WCC)** of a directed graph is a group of vertices
that are all connected to each other if we ignore edge directions. **Decremental**
means the graph only loses edges over time (no insertions after setup). Deleting an
edge can **split** a component, but can never merge two. The goal is to keep the
component labels correct after deletions without recomputing the whole graph.

#### Our approach

* Each vertex has its own **lock-free skip list** (`adj[u]`) that stores its neighbours.
  Every edge (u,v) is stored in both `adj[u]` and `adj[v]`, so direction is ignored.
* The graph is built by several threads calling `insert()` at the same time.
* One BFS labels all vertices with a component id.
* Edges are then deleted by several threads calling the lock-free `remove()`.
  Each deletion marks its component as **dirty**.
* After each batch, `update()` re-runs BFS **only inside dirty components**. The first
  piece keeps the old label and new pieces get fresh labels. Clean components are
  never touched.
* Correctness is checked after every batch against a sequential union-find built from
  the surviving edges (same component count and same grouping of vertices).

#### Why skip lists?

Adjacency sets are updated concurrently by many threads. The lock-free skip list gives
O(log n) insert/remove/contains with no global lock, so deletions of different edges
do not block each other. Sorted neighbours also come for free.

#### Running

```bash
make decrementalWCC
```

Expected output: the number of components rises after each deletion batch (ending at
the number of vertices once all edges are removed), every round prints `OK`, and the
last line is `ALL CHECKS PASSED`.

#### Notes

* Deletions run concurrently; BFS/relabelling runs between batches while no thread
  is modifying the graph.
* `update()` scans all vertices once to find dirty components, then explores only those.
* Removed skip list nodes are retired (Harris-style), not freed immediately, as before.
* It's a batch decremental algorithm. We fix components after a group of deletions, not after every single one.
* The update BFS is single-threaded. Only the graph building and edge deletion are parallel.




# CPU-GPU Hybrid Ordered Set (OELP)

All `.cu` files build **two ways**: with `nvcc` on the RTX 3050 machine
(real GPU), and with `g++` anywhere else (CPU-emulated GPU path, for
correctness testing without a GPU). The Makefile auto-detects `nvcc`.
Nothing below needs a GPU to compile or run — except that the Week 1
`T_gpu` number is only meaningful on the RTX 3050 build.

Tested here with `g++ 11.4` (no GPU): all targets compile, all
correctness checks print OK.

Big picture: we keep one big set of integer keys. The "main" copy of the
set lives on the GPU as a plain sorted array (fast to binary-search with
one thread per query, fast to rebuild with Thrust merges). Inserts and
deletes are never applied to the GPU array one by one — that would mean
a PCIe copy per update. Instead they sit on the CPU in two small
lock-free skip lists (`ins` = keys added since the last flush, `del` =
keys removed since the last flush). When the buffers get big enough they
are merged into the GPU array in one bulk flush. Small search batches are
answered on the CPU against a host mirror of the array; large batches go
to the GPU. There are no GPU skip lists anywhere — the GPU side is only
ever a sorted array, which is the easiest shape to search and merge on a
GPU. Transactions (one batch of a single operation type) run strictly one
after another, so the buffers are never mutated while a search batch is
reading them — that is what keeps the design simple and race-free.

---

## Week 8 — GPU bulk search + T_gpu (break-even batch size)

**Goal:** answer "starting from which batch size is the GPU actually
worth it?" Every later routing decision depends on this number, so we
measure it first, in isolation, before any buffering or flushing exists.

**Approach in detail:**

1. We fix a sorted array of 2^20 integers (`0 .. N-1`) and upload it once
   to the GPU (`d_main`). Uploading once matters: the array is read-only
   for the whole benchmark, so no per-batch copy of the data itself.
2. The kernel (`binarySearchKernel` in `GpuSearch.cu`) gives each query
   key to exactly one GPU thread (`i = blockIdx.x * blockDim.x +
   threadIdx.x`, 256 threads per block). Each thread runs an ordinary
   binary search over `d_main` and writes 0/1 to its own output slot.
   Threads never communicate, so there is no synchronization and no bank
   conflicts to reason about — throughput scales with thread count until
   memory bandwidth saturates.
3. For every batch we time three GPU segments separately: host→device
   copy of the queries, kernel execution, device→host copy of the
   answers. This split is the point of the exercise: the kernel alone is
   almost always faster than the CPU, but the two PCIe copies are a fixed
   tax that small batches cannot amortize. The batch size at which
   `GPU(total incl. copies) < CPU-4T` is `T_gpu`.
4. CPU baselines for comparison: single-threaded `std::binary_search`
   over the host array, and a 4-thread version that splits the query
   batch into contiguous chunks (one `std::thread` per chunk, join at the
   end). The multithreaded baseline matters because the router must beat
   the *best* CPU option, not the naive one.
5. Correctness: 5000 random queries (10% deliberately out of range, half
   below 0 and half above N, so misses are exercised) are answered by
   both paths and compared element-wise against `std::binary_search`.
   Zero mismatches or the program exits non-zero — a wrong kernel must
   never silently produce a benchmark table.
6. Batch sizes are powers of ten from 1 to 1M, so the table shows the
   crossover region on a log scale.

**How to run:**

```bash
make gpuSearch
```

**What you should see (RTX 3050 + nvcc):** a table of
CPU-1T / CPU-4T / GPU(total) / GPU(kernel) / copy times per batch size.
`T_gpu` = smallest batch where `GPU(total) < CPU-4T`. Paste that table
into the report — it is the Week 1 deliverable. (On a `g++`-only build
the GPU column is CPU-emulated and only proves kernel logic, not speed.)
