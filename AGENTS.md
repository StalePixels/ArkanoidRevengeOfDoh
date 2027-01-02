# ArkanoidRevengeOfDoh

A NEX program for the ZX Spectrum Next, written in C for z88dk with zsdcc. It uses
the framework at `lib/gitinit2gameshit` (the `sp_` functions).

## Where to read

- The framework's `README.md`, then `docs/tools.md` and `docs/getting-started.md`.
- One doc per library folder in the framework's `docs/`. Read a folder's doc
  before you call its functions: it gives each function's arguments, the MMU
  slots and registers it changes, the library functions it calls, and where it
  may be linked.

## How this project is built

- `Makefile` is the hand-written build. It includes `banks.mk`.
- `banks.mk` belongs to `sp.py`. Do not edit it; run `sp.py` to change it.
- `src/main.lst` lists the files compiled into main memory. Each bank has
  `src/<bank>/<bank>.lst`. Paths in a `.lst` are relative to the `.lst`.
  A line `@path.lst` takes in another list; `sp.py lib add` writes one for a
  library function with a list of its own (the framework's docs/tools.md).
- `make` builds `build/debug/ArkanoidRevengeOfDoh.nex`. `make release` builds `build/release/ArkanoidRevengeOfDoh.nex`,
  with zsdcc's slower, deeper register allocator search. Each type builds only
  what changed in its own folder: change type without `make clean`.

## Use sp.py, not hand edits

`sp.py` is `lib/gitinit2gameshit/tools/sp.py`. Run it from this directory.

- `sp.py bank add NAME NUMBER` makes a 16K bank and adds it to `banks.mk`.
  `sp.py bank add NAME PAGE --page` makes an 8K page instead.
- `sp.py bank list` shows main memory and the banks, with their files.
- `sp.py lib add FUNCTION BANK` adds a library function, and every library
  function it calls, to a list. `BANK` is a bank name, a bank number, a page
  name, or `main`. Read its warnings: they quote the doc rules about where the
  function may be linked.
- `sp.py core set VERSION` states the core version the project requires, for
  example 3.03.03. A framework folder that needs a newer core stops the build.
- `sp.py check` compiles every framework file.
- `sp.py size` lists the bytes that each bank and page uses and has free, after
  a build. With a bank or page name, or `main`, it lists what is in it.
- `sp.py trk compile SONG.spm --out FILE` compiles a song for the music player,
  the framework's `tracker` folder (`docs/tracker.md`).

Your own `.c` files go in the `.lst` of the bank, or of main memory, where they
belong. Code in a bank runs at 0xC000; call it from main memory with `sp_far16`
or `sp_far16_ptr`. Code in a page runs at 0xC000 too; call it with `sp_far8` or
`sp_far8_ptr` (see the framework's `docs/mem.md`).

## The original game

The program reads its graphics and data from the original files on the SD card.

**Nothing of the original goes into git, the NEX or a release zip**: no code, no
data, no picture made from it. `.gitignore` covers the original files and the
finished PNGs. Masks and palettes are tracked.

- `game.cfg` has the original files, their size and CRC32, the server, the
  start-up screen's text and colours, and the place of the loading screen.
  `tools/config.py` checks it and writes `src/config.h`.
- A `.z80` file is unpacked to RAM at start-up, from its `page` in `game.cfg` on.
  A place in it is a place in the unpacked memory, in every table, tool and call.
  `tools/originals.py` gives the tools those bytes.
- `src/spooge.h` has the memory plan, the results and the start-up.
- `src/disk/disk.h` is the interface for the game: load a group of pictures and
  its data, load a palette, find a picture, read any bytes of an original file.
- `gfx/pictures.json` has the tables of the pictures and the data.
  `tools/pack.py` writes `src/disk/pics.h` and `src/disk/regions.h` from it.
  `gfx/README.md` describes the tables, the masks and `tools/masks.py`.
- `gfx/own/` has data of our own, for `own_load`. `make` writes the numbers of its files in
  `src/disk/own.h`.
- `spooge.py lib add` of SPO/OGE adds library functions: the original's memory, `own_load`,
  file calls without the ROM, the original's time, a menu before the game and a text reader. SPO/OGE's `docs/library.md` describes
  them, and the tools `dis.py`, `z80.h` and `leaks.py`.
- `spooge.mk` has the build rules for all of these. The `Makefile` includes it.

Do not edit `src/config.h`, `src/disk/pics.h`, `src/disk/regions.h` or `src/disk/own.h`:
`make` writes them. A change to the tables can change the numbers in them.

The pages `boot` (40) and `disk` (41) run at 0xC000. Main memory calls them with
`sp_far8` and `sp_far8_ptr`, and a request or a file name for them is in main
memory. The start-up runs with interrupts off. `src/boot/net.lst` has the
network functions, and `make` leaves it out when no file has an `nbn_path`.

RAM from page 48 up is the game's. `gfx/pictures.json` gives out the pages that
the original's data and pictures use, and `game.cfg` those of a `.z80`.
`src/spooge.h` has the ones below.

## How this game works

Read `docs/map.md` first: it has the rules of the original, and the names in the code are those of the map.

| Path | What it is |
|---|---|
| `src/main.c` | the order of the scenes, and the time |
| `src/rules/` | the rules, bank `rules` (16). `state.c` has their state, in main memory |
| `src/view/` | bank `view` (17): `view.c` the screen of a round, `sprites.c` the things that move, `screens.c` the high scores, the name and the texts |
| `src/tune/` | page `tune` (31): the player for the original's music and effects |
| `src/game/sys.c` | main memory: the interrupt, the keys, the bytes of the original |
| `src/game/game.h` | the pages, and the calls between the parts |
| `tools/map/` | the map: `items.py` writes `map.json`, `check.py` decodes it, `pictures.py` writes `gfx/pictures.json`, `decode.py` has the original's formats, `dis.py` lists its code to `build/map/` |
| `tools/art/` | the programs that paint. `all.sh` runs them all, then `tools/masks.py`. `palette.py` has every colour |

### The rules

`src/rules/` is portable C. It never draws, and calls only what `rules.h` lists. The records have the bytes of the original in the same order, so `test/rules/` can compare the two at every pass. Keep that order. Tables of the original come from `orig8`, never from a copy in the source.

What is in a cell of 8 x 8 is its colour in the original, in `cells`: `dark` and `light` are ground, and every other value is an obstacle. The drawing takes shadows and shine from there too.

zsdcc compiles `if (*p == A) *p = B;`, where A and B are variables, to a store at the address of A. Read A into a local first, as `light_up` in `rules.c` does. The same goes for an element of an array in place of `*p`. With the release's flags it also loses one of two constants that are added one after the other, when both have a low byte of 0: write them as one, as `ready_make` in `view.c` does.

### Time

A pass is 2 frames of 1/50 second. `pictures` in `main.c` shows a picture in each video frame, with each thing between its last two places. A ball also has its place in the middle of the pass (`half_x`, `half_y`), so it does not cut a corner. When a picture comes late, the one after it is left out, and the game stays on time. At 60 Hz a frame is 107/256 of a pass, and the music leaves out each sixth frame.

### The picture

- Layer 2 is 256 x 192. It has the bricks, the panel and the frame, and index 227 where the ground shows. A new screen is drawn in the bank that is not shown (9 or 12). In play only what changed is drawn, once for a pass, in the shown bank after the frame interrupt.
- The ground is on the tilemap, under Layer 2: 4 tiles, and the palette offset of a cell says light (0) or shadow (1). To scroll, `ground_tiles` writes the 4 tiles again. The map and the tiles are in page 10, at offsets 0 and 0x0C00.
- `cell_changed` looks for cells with a new colour. Each change of a brick is a change of its cells.
- Layer 2 indexes: 0 to 127 bricks, 8 for each type, or the boss of the round; 128 to 175 hard bricks that shine; 176 to 254 panel, frame and letters.
- Sprites have 4 bits a pixel. `sprites_start` cuts all pictures in tiles of 16 x 16. Pattern memory is a cache of them. A tile goes in a place that this picture and the last one do not use. The interrupt sends the attributes, 5 bytes for each sprite, so no pattern may be uploaded while `sprites_ready` is set.
- All palettes are read from the card once, in `view_start`. Nothing is read from the card after that.
- Every second row of the original's sprites goes from right to left. `gfx/pictures.json` cannot say so, but a mask puts the right pixel in each place all the same. Without their masks these pictures look torn. `tools/art/paint.py` reads the rows in the right order.

### The sound

`frame` in `sys.c` maps page `tune` and the page of the original's music, and calls `tune_step`. The rules ask for an effect with `effect`, the scenes for a tune with `tune`. Both start at the next interrupt. `sp.py audit` lists the four calls of page `tune` in `sys.c`: they are right, because `sound` maps the page itself.

### Memory windows

MMU2 and MMU3 are windows for Layer 2, the tilemap, pictures and the original's bytes. A function maps the window that it uses and does not put it back. `orig8` changes MMU3. The interrupt changes MMU6 and MMU7, and puts them back. For a file call, page 10 must be in MMU2 again.

### Arrays in the banks

An array in a 16K bank stands behind a pointer, with `BANK_ARRAY` or `BANK_TABLE` of `game.h`, which say why. Put them at file level: zsdcc does not give a local `static` pointer in a bank its first value.
