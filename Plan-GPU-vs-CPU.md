# CPU-GPU Hybrid Ordered Set: Simplified 4-Week Plan

## 1. Idea in one paragraph

We keep a big set of integer keys on the GPU as a plain sorted array. Bulk searches run on the GPU (one thread per query, binary search). Inserts and deletes are not applied to the GPU array directly. They are collected on the CPU in small buffers, and when the buffers reach a threshold they are merged into the sorted GPU array. Small batches are answered on the CPU, and large batches go to the GPU. The GPU-vs-CPU break-even batch size is the main thing we measure.

There is no GPU skip list in this design. The GPU side is just a sorted array, which is the easiest structure to search and merge on a GPU. On the CPU side we reuse our existing lock-free skip list as the write buffer, so the earlier weeks' work is still used. (If you would prefer no skip lists anywhere, we can replace the buffer with a plain sorted vector or `std::set`.)

## 2. Terms

* **Transaction:** a batch of operations of one type: bulk search, bulk insert, or bulk delete. Transactions are processed one after another, and the operations inside one transaction are independent of each other.
* **Router:** decides CPU or GPU for a search transaction based on batch size.
* **Threshold `T_gpu`:** the smallest search batch that is faster on the GPU (measured in week 1).
* **Threshold `T_flush`:** how big the buffers may grow before we merge them into the GPU array (tuned in week 3-4).

## 3. Design

```text
                         transactions
                              |
                              v
                           Router
                              |
             +----------------+----------------+
             |                                 |
      search, small                    search, large
             |                                 |
             v                                 v
    CPU binary search                 GPU binary search
    on host copy                     (sorted array on GPU)
             |                                 |
             +----------------+----------------+
                              |
                              v
                    apply buffer answers

        insert / delete
              |
              v
    +-----------------------------+
    | CPU buffers                 |
    |                             |
    | ins = keys to add           |
    | del = keys to remove        |
    |                             |
    | lock-free skip lists        |
    +-------------+---------------+
                  |
                  | size >= T_flush
                  v
             GPU flush
                  |
                  v
      main = (main U ins) \ del
```

### Data

| Where      | What                                                                              |
| ---------- | --------------------------------------------------------------------------------- |
| GPU        | `d_main`: sorted array of ints                                                    |
| CPU (host) | `h_main`: mirror of the same sorted array (so small searches never touch the GPU) |
| CPU        | `ins`: lock-free skip list of keys added since last flush                         |
| CPU        | `del`: lock-free skip list of keys deleted since last flush                       |

### Operations

* **Insert(k):** remove `k` from `del` if present, then insert into `ins`. CPU threads do this in parallel for the batch.
* **Delete(k):** remove `k` from `ins` if present, then insert into `del`.
* **Search(k):**

  1. If `k` is in `del` -> not found.
  2. Else if `k` is in `ins` -> found.
  3. Else look in `main` (GPU binary search for large batches, host binary search for small ones).
* **Flush:** both buffers are already sorted (level 0 of the skip list), so we copy them to the GPU and compute:
  `main = set_difference(set_union(main, ins), del)`
  using two Thrust calls. Then copy the result back to `h_main` and empty the buffers.

Because transactions run one at a time, the buffers are not being modified while a search transaction runs. That keeps the design simple and correct.

## 4. What we will measure

1. **Search throughput vs batch size**, for:

   * CPU 1 thread
   * CPU 4 threads
   * GPU including copies
   * GPU kernel only

   Batch sizes:

   `1, 10, 100, 1K, 10K, 100K, 1M`

   This gives **`T_gpu`**.

2. **Time split for a GPU search:**

   * copy to GPU
   * kernel
   * copy back

3. **Flush cost** vs buffer size, and search slowdown as buffers grow. This gives **`T_flush`**.

4. **Mixed workloads:** random streams of transactions, e.g. 90% search / 10% update and 50/50. We compare the hybrid against:

   * CPU-only (lock-free skip list alone)
   * coarse-lock skip list

5. **Correctness:** after random transaction sequences, compare every search result against `std::set`.

## 5. Four-week plan

| Week  | Work                                                                                                                                                     | Deliverable                                               |
| ----- | -------------------------------------------------------------------------------------------------------------------------------------------------------- | --------------------------------------------------------- |
| **1** | Get a GPU and `nvcc` working. Write the GPU binary-search kernel plus a host binary search. Check against `std::binary_search`. Benchmark vs batch size. | `GpuSearch.cu`, break-even table and chart -> **`T_gpu`** |
| **2** | CPU buffers (`ins`, `del`) using our lock-free skip list. Bulk insert/delete transactions. Combined search (buffer, then main). Test vs `std::set`.      | Correct buffered store on the CPU                         |
| **3** | Flush with Thrust (`set_union`, `set_difference`). Router with both thresholds. Random transaction-stream driver.                                        | Full hybrid, all results verified against `std::set`      |
| **4** | Benchmarks: tune `T_flush`, mixed workloads vs CPU-only baselines. Charts. README text and short report. Buffer for problems.                            | Final results, README section, demo                       |

**If we fall behind:** week 1 alone (GPU search plus threshold analysis) is already a meaningful result, and the buffering and flush in weeks 2-3 sit on top of it.

## 6. Planned files and commands

| File                    | Purpose                                                         |
| ----------------------- | --------------------------------------------------------------- |
| `GpuSearch.cu`          | Week 1 benchmark: GPU vs CPU bulk search                        |
| `HybridStore.cu`        | Hybrid structure, router, flush, transaction driver and tests   |
| `SkipList_LockFree.hpp` | Existing, reused for the buffers (with the `toVector()` method) |

```bash
make gpuSearch    # week 1 benchmark
make hybrid       # full hybrid demo, tests and benchmark
```


## 7. Questions for you

1. Is it acceptable that the **GPU side is a sorted array** (binary search) instead of a skip list?

2. Is a **transaction** = one batch of a single operation type, run one after another, the right meaning?

3. Should deletes be **buffered and applied at flush time** (our design), or applied immediately?

4. What should the final result focus on: the thresholds, the mixed-workload comparison, or both?
