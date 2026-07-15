CC       := gcc
CFLAGS   := -Wall -Wextra -O3 -g -fPIC -Iinclude
LDFLAGS  := -shared

SRC_DIR   := src
INC_DIR   := include
BUILD_DIR := build
OBJ_DIR   := $(BUILD_DIR)/obj
BIN_DIR   := $(BUILD_DIR)/bin
DEP_DIR   := $(BUILD_DIR)/dep

LIB_NAME  := c-mmap-graph
TARGET_SO := $(BIN_DIR)/lib$(LIB_NAME).so

SRCS      := $(filter-out $(SRC_DIR)/main.c, $(wildcard $(SRC_DIR)/*.c))
OBJS      := $(SRCS:$(SRC_DIR)/%.c=$(OBJ_DIR)/%.o)
DEPS      := $(SRCS:$(SRC_DIR)/%.c=$(DEP_DIR)/%.d)

DEPFLAGS   = -MT $@ -MMD -MP -MF $(DEP_DIR)/$*.d

.PHONY: all clean test

all: $(TARGET_SO)

$(TARGET_SO): $(OBJS) | $(BIN_DIR)
	@echo "Linking dynamic library: $@"
	$(CC) $(LDFLAGS) -o $@ $^

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c | $(OBJ_DIR) $(DEP_DIR)
	@echo "Compiling: $<"
	$(CC) $(DEPFLAGS) $(CFLAGS) -c $< -o $@

test: $(TARGET_SO)
	@if [ ! -f $(SRC_DIR)/main.c ]; then \
		echo "ERROR: src/main.c does not exist. Create it to use the test option."; \
		exit 1; \
	fi
	@echo "Building local test executable..."
	$(CC) $(CFLAGS) $(SRC_DIR)/main.c -o $(BIN_DIR)/test \
		-L$(BIN_DIR) -l$(LIB_NAME) \
		-Wl,-rpath,$(shell pwd)/$(BIN_DIR)
	@echo "Successful build!"


$(OBJ_DIR) $(BIN_DIR) $(DEP_DIR):
	mkdir -p $@

clean:
	rm -rf $(BUILD_DIR)/*

-include $(DEPS)
