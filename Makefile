CXX = g++
CXXFLAGS = -Wall -Wextra -std=c++17
LDLIBS = -lpthread

simulador_so: src/main.cpp src/disco.cpp src/disco.h
	$(CXX) $(CXXFLAGS) src/main.cpp src/disco.cpp -o $@ $(LDLIBS)
