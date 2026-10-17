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

# ---------------- OELP: CPU-GPU hybrid ordered set (Weeks 1-4) ----------------
# If nvcc exists (lab machine / RTX 3050) the .cu files build with CUDA.
# Otherwise they build with g++ in CPU-emulation mode so correctness can
# still be tested without a GPU. Nothing here needs a GPU to compile/run.
HAVE_NVCC := $(shell command -v nvcc 2>/dev/null)
ifeq ($(HAVE_NVCC),)
CU_CXX = $(CXX) $(CXXFLAGS) -x c++
else
CU_CXX = nvcc -O2 -std=c++17 --expt-extended-lambda -arch=sm_86
endif
gpuSearch:
	$(CU_CXX) GpuSearch.cu -o gpuSearch
	./gpuSearch

bufferedStore:
	$(CXX) $(CXXFLAGS) TestBufferedStore.cpp -o bufferedStore
	./bufferedStore

