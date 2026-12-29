CC      := cc
UNAME_S := $(shell uname -s)

# Each system links only what it ships with
ifeq ($(UNAME_S),Darwin)
    PLATFORM   := mac
    SYS_CFLAGS :=
    SYS_LIBS   := -framework Cocoa -framework OpenGL -framework AudioToolbox \
                  -framework IOKit -framework CoreFoundation \
                  -framework CoreGraphics -framework CoreVideo -lobjc
    TEST_EXTRA :=
else
    PLATFORM   := linux
    SYS_CFLAGS := -D_DEFAULT_SOURCE
    SYS_LIBS   := -lGL -lX11 -lasound -lpthread
    TEST_EXTRA := src/platform/linux/glload.c
endif

CFLAGS  := -std=c89 -pedantic -Wall -Wextra -Werror=implicit-function-declaration -Iinclude -Ithird_party $(SYS_CFLAGS)
LDFLAGS := $(SYS_LIBS) -lm

# Set by the Linux package: the folder its game files are installed in
FILES_DIR :=
ifneq ($(FILES_DIR),)
    CFLAGS += -DCB_FILES_DIR='"$(FILES_DIR)"'
endif

BUILD_DIR := build
OBJ_DIR   := $(BUILD_DIR)/obj
TARGET    := $(BUILD_DIR)/cblock

SRCS := $(wildcard src/*.c src/*/*.c src/platform/$(PLATFORM)/*.c)
OBJS := $(patsubst src/%.c,$(OBJ_DIR)/%.o,$(SRCS))

.PHONY: all run test clean debug release padprobe sanitize memcheck exitcheck check deb dmg

all: $(TARGET)

TEST_TARGET := $(BUILD_DIR)/cblock_tests
TEST_SRCS   := tests/test_main.c src/core/fixed.c src/core/log.c src/core/math.c src/core/inflate.c src/core/exit_code.c \
               tests/stub_mesh.c src/gfx/mesher.c src/gfx/texture.c \
               src/world/block.c src/world/chunk.c src/world/raycast.c \
               src/world/save.c src/world/world.c src/world/worldgen.c \
               src/world/slot.c src/world/hotbar.c src/core/time.c \
               src/ui/menu.c src/ui/flow.c src/platform/input.c src/platform/synth.c src/platform/padmap.c src/platform/quit.c src/platform/home.c src/ui/toast.c src/ui/card.c src/ui/picker.c src/ui/stick.c src/gfx/view.c $(TEST_EXTRA)

test: $(TEST_TARGET)
	./$(TEST_TARGET)

$(TEST_TARGET): $(TEST_SRCS)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -o $@ $(TEST_SRCS) $(LDFLAGS)

# The tests again, stopping at the first bad memory access or undefined
# behaviour. On Linux this also reports leaks
SAN_TARGET := $(BUILD_DIR)/cblock_tests_san

sanitize:
	@mkdir -p $(BUILD_DIR)
	$(CC) $(CFLAGS) -Wno-deprecated-declarations -g -fsanitize=address,undefined -fno-sanitize-recover=all \
	    -o $(SAN_TARGET) $(TEST_SRCS) $(LDFLAGS)
	./$(SAN_TARGET)

# Fails if the tests finish with memory still allocated and unreachable
ifeq ($(UNAME_S),Darwin)
memcheck: $(TEST_TARGET)
	MallocStackLogging=1 leaks --quiet --atExit -- ./$(TEST_TARGET)
else
memcheck: sanitize
endif

# Starting from the wrong folder must end with its own exit code (20)
exitcheck: $(TARGET)
	@cd $(BUILD_DIR) && ./cblock; code=$$?; \
	    if [ $$code -ne 20 ]; then echo "exitcheck: got $$code, wanted 20"; exit 1; fi; \
	    echo "exitcheck: missing files give 20"

check: test sanitize memcheck exitcheck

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

# Packages for players, left in dist/
deb:
	sh packaging/linux/build_deb.sh

dmg:
	sh packaging/mac/build_dmg.sh

clean:
	rm -rf $(BUILD_DIR) dist

padprobe: tools/padprobe_mac.c
	@mkdir -p $(BUILD_DIR)
	$(CC) $(CFLAGS) -o $(BUILD_DIR)/padprobe tools/padprobe_mac.c -framework IOKit -framework CoreFoundation
