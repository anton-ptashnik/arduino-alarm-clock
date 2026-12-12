CXX ?= g++
CXXFLAGS = -std=c++17 -Wall -Wextra -O1 -I.. -Ishim -Ivendor
SRCS = $(wildcard test_*.cpp)
OBJS = $(SRCS:.cpp=.o)
HDRS = $(wildcard ../*.h *.h shim/*.h)

.PHONY: all test clean
all test: run_tests
	./run_tests

run_tests: $(OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^

%.o: %.cpp $(HDRS)
	$(CXX) $(CXXFLAGS) -c -o $@ $<

clean:
	rm -f *.o run_tests
