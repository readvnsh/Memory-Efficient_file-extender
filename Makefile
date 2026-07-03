## Makefile for the Versioned File Indexer
##
## Targets:
##   make            build the analyzer binary into build/
##   make test       build, then run the smoke test suite
##   make clean      remove build artifacts

CXX       ?= g++
CXXFLAGS  ?= -std=c++17 -O2 -Wall -Wextra -Iinclude
SRC_DIR   := src
BUILD_DIR := build
TARGET    := $(BUILD_DIR)/analyzer

SOURCES := $(wildcard $(SRC_DIR)/*.cpp)
OBJECTS := $(patsubst $(SRC_DIR)/%.cpp,$(BUILD_DIR)/%.o,$(SOURCES))

.PHONY: all test clean

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CXX) $(CXXFLAGS) -o $@ $^

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.cpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -c -o $@ $<

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

test: all
	./tests/run_smoke_tests.sh

clean:
	rm -rf $(BUILD_DIR)
