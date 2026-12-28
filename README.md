# Arkanoid Revenge of Doh Enhancer

A mod for the ZX Spectrum Next of the Spectrum game Arkanoid Revenge of Doh, by Imagine. The game plays as the original does. The pictures have 256 colours, everything that moves is a hardware sprite, and each video frame shows a new picture. Its start-up is that of [SPO/OGE](https://github.com/StalePixels/SPOOGE).

The program reads its rounds, texts, pictures and music from the original disk image, and has none of them itself. You must own the original or be allowed to use it.

<img src="docs/screenshots/title.png" width="256" height="192" alt="The loading screen"> <img src="docs/screenshots/round8.png" width="256" height="192" alt="Round 8, with many balls in play"> <img src="docs/screenshots/doh.png" width="256" height="192" alt="Round 34: Doh spits at the bat">

## Get the game

The game is on SPUN, the Next's package manager: [Arkanoid Revenge of Doh Enhancer](https://spun.nextbestnetwork.com/catalogue/uteei5). On a Next with SPUN:

```
.spun get uteei5
```

Or download the [zip](https://spun.nextbestnetwork.com/catalogue/uteei5/download) and copy its files to a folder on the SD card. The game's page is [www.stalepixels.com/dev/spooge/arkanoid_revenge_of_doh](https://www.stalepixels.com/dev/spooge/arkanoid_revenge_of_doh/).

## Play

Open `ArkanoidRevengeOfDoh.nex` in the NextZXOS Browser. The first run downloads the original disk image through the Next's WiFi and saves it as `Arkanoid 2 - Revenge Of Doh.dsk`, beside the NEX. Later runs need no network. You can also put the file there yourself. The program checks its size and its CRC32 at each start, and never writes over a file that is on the card.

Any key starts a game from the high scores, and any key ends the story. Break all the bricks, then leave through the exit at either side: the next round has a layout for each. Your bat catches the pills that fall.

| | Keys |
|---|---|
| Left | `CAPS SHIFT` to `V`, or `1` |
| Right | `B` to `SPACE`, or `2` |
| Fire: let the ball go, shoot | `A` to `ENTER`, or `5` |

For your name in the high scores, right and left change the letter and fire goes to the next one.

| Pill | |
|---|---|
| T | a second bat |
| G | ghosts of the bat follow it, and bounce the ball |
| C | the bat holds the ball |
| L | laser |
| M | three balls, and lost ones come back |
| D | five balls |
| S | the balls slow down |
| E | a larger bat |
| B | the exits open |
| R | a smaller bat |
| SC | the ground scrolls |
| P | one more bat |
| the face | one of several, by chance |

## Build

You need Docker, git, make and Python 3.9 or later. After a clone, get the framework:

```
git submodule update --init
```

```
make            build/debug/ArkanoidRevengeOfDoh.nex
make release    build/release/ArkanoidRevengeOfDoh.nex
```

The build does not need the original. The tools for the pictures and the tests do: put the disk file in `original/`.

- [AGENTS.md](AGENTS.md): how the program works.
- [docs/map.md](docs/map.md): where everything is in the original, and its rules.
- [gfx/README.md](gfx/README.md): the pictures and their masks.
- [test/README.md](test/README.md): the tests.

## Licence

The framework in the program, Git Init to Games Hit, is Copyright (c) 2026 Xalior/Stale Pixels, under the [MIT licence](https://github.com/StalePixels/gitinit2gameshit/blob/main/LICENSE).
