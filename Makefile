coarseGain:
	g++ -std=c++17 -pthread LinkedList_lock.cpp 
	./a.out
fineGrain:
	g++ -std=c++17 -pthread LinkedList_FineGrain.cpp 
	./a.out
skipList:
	g++ -std=c++17 -pthread SkipList_lock.cpp
	./a.out

clean:
	rm -rf a.out
