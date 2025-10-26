# concrete/makefile

# CC = aarch64-linux-gnu-g++
CC = g++
CFLAGS = -std=c++17 -pedantic-errors -Wall -Wextra -fPIC
INCLUDE = -Iinclude -I../framework/include
DEBUG = -g
RELEASE = -DNDEBUG -O3
GD = $(CC) $(CFLAGS) $(DEBUG) $(INCLUDE)
GC = $(CC) $(CFLAGS) $(RELEASE) $(INCLUDE)


# Update the path to the framework library
FRAMEWORK_LIB_DIR = ../framework/bin/debug
FRAMEWORK_LIB = -lframework

LDFLAGS = $(FRAMEWORK_LIB) -L $(FRAMEWORK_LIB_DIR) -lm -L. -Wl,-rpath=$(FRAMEWORK_LIB_DIR)

SRC_DIR = src
TEST_DIR = test
INCLUDE_DIR = include
DEBUG_OBJ_DIR = bin/debug/obj
DEBUG_BIN_DIR = bin/debug
TEST_OBJ_DIR = bin/test/obj
TEST_BIN_DIR = bin/test
RELEASE_OBJ_DIR = bin/release/obj
RELEASE_BIN_DIR = bin/release

# Collect all source files and map them to object files
SOURCES = $(wildcard $(SRC_DIR)/**/*.cpp)
DEBUG_OBJ = $(patsubst $(SRC_DIR)/%.cpp,$(DEBUG_OBJ_DIR)/%.o,$(SOURCES))
FRAM_DEBUG_OBJ = $(wildcard $(FRAMEWORK_LIB_DIR)/obj/*.o)
RELEASE_OBJ = $(patsubst $(SRC_DIR)/%.cpp,$(RELEASE_OBJ_DIR)/%.o,$(SOURCES))

# Collect all test files and map them to object files
TEST_SOURCES = $(wildcard $(TEST_DIR)/*.cpp)
TEST_OBJ = $(patsubst $(TEST_DIR)/%.cpp,$(TEST_OBJ_DIR)/%.o,$(TEST_SOURCES))

LIB = libconcrete.so

all: debug release

test: debug $(TEST_OBJ)
	$(foreach t, $(basename $(notdir $(TEST_SOURCES))), $(GD) $(TEST_OBJ_DIR)/$(t).o $(DEBUG_OBJ) -o $(TEST_BIN_DIR)/$(t)_debug.out $(LDFLAGS);)

minion: debug
	$(CC) $(INCLUDE) $(TEST_DIR)/minion_server_test.cpp $(DEBUG_OBJ) $(FRAM_DEBUG_OBJ) -o $(DEBUG_BIN_DIR)/minion_server.out 

debug: $(DEBUG_OBJ)
	$(GD) -shared -o $(DEBUG_BIN_DIR)/$(LIB) $(DEBUG_OBJ)

release: $(RELEASE_OBJ)
	$(GC) -shared -o $(RELEASE_BIN_DIR)/$(LIB) $(RELEASE_OBJ)



# Compile source files to object files, preserving directory structure
$(DEBUG_OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp
	mkdir -p $(dir $@)
	$(GD) -c -o $@ $<

$(RELEASE_OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp
	mkdir -p $(dir $@)
	$(GC) -c -o $@ $<

# Compile test files to object files
$(TEST_OBJ_DIR)/%.o: $(TEST_DIR)/%.cpp
	mkdir -p $(dir $@)
	$(GD) -c -o $@ $<

clean:
	rm -rf $(TEST_OBJ_DIR) $(DEBUG_OBJ_DIR) $(RELEASE_OBJ_DIR) $(TEST_BIN_DIR)/*.out $(DEBUG_BIN_DIR)/*.out $(RELEASE_BIN_DIR)/*
