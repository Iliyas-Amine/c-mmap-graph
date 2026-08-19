CC        := gcc
CFLAGS    := -Wall -Wextra -O3 -g -fPIC -fvisibility=hidden -Iinclude
LDFLAGS   := -shared

SRC_DIR   := src
BUILD_DIR := build
OBJ_DIR   := $(BUILD_DIR)/obj
BIN_DIR   := $(BUILD_DIR)/bin
DEP_DIR   := $(BUILD_DIR)/dep

LIB_NAME  := c-mmap-graph
TARGET_SO := $(BIN_DIR)/lib$(LIB_NAME).so

SRCS      := $(wildcard $(SRC_DIR)/*.c)
OBJS      := $(SRCS:$(SRC_DIR)/%.c=$(OBJ_DIR)/%.o)
DEPS      := $(SRCS:$(SRC_DIR)/%.c=$(DEP_DIR)/%.d)
DEPFLAGS   = -MT $@ -MMD -MP -MF $(DEP_DIR)/$*.d

.PHONY: all clean

all: $(TARGET_SO)

$(TARGET_SO): $(OBJS) | $(BIN_DIR)
	@echo "Linking dynamic library: $@"
	$(CC) $(LDFLAGS) -o $@ $^

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c | $(OBJ_DIR) $(DEP_DIR)
	@echo "Compiling: $<"
	$(CC) $(DEPFLAGS) $(CFLAGS) -c $< -o $@

$(OBJ_DIR) $(BIN_DIR) $(DEP_DIR):
	mkdir -p $@

clean:
	rm -rf $(BUILD_DIR)/*

-include $(DEPS)
