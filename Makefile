# ============================================================
# project6 构建入口
#
#   make        x86 版：VM 里开发、跑 unittest
#   make arm    ARM 版：100ASK IMX6ULL 板上跑
#   make lib    只编库（display + draw），不含 app/main.c
#   make test   编译并运行 unittest（x86）
#   make clean  删除 build/
#
# 交叉编译器不在 PATH 里时，Makefile 会退回到 buildroot 的安装路径；
# 也可以显式指定：make arm CROSS_CC=/path/to/arm-buildroot-linux-gnueabihf-gcc
# ============================================================

CC        ?= gcc
CROSS_CC  ?= $(shell command -v arm-buildroot-linux-gnueabihf-gcc 2>/dev/null || \
                 echo $(HOME)/Downloads/buildroot-2020.02.12/output/host/bin/arm-buildroot-linux-gnueabihf-gcc)

WARN      := -Wall -Wextra -Werror
CFLAGS    ?= -O2 -g -std=gnu11
CPPFLAGS  += -Iinclude -Idisplay/include -Idisplay -Idraw
LDFLAGS   ?=

BUILD     ?= build
OBJ       := $(BUILD)/obj
APP_BIN   := $(BUILD)/app
TEST_BIN  := $(BUILD)/unittest

# 库代码：显示层 + 绘制层（不含 main）
LIB_SRCS  := $(wildcard display/*.c) $(wildcard draw/*.c)
APP_SRCS  := $(wildcard app/*.c)
TEST_SRCS := $(wildcard unittest/*.c)

LIB_OBJS  := $(patsubst %.c,$(OBJ)/%.o,$(LIB_SRCS))
APP_OBJS  := $(patsubst %.c,$(OBJ)/%.o,$(APP_SRCS))
TEST_OBJS := $(patsubst %.c,$(OBJ)/%.o,$(TEST_SRCS))

.PHONY: all arm lib test clean

all: $(APP_BIN)

# 只编库：app/main.c 还没写好时，也能验证两条工具链
lib: $(LIB_OBJS)

$(APP_BIN): $(LIB_OBJS) $(APP_OBJS)
	$(CC) $^ -o $@ $(LDFLAGS)

$(TEST_BIN): $(LIB_OBJS) $(TEST_OBJS)
	$(CC) $^ -o $@ $(LDFLAGS)

$(OBJ)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(WARN) -c $< -o $@

test: $(TEST_BIN)
	@./$(TEST_BIN)

arm:
	@$(MAKE) --no-print-directory CC='$(CROSS_CC)' BUILD=build/arm all

clean:
	rm -rf build
