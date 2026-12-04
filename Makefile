# Makefile modified from the tutorial

# ---------------------------------------
# CONFIGURATION BEGIN
# ---------------------------------------

# Source files
C_SRCS      := $(wildcard src/*.c)
CPP_SRCS    := $(wildcard src/*.cpp)

# Headers to track for dependencies
HEADERS     := $(wildcard include/*)

# Object files (auto-derived)
C_OBJS      := $(C_SRCS:.c=.o)
CPP_OBJS    := $(CPP_SRCS:.cpp=.o)

# Final target
TARGET      := project

# Path to SystemC installation
SCPATH      := $(SYSTEMC_HOME)

# ---------------------------------------
# CONFIGURATION END
# ---------------------------------------

# Detect OS
UNAME_S := $(shell uname -s)

# Find compilers
CXX := $(shell command -v g++   || command -v clang++)
CC  := $(shell command -v gcc    || command -v clang)
ifeq ($(strip $(CXX)),)
  $(error Neither g++ nor clang++ found)
endif
ifeq ($(strip $(CC)),)
  $(error Neither gcc nor clang found)
endif

# Common include flags for both C and C++
INCLUDES   := -Iinclude -I"$(SCPATH)/include"

# Compilation flags (no -L or -l here)
CFLAGS     := $(INCLUDES)
CXXFLAGS   := -std=c++14 $(INCLUDES)

# Linker flags (library paths + rpath)
LDFLAGS    := -L"$(SCPATH)/lib"
ifeq ($(UNAME_S),Linux)
  LDFLAGS += -Wl,-rpath,$(SCPATH)/lib
endif
ifeq ($(UNAME_S),Darwin)
  # Resolve the configured SystemC installation at runtime on macOS
  LDFLAGS += -Wl,-rpath,"$(SCPATH)/lib"
endif

# Libraries to link in
LDLIBS     := -lsystemc -lm

# Default build: 
all: $(TARGET)

# Debug-Build mit ASan
debug:   CFLAGS   += -g -fsanitize=address -fno-omit-frame-pointer
debug:   CXXFLAGS += -g -fsanitize=address -fno-omit-frame-pointer
debug:   $(TARGET)

release: CXXFLAGS += -O2
release: $(TARGET)

# Compile C source → object (tracks all headers)
src/%.o: src/%.c $(HEADERS)
	$(CC)  $(CFLAGS)  -c $< -o $@

# Compile C++ source → object (tracks all headers)
src/%.o: src/%.cpp $(HEADERS)
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Link everything
$(TARGET): $(C_OBJS) $(CPP_OBJS)
	$(CXX) $(CXXFLAGS) $(C_OBJS) $(CPP_OBJS) \
	      $(LDFLAGS) $(LDLIBS) -o $@

# Clean up
.PHONY: clean
clean:
	rm -f $(TARGET) $(C_OBJS) $(CPP_OBJS)

# ---------------------------------------
# TESTS
# run tests with make test
# ---------------------------------------

# all .cpp files in test/src
TEST_CPP_SRCS := $(wildcard test/src/*.cpp)
TEST_CPP_OBJS := $(TEST_CPP_SRCS:.cpp=.o)
TEST_TARGET   := run_tests

# compile each test .cpp into obj
test/src/%.o: test/src/%.cpp $(HEADERS)
	$(CXX) $(CXXFLAGS) -Itest/src -c $< -o $@

# link the test binary (only simulation + parser + harness)
SIM_OBJS := \
    src/cache.o \
    src/cacheStorage.o \
    src/main_memory.o \
    src/simulation.o \
    src/csv_parsing.o \
    src/util.o \
    src/cli_parsing.o

$(TEST_TARGET): $(TEST_CPP_OBJS) $(SIM_OBJS)
	$(CXX) $(CXXFLAGS) $^ $(LDFLAGS) $(LDLIBS) -o $@

.PHONY: test
test: $(TEST_TARGET)
	./$(TEST_TARGET)
