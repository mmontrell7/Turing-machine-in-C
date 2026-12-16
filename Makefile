CXX      ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra

tm_sim: tm_sim.cpp
	$(CXX) $(CXXFLAGS) -o $@ $<

run: tm_sim
	./tm_sim

clean:
	rm -f tm_sim

.PHONY: run clean
