# --- Config-------------------------------------------
BUILD_DIR := build
SRC_DIR   := src

CC     ?= gcc
CPPFLAGS := -Isrc
CFLAGS := -std=gnu99 -pedantic
CFLAGS += -Wall -Wextra -Wfatal-errors -Wuninitialized -Wmaybe-uninitialized
LDFLAGS := -lm

DEBUG ?= 1
ASAN ?= 1

ifdef DEBUG
CFLAGS  += -g3 -O0 -fsanitize=undefined -fno-omit-frame-pointer
LDFLAGS += -fsanitize=undefined
else
CFLAGS += -O2 -DRELEASE
endif

ifdef ASAN
CFLAGS  += -fsanitize=address
LDFLAGS += -fsanitize=address
endif

ifdef TSAN
CFLAGS  += -fsanitize=thread
LDFLAGS += -fsanitize=address
endif

# --- Files -------------------------------------------
SRCS := $(wildcard ${SRC_DIR}/*.c)
OBJS := $(patsubst ${SRC_DIR}/%.c,${BUILD_DIR}/%.o, ${SRCS})
DEPS := $(OBJS:.o=.d)

TARGETS := part1 part2

.PHONY: all clean compdb

all: ${TARGETS}

release:
	$(MAKE) DEBUG= ASAN= TSAN= part1 part2

# --- Actual targets
part1: ${BUILD_DIR}/part1.o
	${CC} ${CFLAGS} $^ -o $@ ${LDFLAGS}

part2: ${BUILD_DIR}/part2.o
	${CC} ${CFLAGS} $^ -o $@ ${LDFLAGS}

# --- Generic .o target
${BUILD_DIR}/%.o: ${SRC_DIR}/%.c
	@mkdir -p $(dir $@)
	${CC} ${CFLAGS} ${CPPFLAGS} -MMD -MP -c $< -o $@

# -- Cleanup and editor
clean:
	rm -rf build/ ${TARGETS}

compdb:
	bear -- $(MAKE)

-include $(DEPS)
