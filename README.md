# 32bit Games

A bunch of terminal based games that I handmade from scratch in C. AI was used to generate assets like levels and format print colours

- **Tetris**: falling blocks with difficulty levels, a shape previewer and music that speeds up as you go.
- **Breakout**: a brick breaker with 5 levels, multi-ball, bricks with health and a penetrating ball.

## Game Preview

<div align="center">
  <h3>Breakout</h3>
  <img src="asset/img2.png" alt="Game preview" width="600">
  <h3>Tetris</h3>
  <img src="asset/img.png" alt="Game preview" width="600">
  <br/><br/>
</div>

## Build and run

Requires macOS (`afplay` is used for sound) and `gcc`. Run everything from the project root; binaries go into `out/`.

```sh
make build tetris     # builds out/tetris and out/previewer
make run tetris       # builds, then starts Tetris

make build breakout   # builds out/breakout
make run breakout     # builds, then starts Breakout
```

## Project layout

```
Makefile            root build: make build|run tetris|breakout
tetris/             Tetris source, shape previewer and music
breakout/           Breakout source
  breakout.c        game loop, physics, rendering, input
  cells.c / .h      brick types and damage
  levels.h          level maps
  music.c / .h      Breakout tune and sound effects
  unicode_art.h     title, game over and menu art
```
