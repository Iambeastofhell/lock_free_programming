// Week 3: full hybrid store — router + flush + random transaction-stream
// driver.
//
//   Small search batch -> CPU binary search on host mirror (h_main).
//   Large search batch -> GPU binary search on d_main (one thread per query).
//   Insert/delete batches -> buffered in lock-free skip lists (ins/del).
//   Flush when ins+del size >= T_flush:
//       main = set_difference(set_union(main, ins), del)
//     (Thrust on GPU builds, std::set_union/set_difference on CPU builds.)
//
// Compiles both with nvcc (CUDA) and g++ -x c++ (CPU-only test mode).

#include <algorithm>
#include <cstdio>
#include <functional>
#include <numeric>
#include <random>
#include <set>
#include <thread>
#include <vector>

#include "BufferedStore.hpp" // reuse search/insert/delete batch logic + skip lists

#ifdef __CUDACC__
#include <cuda_runtime.h>
#include <thrust/device_vector.h>
#include <thrust/set_operations.h>
#include <thrust/sort.h>
#define HAVE_CUDA 1
// GPU binary-search kernel (same as Week 1).
__global__ void hybridSearchKernel(const int *d_main, int n, const int *d_q,
                                   char *d_o, int m) {
  int i = blockIdx.x * blockDim.x + threadIdx.x;
  if (i >= m)
    return;
  int key = d_q[i], lo = 0, hi = n - 1, found = 0;
  while (lo <= hi) {
    int mid = lo + (hi - lo) / 2;
    if (d_main[mid] == key) {
      found = 1;
      break;
    } else if (d_main[mid] < key)
      lo = mid + 1;
    else
      hi = mid - 1;
  }
  d_o[i] = (char)found;
}
#else
#define HAVE_CUDA 0
#endif

enum class OpType { SEARCH, INSERT, DELETE };
struct Transaction {
  OpType op;
  std::vector<int> keys;
};

class HybridStore {
public:
  std::vector<int> h_main;   // host mirror of the sorted array
  LockFreeSkipList ins, del; // write buffers
  size_t t_gpu;              // search batch size at/above which we use the GPU
  size_t t_flush;            // flush when ins+del estimated size >= this
  size_t bufSize = 0; // estimated buffered keys (insert adds, flush resets)
  int nthreads = 4;
#if HAVE_CUDA
  thrust::device_vector<int> d_main;
#endif

  HybridStore(std::vector<int> sortedMain, size_t tGpu, size_t tFlush,
              int nt = 4)
      : h_main(std::move(sortedMain)), t_gpu(tGpu), t_flush(tFlush),
        nthreads(nt) {
#if HAVE_CUDA
    d_main = h_main;
#endif
  }

  bool searchOne(int k) {
    if (del.contains(k))
      return false;
    if (ins.contains(k))
      return true;
    return std::binary_search(h_main.begin(), h_main.end(), k);
  }

  void searchCpu(const std::vector<int> &q, std::vector<char> &out) {
    out.resize(q.size());
    BufferedStore::parallelFor(q.size(), nthreads, [&](size_t lo, size_t hi) {
      for (size_t i = lo; i < hi; i++)
        out[i] = searchOne(q[i]);
    });
  }

  void searchGpu(const std::vector<int> &q, std::vector<char> &out) {
#if HAVE_CUDA
    // 1) resolve buffered keys on CPU, 2) bulk-search the rest on GPU, 3)
    // combine.
    out.resize(q.size());
    std::vector<int> need;
    need.reserve(q.size());
    std::vector<int> idx(
        q.size(), -1); // query pos -> position in `need`, or -2/-3 decided
    for (size_t i = 0; i < q.size(); i++) {
      if (del.contains(q[i])) {
        out[i] = 0;
        idx[i] = -2;
      } else if (ins.contains(q[i])) {
        out[i] = 1;
        idx[i] = -3;
      } else {
        idx[i] = (int)need.size();
        need.push_back(q[i]);
      }
    }
    if (!need.empty()) {
      thrust::device_vector<int> d_q = need;
      thrust::device_vector<char> d_o(need.size());
      int blk = 256, grid = ((int)need.size() + blk - 1) / blk;
      hybridSearchKernel<<<grid, blk>>>(
          thrust::raw_pointer_cast(d_main.data()), (int)d_main.size(),
          thrust::raw_pointer_cast(d_q.data()),
          thrust::raw_pointer_cast(d_o.data()), (int)need.size());
      cudaDeviceSynchronize();
      std::vector<char> tmp(need.size());
      thrust::copy(d_o.begin(), d_o.end(), tmp.begin());
      for (size_t i = 0; i < q.size(); i++)
        if (idx[i] >= 0)
          out[i] = tmp[idx[i]];
    }
#else
    searchCpu(q, out); // no CUDA here: same logic, CPU bulk search
#endif
  }

  // Router: small batches stay on CPU, large ones go to the GPU.
  void search(const std::vector<int> &q, std::vector<char> &out,
              bool &usedGpu) {
    usedGpu = (q.size() >= t_gpu);
    if (usedGpu)
      searchGpu(q, out);
    else
      searchCpu(q, out);
  }

  void insertBatch(const std::vector<int> &keys) {
    BufferedStore::parallelFor(keys.size(), nthreads,
                               [&](size_t lo, size_t hi) {
                                 for (size_t i = lo; i < hi; i++) {
                                   del.remove(keys[i]);
                                   ins.insert(keys[i]);
                                 }
                               });
    bufSize += keys.size();
    maybeFlush();
  }

  void deleteBatch(const std::vector<int> &keys) {
    BufferedStore::parallelFor(keys.size(), nthreads,
                               [&](size_t lo, size_t hi) {
                                 for (size_t i = lo; i < hi; i++) {
                                   ins.remove(keys[i]);
                                   del.insert(keys[i]);
                                 }
                               });
    bufSize += keys.size();
    maybeFlush();
  }

  void maybeFlush() {
    if (bufSize >= t_flush)
      flush();
  }

  // main = (main U ins) \ del ; then clear buffers.
  void flush() {
    std::vector<int> vIns = ins.toVector(), vDel = del.toVector();
    std::sort(vIns.begin(), vIns.end());
    vIns.erase(std::unique(vIns.begin(), vIns.end()), vIns.end());
    std::sort(vDel.begin(), vDel.end());
    vDel.erase(std::unique(vDel.begin(), vDel.end()), vDel.end());
#if HAVE_CUDA
    thrust::device_vector<int> d_ins = vIns, d_del = vDel,
                               d_tmp(h_main.size() + vIns.size());
    auto e1 = thrust::set_union(d_main.begin(), d_main.end(), d_ins.begin(),
                                d_ins.end(), d_tmp.begin());
    thrust::device_vector<int> d_res(h_main.size() + vIns.size());
    auto e2 = thrust::set_difference(d_tmp.begin(), e1, d_del.begin(),
                                     d_del.end(), d_res.begin());
    d_res.resize(e2 - d_res.begin());
    d_main = d_res;
    h_main.resize(d_res.size());
    thrust::copy(d_res.begin(), d_res.end(), h_main.begin());
#else
    std::vector<int> tmp;
    tmp.reserve(h_main.size() + vIns.size());
    std::set_union(h_main.begin(), h_main.end(), vIns.begin(), vIns.end(),
                   std::back_inserter(tmp));
    std::vector<int> res;
    res.reserve(tmp.size());
    std::set_difference(tmp.begin(), tmp.end(), vDel.begin(), vDel.end(),
                        std::back_inserter(res));
    h_main.swap(res);
#endif
    // empty the buffers (buffers idle during flush: transactions are
    // sequential)
    for (int k : vIns)
      ins.remove(k);
    for (int k : vDel)
      del.remove(k);
    bufSize = 0;
  }

  // Run one transaction; for SEARCH also verify against `ref` if given.
  bool run(const Transaction &t, const std::set<int> *ref = nullptr) {
    if (t.op == OpType::INSERT) {
      insertBatch(t.keys);
      return true;
    }
    if (t.op == OpType::DELETE) {
      deleteBatch(t.keys);
      return true;
    }
    bool usedGpu = false;
    std::vector<char> got;
    search(t.keys, got, usedGpu);
    if (!ref)
      return true;
    for (size_t i = 0; i < t.keys.size(); i++)
      if (got[i] != (char)ref->count(t.keys[i]))
        return false;
    return true;
  }
};

// Self-test driver (also used as the Week-3 deliverable demo).
int main() {
  const int N = 100000;
  std::vector<int> main_(N);
  std::iota(main_.begin(), main_.end(), 0);

  HybridStore store(main_, /*tGpu=*/5000, /*tFlush=*/5000, 4);
  std::set<int> ref(main_.begin(), main_.end());

  std::mt19937 rng(123);
  std::uniform_int_distribution<int> keys(-N / 2, 2 * N);
  std::uniform_int_distribution<int> batchSz(100, 8000);
  std::uniform_real_distribution<double> pick(0, 1);

  int gpuTxns = 0, cpuTxns = 0;
  for (int step = 0; step < 60; step++) {
    double p = pick(rng);
    Transaction t;
    t.keys.resize(batchSz(rng));
    for (auto &x : t.keys)
      x = keys(rng);
    if (p < 0.6) {
      t.op = OpType::SEARCH;
      bool usedGpu = false;
      std::vector<char> got;
      store.search(t.keys, got, usedGpu);
      usedGpu ? gpuTxns++ : cpuTxns++;
      for (size_t i = 0; i < t.keys.size(); i++)
        if (got[i] != (char)ref.count(t.keys[i])) {
          printf("step %d: SEARCH mismatch. FAIL\n", step);
          return 1;
        }
    } else if (p < 0.8) {
      t.op = OpType::INSERT;
      store.insertBatch(t.keys);
      for (int x : t.keys)
        ref.insert(x);
    } else {
      t.op = OpType::DELETE;
      store.deleteBatch(t.keys);
      for (int x : t.keys)
        ref.erase(x);
    }
  }
  store.flush();
  // final full check of main_ (+ empty buffers) vs ref
  {
    std::vector<int> rest = store.ins.toVector();
    if (!rest.empty()) {
      printf("ins buffer not empty after flush. FAIL\n");
      return 1;
    }
    rest = store.del.toVector();
    if (!rest.empty()) {
      printf("del buffer not empty after flush. FAIL\n");
      return 1;
    }
    std::set<int> gotMain(store.h_main.begin(), store.h_main.end());
    if (gotMain != ref || store.h_main.size() != ref.size()) {
      printf("final main array != std::set. FAIL\n");
      return 1;
    }
  }
  printf("HybridStore: 60 random transactions verified vs std::set "
         "(cpu=%d gpu=%d). OK%s\n",
         cpuTxns, gpuTxns,
#if !HAVE_CUDA
         " [CPU-only build: GPU path emulated]"
#else
         ""
#endif
  );
  return 0;
}
