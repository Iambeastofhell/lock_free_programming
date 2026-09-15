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

compare:
	$(CXX) $(CXXFLAGS) benchmarking.cpp -o compare
	./compare

clean:
	rm -f coarseGain fineGrain skipList skipListFineGrain compare
