CXX := g++
CXXFLAGS := -std=c++17 -O2 -Wall -Wextra -pedantic -I src
BUILD_DIR := build
TARGET := $(BUILD_DIR)/search_engine
TEST_TARGET := $(BUILD_DIR)/search_engine_tests
SRC := src/SearchEngine.cpp src/main.cpp
TEST_SRC := tests/search_engine_tests.cpp src/SearchEngine.cpp

all: $(TARGET)

$(BUILD_DIR):
	@mkdir -p $(BUILD_DIR)

$(TARGET): $(BUILD_DIR) $(SRC)
	$(CXX) $(CXXFLAGS) $(SRC) -o $@

$(TEST_TARGET): $(BUILD_DIR) $(TEST_SRC)
	$(CXX) $(CXXFLAGS) $(TEST_SRC) -o $@

run: $(TARGET)
	./$(TARGET) --path data/sample_docs --query search

test: $(TEST_TARGET)
	./$(TEST_TARGET)

clean:
	rm -rf $(BUILD_DIR)

.PHONY: all run test clean
