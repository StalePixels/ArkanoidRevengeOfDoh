# Tests

They read the memory of the running program and compare it. `A2_ROMS` is a folder with MAME's ROM set `specpls3`, for the original. `A2_HARNESS` is the folder of pinesy-harness, which starts NextZXOS from a copy of an SD card image in MAME. `PINESY` is the emulator for the original, when it is not in its usual place. The original must be in `original/`. Where it says so, Python needs Pillow.

Build first. `-r` tests the release build. Without it, the tests on the Next take the debug build.

| Test | Needs | What it compares |
|---|---|---|
| `test/rules/run.py` | ROMS | `src/rules/`, compiled for this computer, with the original on a +3: the whole state at each pass, in games over all rounds, pills and bosses. `-k` uses the logs of the original that are there. `-p N/M` plays part N of M |
| `test/tune/run.py` | ROMS | `src/tune/`, compiled for this computer, with the original: the AY's registers after each step, for each tune with all effects over it |
| `test/next/rules.py` | HARNESS, and the logs of `run.py` | the rules on the Next with those on this computer, and how many frames a pass takes. `-t` shows how long the parts of a pass take |
| `test/next/view.py` | HARNESS, the same logs, Pillow | the whole screen, pixel by pixel, with one that the test makes from the state and the pictures of `art/` |
| `test/next/frames.py` | HARNESS | frames with no new picture, in a quiet game and in the busiest scene, at 50 and 60 Hz |
| `test/next/sound.py` | HARNESS | the AY's registers on the Next with those of `src/tune/` on this computer |
| `test/next/scenes.py` | HARNESS | a whole game: the start-up with and without the original, the texts, a name in the high scores, the cheat, both bosses, the end |

A line of `test/rules/lists.txt` is a game: its round, `side` 0 for the left layout and 1 for the right one, the seed of a player that follows the ball, how many passes, and what happens: `pill PASS KIND`, `hits PASS N` for how many bricks are left.

`tools/masks.py png` makes `art/` again from the masks and the original, for `view.py`.

After a change, run the tests of what changed: the rules need `rules/run.py` and `next/rules.py`, the drawing `view.py` and `frames.py`, the sound `tune/run.py` and `next/sound.py`. The release build has other code than the debug build, so test it too, with `-r`.
