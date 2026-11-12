CXX = g++
CXXFLAGS = -std=c++17 -pthread -O2

coarseGain:
	$(CXX) $(CXXFLAGS) LinkedList_lock.cpp -o coarseGain
	./coarseGain

fineGrain:
	$(CXX) $(CXXFLAGS) LinkedList_FineGrain.cpp -o fineGrain
	./fineGrain

skipList:
	$(CXX) $(CXXFLAGS) SkipList_lock.cpp -o skipList
	./skipList

skipListFineGrain:
	$(CXX) $(CXXFLAGS) SkipList_FineGrain.cpp -o skipListFineGrain
	./skipListFineGrain

lockFree:
	$(CXX) $(CXXFLAGS) LinkedList_LockFree.cpp -o lockFreeList
	./lockFreeList
	$(CXX) $(CXXFLAGS) SkipList_LockFree.cpp -o lockFreeSkipList
	./lockFreeSkipList

compare:
	$(CXX) $(CXXFLAGS) benchmarking.cpp -o compare
	./compare

urlDedup:
	$(CXX) $(CXXFLAGS) UrlDeduplicator.cpp -o urlDedup
	./urlDedup

decrementalWCC:
	$(CXX) $(CXXFLAGS) DecrementalWCC.cpp -o decrementalWCC
	./decrementalWCC

clean:
	rm -f coarseGain fineGrain skipList skipListFineGrain lockFreeList lockFreeSkipList compare urlDedup
	rm -f gpuSearch bufferedStore hybrid benchHybrid

HAVE_NVCC := $(shell command -v nvcc 2>/dev/null)
ifeq ($(HAVE_NVCC),)
CU_CXX = $(CXX) $(CXXFLAGS) -x c++
else
CU_CXX = nvcc -O2 -std=c++17 --expt-extended-lambda -arch=sm_86
endif

gpuSearch:
	$(CU_CXX) GpuSearch.cu -o gpuSearch
	./gpuSearch

# Week 2: CPU buffered store (lock-free skip-list buffers), verified vs std::set
bufferedStore:
	$(CXX) $(CXXFLAGS) TestBufferedStore.cpp -o bufferedStore
	./bufferedStore

# Week 3: full hybrid (router + flush + random transaction streams), vs std::set
hybrid:
	$(CU_CXX) HybridStore.cu -o hybrid
	./hybrid

# Week 4: mixed-workload benchmarks (hybrid vs lock-free vs coarse baselines)
benchHybrid:
	$(CXX) $(CXXFLAGS) BenchHybrid.cpp -o benchHybrid
	./benchHybrid

graph:
	$(CXX) $(CXXFLAGS) BenchHybrid.cpp -o benchHybrid
	./benchHybrid --csv > benchmark_results.csv
	$(CU_CXX) GpuSearch.cu -o gpuSearch
	./gpuSearch --csv > gpu_search_results.csv
	python3 plot_benchmarks.py benchmark_results.csv gpu_search_results.csv benchmark_results.png
