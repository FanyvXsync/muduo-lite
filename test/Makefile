all: client1
client:client1.cc
	g++ -std=c++11 $^ -o $@ -lpthread;

.PHONY:clean
clean:
	rm -f client server