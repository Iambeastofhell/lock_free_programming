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

**Goal:** Determine the batch size at which GPU search becomes faster than CPU search, including data transfer overhead. This measurement will help decide when to route search queries to the GPU in later weeks.

### 1. Setup and Initialization
- Create a sorted array of \(N = 2^{20}\) integers: `0, 1, 2, ..., N-1`.
- Upload the array to GPU memory (`d_main`) **only once**.
- Since the array remains unchanged throughout the benchmark, reuse it for every query batch instead of repeatedly transferring the entire array.
- This benchmark runs independently, without insertion/deletion buffers or flushing logic.

### 2. GPU Binary Search
- Implement `binarySearchKernel` in `GpuSearch.cu`.
- Assign **one GPU thread per query key** using:
  ```cpp
  int i = blockIdx.x * blockDim.x + threadIdx.x;
  ```
- Use **256 threads per block**.
- Each thread performs a standard binary search on the sorted GPU array and writes `0` (not found) or `1` (found) to its own output position.
- Since threads work independently, no inter-thread communication or synchronization is required.
- The kernel's performance depends on factors such as memory access patterns, GPU occupancy, and the number of queries.

### 3. Measure GPU Execution Time
Measure the following three components separately:

- **H2D (Host-to-Device):** Time required to transfer query keys from CPU memory to GPU memory.
- **Kernel Execution:** Time taken by the GPU to search all query keys.
- **D2H (Device-to-Host):** Time required to transfer search results back to CPU memory.

Calculate the total GPU time as:

T_{\text{GPU}} = T_{\text{H2D}} + T_{\text{Kernel}} + T_{\text{D2H}}

- The array itself is uploaded only once, so its initial upload is not repeated for every batch.
- Measuring these components separately helps identify the overhead of data transfers versus actual computation.
- Although GPU kernel execution may be faster than CPU execution, transfer overhead can make the GPU slower for small batches.

### 4. CPU Baselines
Compare GPU performance against two CPU implementations:

- **CPU-1T:** Perform binary searches sequentially using `std::binary_search`.
- **CPU-4T:** Divide the query batch into four contiguous chunks and process them using four separate `std::thread` instances. Join all threads before completing the measurement.

**Why both baselines?**
- CPU-1T measures single-threaded performance.
- CPU-4T measures multithreaded performance.
- The GPU should be compared against the faster CPU implementation, not just the single-threaded version.

### 5. Correctness Testing
- Generate **5,000 random query keys**.
- Include approximately **10% out-of-range queries**, with misses below `0` and above `N-1`, to test unsuccessful searches.
- Execute the queries using both the CPU and GPU paths.
- Compare the results element-wise against `std::binary_search`.
- If any result differs, report an error and exit with a non-zero status.

**Expected result:** Zero mismatches. The program must verify correctness before presenting benchmark results as valid.

### 6. Determine `T_gpu` (Break-Even Batch Size)
- Test query batch sizes from `1` to `1,000,000`, increasing by powers of ten.
- For each batch size, measure CPU-1T, CPU-4T, and GPU execution times.
- Include both H2D and D2H transfers when calculating total GPU time.
- Compare GPU total time against CPU-4T time.

Define:

\[
\boxed{T_{\text{gpu}} = \min \{B : T_{\text{GPU}}(B) < T_{\text{CPU-4T}}(B)\}}
\]

Here, \(B\) represents the query batch size.

**Interpretation:** `T_gpu` is the smallest *tested* batch size at which GPU search becomes faster than four-threaded CPU search. It identifies the crossover point for deciding when GPU execution is worthwhile.

### 7. Run the Benchmark

```bash
make gpuSearch
```

- The Makefile automatically detects whether `nvcc` is available.
- With `nvcc`, the program builds for actual GPU execution.
- With `g++`, it builds the CPU-emulated GPU path for correctness testing.

### 8. Expected Output and Deliverable

On the **RTX 3050 with `nvcc`**, the program prints a performance table containing:

| Metric | Description |
|---|---|
| Batch Size | Number of query keys searched |
| CPU-1T | Single-threaded CPU execution time |
| CPU-4T | Four-threaded CPU execution time |
| GPU H2D | Query transfer time |
| GPU Kernel | GPU binary search execution time |
| GPU D2H | Result transfer time |
| GPU Total | H2D + kernel + D2H |

**What you should see**
- Record the complete benchmark table.
- Identify and report the measured `T_gpu`.
- Use this value to guide future CPU-versus-GPU search routing decisions.

**Important note:** On a machine without a GPU, the `g++` build verifies the CPU-emulated GPU path's logic and correctness, but its execution times do not represent actual GPU performance. Only measurements from the RTX 3050 build are meaningful for determining `T_gpu`.


## Week 9 — CPU Buffers (Insert/Delete) + Combined Search

Goal: Make inserts and deletes cheap by buffering updates on the CPU, while ensuring searches return correct answers even when the buffers are non-empty.

### 1. Data Structures

- `main_`: Sorted `vector<int>` representing the GPU array.
- `ins`: `LockFreeSkipList` storing pending inserts.
- `del`: `LockFreeSkipList` storing pending deletes.
- Reuse `SkipList_LockFree.hpp` from Week 2 without modifications — no new concurrent data structure is implemented.

### 2. `insertBatch(keys)`

- For every key:
  - First, call `del.remove(key)` to cancel any pending deletion.
  - Then, call `ins.insert(key)` to record the pending insertion.
- Split the batch across 4 CPU threads using `BufferedStore::parallelFor`, with contiguous index chunks assigned to each thread.
- The lock-free skip list supports concurrent operations without requiring external locks; concurrent operations on the same key are handled internally using CAS.

### 3. `deleteBatch(keys)`

- For every key:
  - First, call `ins.remove(key)` to cancel any pending insertion.
  - Then, call `del.insert(key)` to record the pending deletion.
- This mirrors the insert operation and keeps track of updates that have not yet been applied to `main_`.

### 4. `searchOne(k)` — Search Order

Check the following in exactly this order:

1. Check `del.contains(k)` -> If present, return a miss. A pending deletion hides the key even if it still exists in `main_`.
2. Check `ins.contains(k)` -> If present, return a hit. A pending insertion is visible even if the key is not yet in `main_`.
3. Search `main_` using `std::binary_search` and return the result.

\- Why this order matters: `del` must take priority over `ins`. If a key is inserted and then deleted in the same epoch, it may exist in both buffers, but the search must return absent because the deletion is the newer intent.

### 5. `searchBatch(keys)`

- Parallelize searches across 4 CPU threads, using the same `parallelFor` approach.
- No external locks are required because transactions are sequential: no writer is active during a search batch.
- Multiple concurrent readers can safely call the lock-free skip lists' `contains` operations.

### 6. Correctness Testing — `TestBufferedStore.cpp`

- Initialize `main_` with keys `0..199999` (200,000 elements).
- Initialize a reference `std::set` with the same keys.
- Run 20 rounds, each containing:
  - Random 2,000-key insert batch.
  - Random 2,000-key delete batch.
  - Random 5,000-key search batch.
- Apply every insert and delete to both `BufferedStore` and the reference `std::set`.
- Compare every search result element-wise against the reference set.
- Generate keys from `[-N/2, 2N)` to cover:
  - Inserting fresh keys.
  - Deleting absent keys.
  - Duplicate operations.
  - Searching for present and absent keys.

### Expected Output

```
BufferedStore: 20 rounds ... all match std::set. OK
```


## Week 10: CPU Buffers (ins/del) + Combined Search

**Goal:** make inserts and deletes cheap by buffering them on the CPU in existing lock-free structures, and define the exact search order that keeps answers correct while the buffers are non-empty.

### Approach

- **State (three pieces)**
  - `main_`: sorted `vector<int>`, standing in for the GPU array
  - `ins` and `del`: two `LockFreeSkipList`s from `SkipList_LockFree.hpp`, reused unchanged
  - No new concurrent data structure is written this week; it composes the earlier lock-free work
- **`insertBatch(keys)`**
  - For each key, first call `del.remove(key)` to cancel a pending delete of the same key (otherwise a key inserted after being deleted would still look deleted)
  - Then call `ins.insert(key)`
  - The batch is split across 4 CPU threads via `BufferedStore::parallelFor` (contiguous index chunks, one thread each)
  - Safe because the skip list is lock-free: inserts/removes of different keys never block each other, and same-key races resolve inside CAS
- **`deleteBatch(keys)`**
  - Mirror of insert: `ins.remove(key)` first (cancels a pending insert), then `del.insert(key)`
- **`searchOne(k)`: exact check order**
  - (a) `del.contains(k)` → **miss** (a buffered delete hides the key even though it is still physically in `main_`)
  - (b) `ins.contains(k)` → **hit** (a buffered insert is visible even though it is not in `main_` yet)
  - (c) otherwise `std::binary_search` on `main_`
  - The order is load-bearing: `del` must win over `ins`, because "deleted after insert" is the newer intent
  - Insert-then-delete in the same epoch leaves the key in `ins` *and* `del`, and the answer must be "absent"
- **`searchBatch`**
  - Parallelizes reads the same way (4 threads)
  - No locks needed: transactions are sequential, so no writer is active during a search batch, only concurrent readers, which the lock-free `contains` supports

### Correctness Harness (`TestBufferedStore.cpp`)

- Builds `main_` = 0..199999 plus a reference `std::set` with identical contents
- Runs 20 rounds of:
  - random 2000-key insert batch
  - random 2000-key delete batch
  - random 5000-key search batch
- Applies every update to both the store and the `std::set`, and compares every search answer element-wise
- Keys range over `[-N/2, 2N)`, so inserts of fresh keys, deletes of absent keys, and duplicate operations are all exercised

### How to Run

```bash
make bufferedStore
```

- Expected output: `BufferedStore: 20 rounds ... all match std::set. OK`

---

## Week 11: Flush + Router + Transaction Driver (Full Hybrid)

**Goal:** connect the Week 1 GPU array and the Week 10 buffers into one working store: route each search to the right device, periodically merge buffers into the array, and drive the whole thing with random mixed transaction streams checked against a reference.

### Approach

- **`HybridStore` (in `HybridStore.cu`) owns**
  - `h_main`: host mirror of the sorted array
  - `d_main`: device copy (CUDA builds only)
  - `ins` / `del` skip lists
  - Two thresholds: `t_gpu` (from Week 1) and `t_flush` (tuned in Week 12)
- **Router: `search(keys)`**
  - GPU path iff `keys.size() >= t_gpu`, otherwise CPU path
  - **CPU path:** Week 10's `searchOne` loop over threads
  - **GPU path:**
    - Resolve buffered keys on the CPU first (each query checked against `del`/`ins`; decided queries are answered immediately)
    - Pack only the *undecided* keys into a dense device query array
    - Run the Week 1 kernel over `d_main`
    - Scatter the answers back
  - Packing matters: the GPU never sees stale data, because anything the buffers already decide never reaches it
- **Flush**
  - Triggered when the estimated buffered count (`bufSize`, incremented per batch) reaches `t_flush`
  - Drain both skip lists with the existing `toVector()` (level-0 walk, already sorted), then de-duplicate
  - Merge as `main = (main ∪ ins) ∖ del`
    - CUDA builds: `thrust::set_union` then `thrust::set_difference` (data already on the device)
    - CPU builds: `std::set_union` / `std::set_difference`
  - Set semantics fall out for free:
    - re-inserted keys survive via the union
    - deleted keys vanish via the difference
    - duplicates collapse
  - Copy the result back to `h_main`, then empty both buffers by removing exactly the drained keys
  - Flushing is sequential with respect to transactions (no batch runs concurrently with it), so draining and clearing need no extra synchronization
- **Driver / `main()`**
  - 60 random transactions:
    - 60% search (batch sizes 100–8000, so *both* router branches fire)
    - 20% insert
    - 20% delete
  - Every search is verified element-wise against a reference `std::set` maintained alongside
  - After the stream, a final `flush()` plus three assertions:
    - `ins` is empty
    - `del` is empty
    - `h_main` exactly equals the reference set (same size *and* same elements; catches both lost inserts and surviving deletes)

### How to Run

```bash
make hybrid
```

- Expected output: `HybridStore: 60 random transactions verified vs std::set ... OK`
- Counts of CPU- vs GPU-routed batches are printed too; sanity-check that both branches actually fired
- Tune `tGpu` / `tFlush` in `main()` with the numbers from Week 1 and Week 12

---

## Week 12: Mixed Workloads, T_flush Tuning, Report

**Goal:** turn the working store into a result: how does the hybrid compare against CPU-only designs on realistic mixes, and what buffer size best trades search slowdown against flush cost?

### Approach

- **Three designs run the *same pre-generated* transaction stream** (same seed, same keys), so timing differences come from the data structure, not luck of the draw
  - **(A) Hybrid:** sorted `main_` + skip-list buffers + flush (CUDA parts excluded; this benchmark is about the buffering/flush trade-off, which is device-independent)
  - **(B) Lock-free skip list alone** holding the full set (CPU-only "just use our best concurrent structure" baseline)
  - **(C) Coarse-lock ordered set:** `std::set` + one mutex (the "naive correct" baseline)
- **Two workload mixes**
  - **90% search / 10% update (read-heavy):** e.g. serving lookups, where the hybrid's O(log n) array search should shine
  - **50% / 50% (write-heavy):** buffers fill fast and flush cost dominates
  - Each stream: 40 transactions of 2000 keys over a 100K base set
- **`T_flush` sweep (2K → 80K on the 90/10 mix)**
  - Tiny `T_flush`: flushes constantly, merge cost dominates, buffers never slow searches
  - Huge `T_flush`: rarely flushes, searches pay `del` + `ins` lookups per query plus a giant occasional merge
  - The minimum of that U-curve is the tuned `T_flush`; write it back into `HybridStore.cu`'s `main()` before the final demo
- **Report material**
  - Week 1 break-even table (the headline number)
  - The two workload rows (hybrid vs both baselines)
  - The sweep rows (justification for the chosen `T_flush`)
  - Together they tell the full story: when the GPU wins, when buffering wins, and what the knobs are

### How to Run

```bash
make benchHybrid
```

- Expected output: timing table for the three designs + one line per `T_flush` value
- All numbers are machine-dependent: re-run on the lab machine and paste fresh tables into the README/report
- Do **not** quote the CPU-emulated numbers

## Latest benchmark run

The graph and CSV files are generated with:

```bash
make graph
```

`benchmark_results.png` is the graph. `benchmark_results.csv` contains the mixed-workload and `T_flush` results. The GPU search data is written separately to `gpu_search_results.csv`.

### GPU search results

The measured batch sizes were `1, 10, 100, 1K, 10K, 100K, 1M`. Times are in milliseconds.

| Batch size | CPU-1T | CPU-4T | GPU total | GPU kernel | H2D | D2H |
|---:|---:|---:|---:|---:|---:|---:|
| 1 | 0.000 | 0.138 | 0.294 | 0.030 | 0.121 | 0.016 |
| 10 | 0.002 | 0.271 | 0.423 | 0.034 | 0.241 | 0.011 |
| 100 | 0.014 | 0.110 | 0.447 | 0.034 | 0.249 | 0.010 |
| 1,000 | 0.138 | 0.170 | 0.204 | 0.034 | 0.014 | 0.012 |
| 10,000 | 1.215 | 0.568 | 0.569 | 0.146 | 0.257 | 0.015 |
| 100,000 | 11.510 | 3.458 | 1.776 | 1.118 | 0.186 | 0.053 |
| 1,000,000 | 113.725 | 30.377 | 10.613 | 7.888 | 1.310 | 0.400 |

For the tested batch sizes, `T_gpu` is approximately `100,000`, since this is the first batch where the GPU total is lower than CPU-4T. The timings are already very close at `10,000` queries, but the GPU is still slightly slower at that point.

### Mixed workload results

| Workload | Hybrid | Lock-free | Coarse |
|---|---:|---:|---:|
| 90% search / 10% update | 7.6 ms | 218.6 ms | 15.3 ms |
| 50% search / 50% update | 24.6 ms | 225.3 ms | 10.0 ms |

### `T_flush` sweep

| `T_flush` | Hybrid time |
|---:|---:|
| 2,000 | 6.3 ms |
| 8,000 | 7.7 ms |
| 20,000 | 7.3 ms |
| 80,000 | 7.5 ms |

These timings are from one run and can change with machine load and GPU state.
