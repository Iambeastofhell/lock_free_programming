// Week 1: GPU bulk binary search over a sorted array (+ CPU baselines).
//
// Compiles BOTH ways:
//   - On the lab machine with CUDA :  nvcc -O2 -std=c++17 GpuSearch.cu -o gpuSearch
//   - On a machine without GPU     :  g++ -O2 -std=c++17 -x c++ GpuSearch.cu -o gpuSearch
//     (the "GPU" path is then emulated on the CPU so correctness can still be tested).
//
// The benchmark sweeps search batch sizes 1..1M and reports throughput for:
//   CPU-1 thread, CPU-N threads, GPU (incl. copies), GPU kernel-only.
// The batch size where GPU-incl-copies overtakes CPU is T_gpu (see CHANGELOG.md).

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <numeric>
#include <random>
#include <thread>
#include <vector>

#ifdef __CUDACC__
#include <cuda_runtime.h>
#define HAVE_CUDA 1
#else
#define HAVE_CUDA 0
#endif

// ---------------- GPU kernel (real under nvcc, emulated otherwise) ----------------
#if HAVE_CUDA
__global__ void binarySearchKernel(const int* d_main, int n,
                                   const int* d_queries, char* d_out, int m) {
    int i = blockIdx.x * blockDim.x + threadIdx.x;
    if (i >= m) return;
    int key = d_queries[i];
    int lo = 0, hi = n - 1, found = 0;
    while (lo <= hi) {
        int mid = lo + (hi - lo) / 2;
        if (d_main[mid] == key) { found = 1; break; }
        else if (d_main[mid] < key) lo = mid + 1;
        else hi = mid - 1;
    }
    d_out[i] = (char)found;
}
#endif

struct GpuArray {
#if HAVE_CUDA
    int* d_main = nullptr;
    int n = 0;
    void upload(const std::vector<int>& h) {
        if (d_main) cudaFree(d_main);
        n = (int)h.size();
        cudaMalloc(&d_main, sizeof(int) * n);
        cudaMemcpy(d_main, h.data(), sizeof(int) * n, cudaMemcpyHostToDevice);
    }
    // Full timed GPU bulk search (copies + kernel + copy-back).
    // Splits timing into h2d / kernel / d2h milliseconds.
    void search(const std::vector<int>& queries, std::vector<char>& out,
                double& ms_h2d, double& ms_kernel, double& ms_d2h) {
        int m = (int)queries.size();
        out.resize(m);
        int *d_q = nullptr; char* d_o = nullptr;
        cudaMalloc(&d_q, sizeof(int) * m);
        cudaMalloc(&d_o, sizeof(char) * m);
        auto t0 = std::chrono::high_resolution_clock::now();
        cudaMemcpy(d_q, queries.data(), sizeof(int) * m, cudaMemcpyHostToDevice);
        cudaDeviceSynchronize();
        auto t1 = std::chrono::high_resolution_clock::now();
        int blk = 256, grid = (m + blk - 1) / blk;
        binarySearchKernel<<<grid, blk>>>(d_main, n, d_q, d_o, m);
        cudaDeviceSynchronize();
        auto t2 = std::chrono::high_resolution_clock::now();
        cudaMemcpy(out.data(), d_o, sizeof(char) * m, cudaMemcpyDeviceToHost);
        auto t3 = std::chrono::high_resolution_clock::now();
        ms_h2d    = std::chrono::duration<double, std::milli>(t1 - t0).count();
        ms_kernel = std::chrono::duration<double, std::milli>(t2 - t1).count();
        ms_d2h    = std::chrono::duration<double, std::milli>(t3 - t2).count();
        cudaFree(d_q); cudaFree(d_o);
    }
    ~GpuArray() { if (d_main) cudaFree(d_main); }
#else
    // CPU emulation of the GPU path: same one-thread-per-query binary search,
    // just run on the host. Lets us test correctness without CUDA.
    std::vector<int> main_;
    void upload(const std::vector<int>& h) { main_ = h; }
    void search(const std::vector<int>& queries, std::vector<char>& out,
                double& ms_h2d, double& ms_kernel, double& ms_d2h) {
        int m = (int)queries.size();
        out.resize(m);
        auto t0 = std::chrono::high_resolution_clock::now();
        // (emulated h2d copy)
        auto t1 = std::chrono::high_resolution_clock::now();
        for (int i = 0; i < m; i++)
            out[i] = std::binary_search(main_.begin(), main_.end(), queries[i]);
        auto t2 = std::chrono::high_resolution_clock::now();
        // (emulated d2h copy ~ free)
        auto t3 = std::chrono::high_resolution_clock::now();
        ms_h2d = ms_d2h = 1e-9;
        ms_kernel = std::chrono::duration<double, std::milli>(t2 - t1).count();
        (void)t0; (void)t3;
    }
#endif
};

// ---------------- CPU baselines ----------------
static void cpuSearch1T(const std::vector<int>& main_, const std::vector<int>& q,
                        std::vector<char>& out) {
    out.resize(q.size());
    for (size_t i = 0; i < q.size(); i++)
        out[i] = std::binary_search(main_.begin(), main_.end(), q[i]);
}

static void cpuSearchNT(const std::vector<int>& main_, const std::vector<int>& q,
                        std::vector<char>& out, int nthreads) {
    out.resize(q.size());
    std::vector<std::thread> ts;
    size_t chunk = (q.size() + nthreads - 1) / nthreads;
    for (int t = 0; t < nthreads; t++) {
        size_t lo = t * chunk, hi = std::min(lo + chunk, q.size());
        if (lo >= hi) break;
        ts.emplace_back([&, lo, hi] {
            for (size_t i = lo; i < hi; i++)
                out[i] = std::binary_search(main_.begin(), main_.end(), q[i]);
        });
    }
    for (auto& th : ts) th.join();
}

static double msSince(std::chrono::high_resolution_clock::time_point t0) {
    return std::chrono::duration<double, std::milli>(
               std::chrono::high_resolution_clock::now() - t0).count();
}

// ---------------- driver ----------------
int main(int argc, char** argv) {
    bool csv = argc > 1 && std::strcmp(argv[1], "--csv") == 0;
    const int N = 1 << 20;                 // sorted main array: 0..N-1
    std::vector<int> main_(N);
    std::iota(main_.begin(), main_.end(), 0);

    std::mt19937 rng(42);
    std::uniform_int_distribution<int> dist(-N / 10, N + N / 10); // some misses

    GpuArray gpu;
    gpu.upload(main_);

    // --- correctness: GPU path must agree with std::binary_search ---
    {
        std::vector<int> q(5000);
        for (auto& x : q) x = dist(rng);
        std::vector<char> ref, got;
        cpuSearch1T(main_, q, ref);
        double a, b, c;
        gpu.search(q, got, a, b, c);
        int bad = 0;
        for (size_t i = 0; i < q.size(); i++) bad += (ref[i] != got[i]);
        if (!csv) {
            printf("[correctness] mismatches vs std::binary_search: %d / %zu  %s\n",
                   bad, q.size(), bad == 0 ? "OK" : "FAIL");
        }
        if (bad) return 1;
    }

    // --- throughput vs batch size ---
    if (csv) {
        printf("batch,cpu_1t_ms,cpu_4t_ms,gpu_total_ms,gpu_kernel_ms,gpu_h2d_ms,gpu_d2h_ms\n");
    } else {
        printf("\nBatch      CPU-1T        CPU-4T        GPU(total)    GPU(kernel)   GPU h2d+d2h\n");
        printf("--------------------------------------------------------------------------------\n");
    }
    const int nthreads = 4;
    for (int m : {1, 10, 100, 1000, 10000, 100000, 1000000}) {
        std::vector<int> q(m);
        for (auto& x : q) x = dist(rng);
        std::vector<char> out;

        auto t0 = std::chrono::high_resolution_clock::now();
        cpuSearch1T(main_, q, out);
        double t1 = msSince(t0);

        t0 = std::chrono::high_resolution_clock::now();
        cpuSearchNT(main_, q, out, nthreads);
        double tN = msSince(t0);

        double h2d, kern, d2h;
        t0 = std::chrono::high_resolution_clock::now();
        gpu.search(q, out, h2d, kern, d2h);
        double tG = msSince(t0);

        if (csv) {
            printf("%d,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f\n",
                   m, t1, tN, tG, kern, h2d, d2h);
        } else {
            printf("%7d  %8.3f ms  %8.3f ms  %8.3f ms  %8.3f ms  %8.3f ms%s\n",
                   m, t1, tN, tG, kern, h2d + d2h,
#if !HAVE_CUDA
                   "   (CPU-emulated GPU)"
#else
                   ""
#endif
            );
        }
    }
#if !HAVE_CUDA
    if (!csv) {
        printf("\nNOTE: built without CUDA, GPU column is CPU-emulated (kernel logic only).\n"
               "On the RTX 3050 build with nvcc; T_gpu ~= batch size where GPU(total) < CPU-4T.\n");
    }
#endif
    if (!csv) printf("DONE\n");
    return 0;
}
