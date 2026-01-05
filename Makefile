SRC_DIR = src
BUILD_DIR = build/debug
RELEASE_DIR = build/release
CC = g++
SRC_FILES = $(wildcard src/*.cpp) $(wildcard src/WindowManager/*.cpp) $(wildcard imgui/*.cpp)
OBJ_NAME = Test

# Try to find GLFW installation
GLFW_INCLUDE := $(shell brew --prefix glfw 2>/dev/null)
ifeq ($(GLFW_INCLUDE),)
    GLFW_INCLUDE := /usr/local/opt/glfw
endif

# Check if GLFW headers exist
GLFW_HEADER := $(shell find $(GLFW_INCLUDE) -name "glfw3.h" 2>/dev/null | head -1)
ifeq ($(GLFW_HEADER),)
    # Try common locations
    ifneq ($(wildcard /opt/homebrew/include/GLFW/glfw3.h),)
        GLFW_INCLUDE := /opt/homebrew
    else ifneq ($(wildcard /usr/local/include/GLFW/glfw3.h),)
        GLFW_INCLUDE := /usr/local
    else
        $(error GLFW not found! Please install it with: brew install glfw)
    endif
endif

INCLUDE_PATHS = -Iinclude -I$(GLFW_INCLUDE)/include
LIBRARY_PATHS = -L$(GLFW_INCLUDE)/lib -L/usr/local/lib
COMPILER_FLAGS = -std=c++20 -Wall -O0 -g -DGL_SILENCE_DEPRECATION
RELEASE_FLAGS = -std=c++20 -Wall -O3 -g -DGL_SILENCE_DEPRECATION
LINKER_FLAGS = -lglfw -framework OpenGL

all:
	$(CC) $(COMPILER_FLAGS) $(LINKER_FLAGS) $(INCLUDE_PATHS) $(LIBRARY_PATHS) $(SRC_FILES) -o $(BUILD_DIR)/$(OBJ_NAME)
run:
	./$(BUILD_DIR)/$(OBJ_NAME)
release:
	$(CC) $(RELEASE_FLAGS) $(LINKER_FLAGS) $(INCLUDE_PATHS) $(LIBRARY_PATHS) $(SRC_FILES) -o $(RELEASE_DIR)/$(OBJ_NAME)
release_run:
	./$(RELEASE_DIR)/$(OBJ_NAME)

