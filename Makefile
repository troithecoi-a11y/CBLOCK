CC      := cc
UNAME_S := $(shell uname -s)

# macOS still builds against SDL2; Linux uses only system libraries
ifeq ($(UNAME_S),Darwin)
    PLATFORM  := mac
    SYS_CFLAGS := $(patsubst -I%,-isystem %,$(shell sdl2-config --cflags))
    SYS_LIBS   := $(shell sdl2-config --libs) -framework OpenGL -framework AudioToolbox
    SKIP_SRCS  :=
    TEST_EXTRA :=
else
    PLATFORM  := linux
    SYS_CFLAGS := -D_DEFAULT_SOURCE
    SYS_LIBS   := -lGL -lX11 -lasound -lpthread
    SKIP_SRCS  := src/platform/window.c
    TEST_EXTRA := src/platform/linux/glload.c
endif

CFLAGS  := -std=c89 -pedantic -Wall -Wextra -Iinclude -Ithird_party $(SYS_CFLAGS)
LDFLAGS := $(SYS_LIBS) -lm

BUILD_DIR := build
OBJ_DIR   := $(BUILD_DIR)/obj
TARGET    := $(BUILD_DIR)/cblock

SRCS := $(filter-out $(SKIP_SRCS),$(wildcard src/*.c src/*/*.c src/platform/$(PLATFORM)/*.c))
OBJS := $(patsubst src/%.c,$(OBJ_DIR)/%.o,$(SRCS))

.PHONY: all run test clean debug release padprobe

all: $(TARGET)

TEST_TARGET := $(BUILD_DIR)/cblock_tests
TEST_SRCS   := tests/test_main.c src/core/fixed.c src/core/log.c src/core/math.c src/core/inflate.c \
               src/gfx/mesh.c src/gfx/mesher.c src/gfx/texture.c \
               src/world/block.c src/world/chunk.c src/world/raycast.c \
               src/world/save.c src/world/world.c src/world/worldgen.c \
               src/world/slot.c src/core/time.c \
               src/ui/menu.c src/ui/flow.c src/platform/input.c src/platform/synth.c src/platform/padmap.c src/ui/toast.c src/ui/card.c src/ui/picker.c src/ui/stick.c src/gfx/view.c $(TEST_EXTRA)

test: $(TEST_TARGET)
	./$(TEST_TARGET)

$(TEST_TARGET): $(TEST_SRCS)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -o $@ $(TEST_SRCS) $(LDFLAGS)

debug: CFLAGS += -g -O0 -DCB_DEBUG
debug: $(TARGET)

release: CFLAGS += -O2 -DNDEBUG
release: $(TARGET)

$(TARGET): $(OBJS)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -o $@ $(OBJS) $(LDFLAGS)

$(OBJ_DIR)/%.o: src/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

run: $(TARGET)
	./$(TARGET)

clean:
	rm -rf $(BUILD_DIR)

padprobe: tools/padprobe_mac.c
	@mkdir -p $(BUILD_DIR)
	$(CC) $(CFLAGS) -o $(BUILD_DIR)/padprobe tools/padprobe_mac.c -framework IOKit -framework CoreFoundation
