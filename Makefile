CC ?= cc
CFLAGS ?= -O2 -Wall -Wextra -std=c99
BUILD := build
SOURCES := src/main.c src/game.c src/audio.c src/visual.c src/motion.c
SDL_CFLAGS ?= $(shell pkg-config --cflags sdl2 2>/dev/null)
SDL_LIBS ?= $(shell pkg-config --libs sdl2 2>/dev/null)

.PHONY: desktop test test-assets assets handheld clean
assets:
	node scripts/generate-assets.cjs

test-assets:
	node tests/assets_test.cjs
	node tests/preview_test.cjs

desktop:
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(SDL_CFLAGS) $(SOURCES) -o $(BUILD)/brick-snake $(SDL_LIBS)

test:
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) src/game.c tests/game_test.c -o $(BUILD)/game-test
	./$(BUILD)/game-test
	$(CC) $(CFLAGS) src/game.c src/motion.c tests/motion_test.c -o $(BUILD)/motion-test
	./$(BUILD)/motion-test

# Run inside the tg5040 toolchain shell.
handheld:
	test -n "$(CROSS_COMPILE)"
	mkdir -p "$(BUILD)/Brick Snake.pak"
	$(CROSS_COMPILE)gcc $(CFLAGS) -I$(PREFIX)/include/SDL2 -I$(PREFIX)/include $(shell pkg-config --cflags sdl2 2>/dev/null) $(SOURCES) -o "$(BUILD)/Brick Snake.pak/brick-snake" -L$(PREFIX)/lib -L$(PREFIX)/lib/$(CROSS_TRIPLE) $(shell pkg-config --libs sdl2 2>/dev/null || echo -lSDL2) -lm
	cp pak/launch.sh "$(BUILD)/Brick Snake.pak/launch.sh"
	mkdir -p "$(BUILD)/Brick Snake.pak/assets"
	cp -R assets/sounds "$(BUILD)/Brick Snake.pak/assets/"
	chmod +x "$(BUILD)/Brick Snake.pak/launch.sh" "$(BUILD)/Brick Snake.pak/brick-snake"

clean:
	rm -rf $(BUILD)
