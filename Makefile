MINGW_ROOT ?= C:/MinGW

CXX := $(MINGW_ROOT)/bin/g++.exe
CXXFLAGS := -std=c++17 -g -DGLEW_STATIC -I$(MINGW_ROOT)/include
LDFLAGS := -L$(MINGW_ROOT)/lib
LDLIBS := -lglfw3dll -lglew32s -lopengl32 -lgdi32 -luser32 -lkernel32 -lshell32

TARGETS := gravity_sim.exe gravity_sim_3Dgrid.exe 3D_test.exe

.PHONY: all clean

all: $(TARGETS)

gravity_sim.exe: gravity_sim.cpp
	$(CXX) $(CXXFLAGS) $< -o $@ $(LDFLAGS) $(LDLIBS)

gravity_sim_3Dgrid.exe: gravity_sim_3Dgrid.cpp
	$(CXX) $(CXXFLAGS) $< -o $@ $(LDFLAGS) $(LDLIBS)

3D_test.exe: 3D_test.cpp
	$(CXX) $(CXXFLAGS) $< -o $@ $(LDFLAGS) $(LDLIBS)

clean:
	-del /Q $(TARGETS) 2>nul
