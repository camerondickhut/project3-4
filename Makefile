# CS 201 Project #3/#4 - Nota Hospital Simulation
#
#   make        build the simulation
#   make run    build and run it
#   make test   build and run the B-Tree tests
#   make clean  remove build products
#
# Requires SFML 3 and a C++17 compiler. On macOS with Homebrew SFML is
# found automatically; on Linux the system paths are used.

CXX      = g++
CXXFLAGS = -std=c++17 -O2 -Wall -Wextra
LDLIBS   = -lsfml-graphics -lsfml-window -lsfml-system

# Pick up a Homebrew SFML if there is one (macOS).
BREW_SFML := $(shell brew --prefix sfml 2>/dev/null)
ifneq ($(BREW_SFML),)
CXXFLAGS += -I$(BREW_SFML)/include
LDFLAGS  += -L$(BREW_SFML)/lib -Wl,-rpath,$(BREW_SFML)/lib
endif

SRC_DIR = src
BUILD   = build

# Everything except the test program builds into the simulation.
SIM_SRCS  = $(SRC_DIR)/main.cpp $(SRC_DIR)/hospital.cpp $(SRC_DIR)/views.cpp \
            $(SRC_DIR)/data_loader.cpp $(SRC_DIR)/indexed_pq.cpp
SIM_OBJS  = $(SIM_SRCS:$(SRC_DIR)/%.cpp=$(BUILD)/%.o)
TEST_SRCS = $(SRC_DIR)/btree_test.cpp
TEST_OBJS = $(TEST_SRCS:$(SRC_DIR)/%.cpp=$(BUILD)/%.o)

HEADERS = $(wildcard $(SRC_DIR)/*.h)

all: hospital

hospital: $(SIM_OBJS)
	$(CXX) $(CXXFLAGS) $(LDFLAGS) -o $@ $^ $(LDLIBS)

# The test program does not use SFML, so it links without it.
btree_test: $(TEST_OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^

$(BUILD)/%.o: $(SRC_DIR)/%.cpp $(HEADERS) | $(BUILD)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(BUILD):
	mkdir -p $(BUILD)

run: hospital
	./hospital

test: btree_test
	./btree_test

clean:
	rm -rf $(BUILD) hospital btree_test

.PHONY: all run test clean
