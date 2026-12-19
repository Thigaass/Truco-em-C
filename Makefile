CC := gcc
CFLAGS := -std=c11 -Wall -Wextra -Wpedantic -Iinclude
ASAN_CFLAGS := $(CFLAGS) -fsanitize=address,undefined -g -O1
ASAN_LDFLAGS := -fsanitize=address,undefined

BUILD_DIR := build
ASAN_BUILD_DIR := $(BUILD_DIR)/asan
TARGET := truco

CORE_SRCS := src/stack.c src/list.c src/card.c src/deck.c src/player.c src/bot_ai.c src/game.c
APP_SRCS := $(CORE_SRCS) src/ui.c src/main.c
HEADERS := $(wildcard include/*.h)

CORE_OBJS := $(patsubst src/%.c,$(BUILD_DIR)/%.o,$(CORE_SRCS))
APP_OBJS := $(patsubst src/%.c,$(BUILD_DIR)/%.o,$(APP_SRCS))
ASAN_CORE_OBJS := $(patsubst src/%.c,$(ASAN_BUILD_DIR)/%.o,$(CORE_SRCS))

TEST_BINS := $(BUILD_DIR)/test_adts $(BUILD_DIR)/test_game
ASAN_TEST_BINS := $(ASAN_BUILD_DIR)/test_adts $(ASAN_BUILD_DIR)/test_game

.PHONY: all run test test-asan docs clean

all: $(TARGET)

$(TARGET): $(APP_OBJS)
	$(CC) $(CFLAGS) -o $@ $^

$(BUILD_DIR)/%.o: src/%.c $(HEADERS)
	@mkdir -p $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(ASAN_BUILD_DIR)/%.o: src/%.c $(HEADERS)
	@mkdir -p $(ASAN_BUILD_DIR)
	$(CC) $(ASAN_CFLAGS) -c $< -o $@

$(BUILD_DIR)/test_adts: tests/test_adts.c $(CORE_OBJS)
	@mkdir -p $(BUILD_DIR)
	$(CC) $(CFLAGS) $< $(CORE_OBJS) -o $@

$(BUILD_DIR)/test_game: tests/test_game.c $(CORE_OBJS)
	@mkdir -p $(BUILD_DIR)
	$(CC) $(CFLAGS) $< $(CORE_OBJS) -o $@

$(ASAN_BUILD_DIR)/test_adts: tests/test_adts.c $(ASAN_CORE_OBJS)
	@mkdir -p $(ASAN_BUILD_DIR)
	$(CC) $(ASAN_CFLAGS) $< $(ASAN_CORE_OBJS) $(ASAN_LDFLAGS) -o $@

$(ASAN_BUILD_DIR)/test_game: tests/test_game.c $(ASAN_CORE_OBJS)
	@mkdir -p $(ASAN_BUILD_DIR)
	$(CC) $(ASAN_CFLAGS) $< $(ASAN_CORE_OBJS) $(ASAN_LDFLAGS) -o $@

run: $(TARGET)
	./$(TARGET)

test: $(TEST_BINS)
	./$(BUILD_DIR)/test_adts
	./$(BUILD_DIR)/test_game

test-asan: $(ASAN_TEST_BINS)
	ASAN_OPTIONS=detect_leaks=1 ./$(ASAN_BUILD_DIR)/test_adts
	ASAN_OPTIONS=detect_leaks=1 ./$(ASAN_BUILD_DIR)/test_game

docs:
	doxygen docs/Doxyfile

clean:
	rm -rf $(BUILD_DIR) $(TARGET)
