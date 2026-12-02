CXX = g++
CXXFLAGS = -O3 -Wall -std=c++11 -I.

raytracer: main.cpp parser.cpp ppm.cpp
	$(CXX) $(CXXFLAGS) -o raytracer main.cpp parser.cpp ppm.cpp