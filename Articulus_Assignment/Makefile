# Linux / macOS build (Windows users: open Assignment.sln in Visual Studio instead).
# Needs only a C++11 compiler and (for the two GUI programs) freeglut + OpenGL + GLU.
CXX      ?= g++
CXXFLAGS ?= -std=c++11 -O2 -Wall -Wextra
INC      := -IFramework -ICommon
GL       := -lglut -lGLU -lGL

COMMON   := Common/LinearSolver.cpp Common/GridModel.cpp Common/GridMapper.cpp
GUI      := Framework/Canvas.cpp Common/GridCanvas.cpp

all: problem1 problem2 tests

problem1: $(COMMON) $(GUI) Problem1_CircleRasterization/*.cpp
	$(CXX) $(CXXFLAGS) $(INC) -IProblem1_CircleRasterization $^ -o $@ $(GL)

problem2: $(COMMON) $(GUI) Problem2_BestFit/*.cpp
	$(CXX) $(CXXFLAGS) $(INC) -IProblem2_BestFit $^ -o $@ $(GL)

tests: Tests/TestMain.cpp $(COMMON) Problem1_CircleRasterization/CircleRasterizer.cpp \
       Problem2_BestFit/CircleFitter.cpp Problem2_BestFit/EllipseFitter.cpp
	$(CXX) $(CXXFLAGS) $(INC) -IProblem1_CircleRasterization -IProblem2_BestFit $^ -o $@

check: tests
	./tests

clean:
	rm -f problem1 problem2 tests
.PHONY: all check clean
