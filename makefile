UNAME_S := $(shell uname -s)

ifeq ($(UNAME_S),Darwin)
    EXTRA_CFLAGS = -D_DARWIN_C_SOURCE
endif

CC = gcc
TARGET = cshell

SRC_DIR = src
INC_DIR = include
SRCS = $(wildcard $(SRC_DIR)/*.c)
HDRS = $(wildcard $(INC_DIR)/*.h)

COMMON_FLAGS = -Wall -Wextra -Werror -pedantic -std=c23 -D_GNU_SOURCE -D_POSIX_C_SOURCE=200809L -Iinclude -D_DEFAULT_SOURCE $(EXTRA_CFLAGS)

OBJ_DIR = obj/release
OBJS = $(patsubst $(SRC_DIR)/%.c, $(OBJ_DIR)/%.o, $(SRCS))

DBG_OBJ_DIR = obj/debug
DBG_OBJS = $(patsubst $(SRC_DIR)/%.c, $(DBG_OBJ_DIR)/%.o, $(SRCS))
DBG_TARGET = $(TARGET)-debug

all: CFLAGS = -O3 $(COMMON_FLAGS)
all: $(TARGET)

debug: CFLAGS = -g -O0 $(COMMON_FLAGS)
debug: $(DBG_TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) $^ -o $@

$(DBG_TARGET): $(DBG_OBJS)
	$(CC) $(CFLAGS) $^ -o $@

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c $(HDRS) | $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(DBG_OBJ_DIR)/%.o: $(SRC_DIR)/%.c $(HDRS) | $(DBG_OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJ_DIR) $(DBG_OBJ_DIR):
	mkdir -p $@

clean:
	rm -rf obj $(TARGET) $(DBG_TARGET)

.PHONY: all debug clean
