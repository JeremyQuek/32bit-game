GAME := $(word 2,$(MAKECMDGOALS))

.PHONY: build run build-tetris build-breakout tetris breakout

build: build-$(GAME)

run: build-$(GAME)
	./out/$(GAME)

build-tetris:
	mkdir -p out
	gcc tetris/previewer.c tetris/shapes.c -o out/previewer
	gcc tetris/tetris.c tetris/shapes.c tetris/music.c -o out/tetris

build-breakout:
	mkdir -p out
	gcc breakout/breakout.c breakout/cells.c breakout/music.c -Wall -Wextra -o out/breakout

tetris breakout:
	@:
