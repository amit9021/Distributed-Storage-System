#  CC = aarch64-linux-gnu-g++
CC = g++
CFLAGS = -std=c++11 -pedantic-errors -Wall -Wextra -fPIC
INCLUDE = -Iinclude
DEBUG = -g
RELEASE = -DNDEBUG -O3
GD = $(CC) $(CFLAGS) $(DEBUG) $(INCLUDE) 
GC = $(CC) $(CFLAGS) $(RELEASE) $(INCLUDE)
LDFLAGS = -lframework -L $(DEBUG_BIN_DIR)/. -lm -L. -Wl,-rpath=$(DEBUG_BIN_DIR)/.

SRC_DIR = src
TEST_DIR = test
INCLUDE_DIR = include
DEBUG_OBJ_DIR = bin/debug/obj
DEBUG_BIN_DIR = bin/debug
TEST_OBJ_DIR = bin/test/obj
TEST_BIN_DIR = bin/test
RELEASE_OBJ_DIR = bin/release/obj
RELEASE_BIN_DIR = bin/release

SOURCES = $(wildcard $(SRC_DIR)/**/*.cpp)
INCLUDES = $(wildcard $(INCLUDE_DIR)/*.hpp)
TARGET_NAME = $(notdir $(INCLUDES:.hpp=))
TESTS = $(TARGET_NAME)
TESTS_OBJ = $(TESTS:%=$(TEST_OBJ_DIR)/%.o)
DEBUG_OBJ = $(patsubst $(SRC_DIR)/%.cpp,$(DEBUG_OBJ_DIR)/%.o,$(SOURCES))
RELEASE_OBJ = $(patsubst $(SRC_DIR)/%.cpp,$(RELEASE_OBJ_DIR)/%.o,$(SOURCES))
LIB = libframework.so

all: debug release

test: debug $(TESTS_OBJ)
	$(foreach d, $(TESTS), $(GD) ./test/$d_test.cpp -o $(TEST_BIN_DIR)/$d_debug.out $(LDFLAGS);)
	
debug: $(DEBUG_OBJ)
	$(GD) -shared -o $(DEBUG_BIN_DIR)/$(LIB) $(addprefix $(DEBUG_OBJ_DIR)/, $(notdir $(DEBUG_OBJ)))

release: $(RELEASE_OBJ)
	$(GC) -shared -o $(RELEASE_BIN_DIR)/$(LIB) $(addprefix $(RELEASE_OBJ_DIR)/, $(notdir $(RELEASE_OBJ)))

$(DEBUG_OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp
	mkdir -p $(DEBUG_OBJ_DIR)
	$(GD) -c -o $(DEBUG_OBJ_DIR)/$(notdir $@) $<

$(RELEASE_OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp
	mkdir -p $(RELEASE_OBJ_DIR)
	$(GC) -c -o $(RELEASE_OBJ_DIR)/$(notdir $@) $<

$(TEST_OBJ_DIR)/%.o: $(TEST_DIR)/%_test.cpp
	mkdir -p $(TEST_OBJ_DIR)
	$(GD) -c -o $(TEST_OBJ_DIR)/$(notdir $@) $<

clean:
	rm -rf $(TEST_OBJ_DIR) $(DEBUG_OBJ_DIR) $(RELEASE_OBJ_DIR) $(TEST_BIN_DIR)/*.out $(DEBUG_BIN_DIR)/*.out $(RELEASE_BIN_DIR)/*