CXX = g++
CXXFLAGS = -std=c++17 -pthread

coarseGain:
	$(CXX) $(CXXFLAGS) LinkedList_lock.cpp -o coarseGain
	./coarseGain

fineGrain:
	$(CXX) $(CXXFLAGS) LinkedList_FineGrain.cpp -o fineGrain
	./fineGrain

skipList:
	$(CXX) $(CXXFLAGS) SkipList_lock.cpp -o skipList
	./skipList

benchmark:
	$(CXX) $(CXXFLAGS) benchmarking.cpp -o benchmark
	./benchmark

clean:
	rm -f coarseGain fineGrain skipList benchmark
