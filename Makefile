# Top-down shooter
#   make        build build/topshooter (with assets next to it)
#   make run    build and play
#   make test   build and run the unit tests
#   make dist   create a zip ready to share in dist/
#   make clean  remove build/ and dist/

NAME := topshooter

CFLAGS := -std=c99 -Wall -Wextra -O2 $(shell pkg-config --cflags raylib)

# raylib is linked statically, so the game runs without raylib installed
RAYLIB_LIB := $(shell pkg-config --variable=libdir raylib)/libraylib.a
UNAME := $(shell uname -s)
ifeq ($(UNAME),Darwin)
  LDLIBS := $(RAYLIB_LIB) -framework Cocoa -framework IOKit \
            -framework OpenGL -framework CoreVideo -framework QuartzCore
else
  LDLIBS := $(RAYLIB_LIB) -lGL -lm -lpthread -ldl -lrt -lX11
endif

SRC := $(wildcard src/*.c)
HEADERS := $(wildcard src/*.h)
OBJ := $(SRC:src/%.c=build/obj/%.o)
GAME_OBJ := $(filter-out build/obj/main.o,$(OBJ)) # everything but main, for tests

DIST_NAME := $(NAME)-$(shell uname -s | tr A-Z a-z)-$(shell uname -m)

all: build/$(NAME) build/assets

build/$(NAME): $(OBJ)
	$(CC) $(OBJ) -o $@ $(LDLIBS)

build/obj/%.o: src/%.c $(HEADERS)
	@mkdir -p build/obj
	$(CC) $(CFLAGS) -c $< -o $@

build/assets: $(wildcard assets/* assets/*/*)
	@mkdir -p build
	rm -rf $@
	cp -R assets $@

run: all
	./build/$(NAME)

test: build/test_game
	./build/test_game

build/test_game: tests/test_game.c $(GAME_OBJ)
	$(CC) $(CFLAGS) -Isrc tests/test_game.c $(GAME_OBJ) -o $@ $(LDLIBS)

dist: all
	rm -rf dist/$(DIST_NAME) dist/$(DIST_NAME).zip
	mkdir -p dist/$(DIST_NAME)
	cp -R build/$(NAME) build/assets README.md dist/$(DIST_NAME)/
	cd dist && zip -qr $(DIST_NAME).zip $(DIST_NAME)
	@echo "Created dist/$(DIST_NAME).zip"

clean:
	rm -rf build dist

.PHONY: all run test dist clean
