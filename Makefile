CXX = g++
CXXFLAGS = -Wall -Wextra -std=c++17
LDFLAGS = -pthread

all:
	$(CXX) $(CXXFLAGS) main.cpp -o simulador $(LDFLAGS)

clean:
	rm -f simulador

.PHONY: all clean
