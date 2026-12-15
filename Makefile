CXX = g++
CXXFLAGS = -std=c++14 -O2 -Wall -Wextra -Iinclude
SRC = $(wildcard src/*.cpp)

knapsack: $(SRC)
	$(CXX) $(CXXFLAGS) $^ -o $@

clean:
	rm -f knapsack