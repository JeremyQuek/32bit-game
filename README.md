# 32bit Games

A bunch of terminal based games that I handmade from scratch in C. AI was used to generate assets like levels and format print colours

- **Tetris**: falling blocks with difficulty levels
- **Breakout**: a brick breaker with 5 levels, multi-ball, bricks with health and a penetrating ball.

It's recommended to use a GPU accelerated terminal like VSCode, not MacOS terminal.app

## Game Preview

<div align="center">
  <h3>Tetris</h3>
  <img src="asset/img.png" alt="Game preview" width="600">
  <h3>Breakout</h3>
  <h4> Level designs are AI generated <h4>
  <img src="asset/img3.png" alt="Game preview" width="600">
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
