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
