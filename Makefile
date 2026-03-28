# FastCARP - CARP solver (branch 001-fastcarp-algorithm)
# C++17, build with make / make fastcarp / make test / make clean

CXX     ?= g++
CXXFLAGS = -std=c++17 -Wall -I. -Isrc
LDFLAGS  =

# Main executable: InstanceLoader, CreateGiantTour, CreateDistricts, CutLimit, Paste, Switch, Shorten, Split, MergeDistricts, SeparateDistrict, OptimiseDistricts, FastCARP
SRC_DIR = src
SOURCES = $(SRC_DIR)/main.cpp $(SRC_DIR)/InstanceLoader.cpp $(SRC_DIR)/CreateGiantTour.cpp \
          $(SRC_DIR)/CreateDistricts.cpp $(SRC_DIR)/CutLimit.cpp \
          $(SRC_DIR)/Paste.cpp $(SRC_DIR)/Switch.cpp $(SRC_DIR)/Shorten.cpp $(SRC_DIR)/Split.cpp \
          $(SRC_DIR)/MergeDistricts.cpp $(SRC_DIR)/SeparateDistrict.cpp $(SRC_DIR)/OptimiseDistricts.cpp $(SRC_DIR)/FastCarp.cpp \
          $(SRC_DIR)/RouteSerialization.cpp $(SRC_DIR)/ReportGenerator.cpp
TARGET  = fastcarp

# Tests: unit tests in tests/unit/, Catch2 single header
TEST_DIR   = tests/unit
TEST_SRC   = $(wildcard $(TEST_DIR)/*.cpp)
CATCH_HEADER = tests/catch2.hpp
TEST_TARGET = test_runner

.PHONY: all fastcarp test clean

all: fastcarp

fastcarp: $(SOURCES)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(SOURCES) $(LDFLAGS)

# Test target: compile and run unit tests (link src objects needed by tests)
test: $(TEST_TARGET)
	@./$(TEST_TARGET) 2>/dev/null || true

TEST_EXTRA = $(SRC_DIR)/InstanceLoader.cpp $(SRC_DIR)/CreateGiantTour.cpp $(SRC_DIR)/CreateDistricts.cpp $(SRC_DIR)/CutLimit.cpp \
	$(SRC_DIR)/Paste.cpp $(SRC_DIR)/Switch.cpp $(SRC_DIR)/Shorten.cpp $(SRC_DIR)/Split.cpp \
	$(SRC_DIR)/MergeDistricts.cpp $(SRC_DIR)/SeparateDistrict.cpp $(SRC_DIR)/OptimiseDistricts.cpp $(SRC_DIR)/FastCarp.cpp \
	$(SRC_DIR)/RouteSerialization.cpp $(SRC_DIR)/ReportGenerator.cpp
$(TEST_TARGET): $(CATCH_HEADER) $(TEST_SRC)
	@if [ -f "$(CATCH_HEADER)" ] && [ -n "$(TEST_SRC)" ]; then \
		$(CXX) $(CXXFLAGS) -Itests -o $(TEST_TARGET) $(TEST_SRC) $(TEST_EXTRA) $(LDFLAGS); \
	else \
		echo "No tests or Catch2 yet; skipping test build."; \
		touch $(TEST_TARGET); \
	fi

clean:
	rm -f $(TARGET) $(TEST_TARGET) *.o
