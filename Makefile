CC      ?= cc
CFLAGS  ?= -O2 -std=c11 -Wall -Wextra -Wpedantic -Werror -D_DEFAULT_SOURCE
LDLIBS  := -lm -lpthread

LIB_SRC := src/scene.c src/scenes.c src/render.c src/image.c
HEADERS := $(wildcard src/*.h)

.PHONY: all help build run test images clean
all: help

build: raytracer ## Build the raytracer

raytracer: src/main.c $(LIB_SRC) $(HEADERS)
	$(CC) $(CFLAGS) -o $@ src/main.c $(LIB_SRC) $(LDLIBS)

run: raytracer ## Render the final scene to out.png
	./raytracer -o out.png

test: ## Build and run the tests
	$(CC) $(CFLAGS) -o test_raytracer tests/test.c $(LIB_SRC) $(LDLIBS)
	./test_raytracer

images: raytracer ## Regenerate the README images in images/
	mkdir -p images
	./raytracer -q -scene final -w 1200 -s 200 -o images/final.png
	./raytracer -q -scene spheres -w 800 -s 200 -o images/spheres.png

clean: ## Remove build output
	rm -f raytracer test_raytracer out.png out.ppm

help: ## Display this help screen
	@grep -h -E '^[a-zA-Z_-]+:.*?## .*$$' $(MAKEFILE_LIST) | awk 'BEGIN {FS = ":.*?## "}; {printf "\033[36m%-8s\033[0m %s\n", $$1, $$2}'
