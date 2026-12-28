# The map of the original

`original/Arkanoid 2 - Revenge Of Doh.dsk` is the 128K Spectrum game on a +3 disk, 214784 bytes. This page says where each thing is and how the game behaves. `tools/map/map.json` has every item with its pieces in the file, its address and its format, and `tools/map/check.py` decodes them all to `build/map/`. Addresses are those of the running original. Numbers with `0x` are hexadecimal.

## The disk

Track 0 has 9 sectors of 512 bytes. Tracks 1 to 39 have 5 sectors of 1024 bytes, in order. Each track has a header of 256 bytes. Tracks 10 to 39 are empty. The first sector starts a loader, Speedlock, which is scrambled and protects only itself. The data of tracks 1 to 9 is plain:

| Bytes of the data | To | What |
|---|---|---|
| 0 to 0x1BFF | 0x4000 | the loading screen, 6912 bytes |
| 0x1C00 to 0x2FFF | 0x5DC0 | the music, 0x1305 bytes, then moved to bank 1 at 0xC000 |
| 0x3000 to 0xB3FF | 0x7C00 | the game, to the end of bank 0 |

`offset` in `tools/map/orig.py` turns a byte of the data into an offset in the file. The game starts at 0x8101. It copies 0xB14C to 0xD527 down to 0x5B80, and makes copies of the laser and the aliens, moved by 2, 4 and 6 pixels, at 0x780A and 0xB14C. The bat and the ball get theirs, moved by 1 to 7, at 0xAB4C each time their picture changes. Items have the address after the move.

## Pictures

- **zigzag** in the map: a mask byte before each byte of picture. A set mask bit shows what is behind, a set picture bit is white, the rest is black. Every second row goes from right to left.
- **bitmap** and **font**: one bit for each pixel, set is ink.

The aliens have 35 pictures at 0xE00E. The table at 0x9E6D has the address of 4 moved copies for each of 38 frames: pictures 0 to 25, then 27, 28, 29, 30, 31, 32, 31, 32, 33, 34 and so on. An alien has a first copy and a length. Its picture is table[((frame + first) & 0xFC) + (x & 7) / 2], so a picture lasts 4 passes.

| Kind | First | Length | What |
|---|---|---|---|
| 0 | 0x00 | 0x10 | cone |
| 1 | 0x10 | 0x18 | molecule |
| 2 | 0x28 | 0x20 | small molecule |
| 3, 4 | 0x48 | 0x20 | ring |
| 5, 6, 7 | 0x94 | 0x02 | the ball that hops |
| a burst | 0x68 | 0x28 | |

Bats are 13 rows. 0 to 4 are the bat from small to large, 5 the laser, 6 to 9 the bat that comes in. Their widths are at 0xA99A. The pictures of the font from 0 to 0x11 are the frame: 0 to 2 the sides, 3 to 5 the doors when they are closed, then the same three for each step of a door.

## The screen

Cells of 8 x 8. The panel is columns 0 to 7. The frame is columns 8 and 31 and row 0. The play area is columns 9 to 30, rows 1 to 23, x 72 to 247. 16 rows of 11 bricks start at row 1. A brick is 2 cells wide. A layout has them from the left, and the game keeps each row from the right.

The ground is 16 x 16, picture `round & 3`, and 4 for the bosses. Each ground has two colours, for shadow and for light. A brick has the ground's lines replaced by those of a brick, and hard bricks (13 and 14) have lines of their own.

**The colour of a cell says what is there.** A cell with one of the two colours of the ground is free, and every other colour is an obstacle, for balls, aliens, shots and moving bricks. At the start of a round, and wherever a brick goes, a cell that has a brick up and left of it is in shadow. The left column and the top row are too, except over bricks.

Colours of the brick types 0 to 15 are at 0x9CF7. Types 0, 11 and 15 have the colour of the ground in light.

Panel: logo at x 0, y 9; SCORE at x 8, y 31; HI at x 16, y 78; ROUND at x 8, y 135. The score is at x 8, y 56, the high score at x 8, y 104, the round at x 24, y 160. The digits are the font at double height. Colours of the rows are at 0x7FC3.

## Rounds

34 rounds. Each has two layouts, a left and a right one. A layout has the number of aliens, their kind, then 176 bricks. A brick has its type in the low 4 bits and a pill in the high 4.

The bytes are packed. A counter is read first: below 0x42 it is how many bytes follow as they are, else the next byte counts 256 - n times. A layout can end inside such a run, and the next one goes on with it.

The count of aliens is one less when it is 5 or more. A kind up to 5 is that kind, 6 is the ball that hops, and 7 is a random one of 0 to 3 for each alien. Kind 5 has the picture of the ball that hops, and walks. Only the bosses have it.

- Leaving on the left gives the left layout of the next round, on the right the right one. The first round has no left layout, and the game starts with the right one.
- Rounds 17 and 34 are the bosses, with no bricks.
- After a lost bat the round goes on with the bricks that were left.

| Type | Brick |
|---|---|
| 1 to 10 | breaks at one hit |
| 11 | moves from the start, and breaks at one hit |
| 12 | needs hits, comes back after 64 passes, and does not count |
| 13 | needs hits |
| 14 | never breaks |
| 15 | moves after the ball hits it, never breaks |

Types 12 and 13 need `(2 x round & 0xF0) / 16 + 2` hits. Type 12 that comes back needs 3. A hit makes them and type 14 shine: the paper of the two cells goes to white and down one colour each second frame of the game, until it is black, or a colour of the ground.

Points by type, from 0x9D07: 80, 90, 70, 60, 100, 110, 120, 130, then the same again. 100 for a hit on a moving brick, 1000 for a pill, 100 for an alien. A boss gives none.

## Time

The loop at 0x83C9 is a pass, and it takes two frames: 25 passes a second. It waits for one interrupt, and works until after the next. The interrupt plays the music, and the loop calls the player once more, so the music has 50 steps a second. All rates below are for each pass.

The order of a pass: draw the score, the ground and bricks, moving bricks, shots (they also move and hit here), pills' and aliens' pictures, doors, balls' pictures, shine, bricks that come back, move the pills, the exit's light, more balls, moving bricks move, aliens move, balls move, the bat moves, the bat meets aliens, the bat's size, the ground scrolls, the timer.

**Speed.** A ball makes `speed` steps in a pass, 3 at the start of a bat. A timer starts at 0x300. When it is 0 the speed goes up by 1, up to 6, and the timer is speed x 256. A ball that hits bricks from above 256 times with no bat between, and then each 20 times, also raises the speed, and turns every ball by one angle.

## The bat

Keys: `CAPS SHIFT` to `V` or `1` left, `B` to `SPACE` or `2` right, `A` to `ENTER` or `5` fire. Right wins over left.

The bat goes 3 pixels right in its first pass and then `speed + 2`. To the left it goes 4, then 6 at speed 3. In general the step grows by 2 in each pass, and is kept only while it is less than `speed + 2`. Its x is 72 to 248 less its width and the gap of a twin.

A round starts with the bat at 0x90. The widths of pictures 0 to 4 are 26, 28, 32, 36 and 40. A change of size keeps the middle, rounded down.

A ball that comes to y 0xAD meets the bat when `c = x - (bat - 5)` is 1 to the bat's width. The second bat of a twin is looked at first. The place on the bat gives the new angle. With `h = width / 2` and `d = width / 8 + 1`:

- `c - 1 < h`: the angle is `(h - (c - 1)) / d`, rounded up, less 1.
- else: the angle is 15 less `(c - 1 - h) / d`, rounded down.

Then y is 0xAA. A ball that is at y 0xAD and meets nothing stops there for this pass, and goes past the bat in the next.

## Balls

16 places. A ball has x and y with 256ths, and an angle of 0 to 15: 0 to 7 to the left, 8 to 15 to the right, 0 to 3 and 12 to 15 up, 4 to 11 down. The table at 0x9B34 has the step in y and in x for each. No step is over 1 pixel.

In each step y moves first, then x. Only when the whole pixel changes:

- y 7 turns it back. y 0xAD is the bat. y 0xBC is the end of the ball.
- x 0x47 and 0xF2 turn it back.
- When the low 3 bits of y are 6 on the way down, or 5 on the way up, the cell at x + 2, y + 2 is looked at, but not from y 0x90 down. The same for x: 6 to the right, 5 to the left. An obstacle is hit, and the ball turns back. A ball that goes down is put at the row of the cell less 5, and one that goes right at its column less 5.

A turn in y makes the angle `angle ^ 7`, in x `angle ^ 15`. A place that a bounce sets is moved by one step at once.

After its steps a ball meets one moving brick or one alien:

- **A moving brick**, when `x - 15 <= brick x < x + 6` and `y - 6 <= brick y < y + 5`. The ball turns in the direction in which it is less deep, and is put outside the brick.
- **An alien**, when `x - 15 <= alien x < x + 6` and `y - 6 <= alien y < y + 5`. The ball gets its angle, mirrored in x at random, `^ 8`, plus 0 or 1.

The ball waits on the bat for 0x7F passes at the start and for 0x40 when it was caught, or until fire.

## Pills

A brick that breaks and has a pill lets it fall at 3 of 4 chances, when the next one of two places is free. The places take turns. A pill falls 2 pixels a pass from the row of its brick. At y 176 the bat can take it, when `bat <= x + 12` and `x + 12 <= bat + width + gap - 4`. It gives 1000 points, and ends the pill that the bat has: the catch, the ghost, the second bat (it closes), the laser and the large ball. A bat that is not of width 32 goes back to that.

| Type | Pill |
|---|---|
| 1 | twin: a second bat opens to the right, 36 pixels away, 4 pixels a pass |
| 2 | ghost: 3 bats follow, each a quarter of the way back. A ball between the ghost and the bat bounces |
| 3 | catch: the ball stays at the bat |
| 4 | laser: fire at every 8th pass |
| 5 | disruption: 3 balls, and a lost ball of the first 3 places comes back after 10 passes, at another ball, while one is in play |
| 6 | five balls |
| 7 | slow: speed / 2 + 1 |
| 8 | grow |
| 9 | the exits open |
| 10 | shrink |
| 11 | the ground scrolls |
| 12 | a bat |
| 13 | mystery: one of the next table, by the first of the original's bytes at 0x8201 + the low byte of the timer, that has less than 6 in its low 3 bits |

| Value | Mystery |
|---|---|
| 0 | every free place gets a copy of the ball, each with the next angle |
| 1 | large ball: goes through bricks, and breaks the ones that never break |
| 2 | laser that fires at each pass |
| 3, 5 | a stream of balls from the place of the ball, one a pass, each with the next angle, until 16 |
| 4 | 0 and 1 together |

With the large ball, moving bricks break too.

## Aliens

7 places, and as many are used as the layout says. A free place starts an alien when no door moves. The doors take turns: x 0x68 and 0xC8. The door opens in 3 steps of 2 passes, the alien comes down from y -26, 1 pixel a pass, and at y 8 the door closes.

**The walker** goes 1 pixel in one of 8 ways (table at 0xA0C0). An alien takes up `x + 16` and 16 or 17 rows of cells from y + 1, 3 rows when `(y + 1) & 7` is 2 or more, 3 columns when `x & 6` is not 0. When one is an obstacle it turns by 2 ways to one side, or to the other in every 4 passes of 8, up to 5 times. When it walked 14 passes and is at y 0x48 or lower, it takes a new way, by a random -1, 0 or 1. When it has gone 15 passes, x & 14 is 8 and it does not go up, and the cell below is free with an obstacle beside it, it goes down.

**The hopper** has a speed that grows by 1 a pass, and moves by half of it, up to 8 pixels. Something in its way turns the speed round. Each second pass it goes 1 pixel to the side, until something is there.

An alien that the ball, a shot or the bat hits gives 100 points. A walker bursts, for 40 passes. A hopper turns its speed up. An alien is gone at y 0xBC.

## Shots

12 places, 2 beams in each. A shot starts at `bat + 8`, even, y 176, and goes 8 pixels a pass. It hits, in this order: a moving brick, an alien, a brick in one of 3 cells. A moving brick of type 15 stops it with nothing more.

## Moving bricks

8 places. They go 2 pixels a pass, and turn when the next cell is an obstacle: in one pass they stop, in the next they turn, then they go.

## The end of a round

When no brick is left all balls go, and both exits open. The bat leaves at either side: it goes on 1 pixel in 2 frames until its x is less than 0x20, so to 0x1F on the left and round to 0 on the right. Then 100 points for each brick that was left. With none left the counter is 0 and the loop runs 256 times, so a clean round gives 25600.

## The bosses

Cells with colours of their own are the boss, and all hits count, by balls and by shots of any kind.

- **Round 17**: 10 x 6 cells at column 15, row 5. 32 hits. 4 aliens as in other rounds. Its colour goes from 0x43 to 0x42 and back each 4 passes. After a hit it starts at 0x48. When it is gone the exits open, and its place is ground.
- **Round 34**: 6 x 10 cells at column 17, row 5. 16 hits. The 4 places of the aliens are its shots, 3 of them in use. Its mouth has a counter that goes up by 2 a pass: it opens until 0x40, spits 1 shot in each 6th pass when a place is free until 0x80, closes until 0xA2, and stays closed until it is round to 0. A shot starts at x 0x98, y 0x58, falls 3 pixels a pass, and goes to the side by 8 x (bat - 0x90) / 256. A bat that it touches is lost.

A boss breaks up in 7 steps of 2 frames each. A step keeps the pixels that are set in 8 bytes, one for each line. The steps are 7 to 1, from 0xF49E + 8 x step. Step 7 is after the end of that table, in the picture of a life, so most of the boss goes at once.

After round 34: 50 frames, the last text, then the high scores.

## Bats and points

A game has 4 bats. The panel shows one less. One more when the score goes from under 50000 to 50000 or over, once.

A bat that is lost changes back through pictures 6 to 9, then 50 frames, a tune, 150 frames.

## The front

The game starts with the high scores. Any key starts a game. First the story scrolls up, 1 pixel in each 2 frames, until a key.

Five high scores. A score that is higher than one of them gets its place. The player gives 6 letters, with a step in each 18 frames: the right half of the lowest row is the next letter, the left half the one before, the middle rows go to the next place. `@` to `_` turn round. The first letter starts as that of the name that was there. The game starts after the player lets go.

A player who gives the name at 0xFA84 gets the cheat until the game is switched off: after the high scores the text at 0xFA3F shows for 256 frames, and `SPACE` then starts the game at the round that ended the last game, with the same layout.

## Sound

Bank 1 has a player for the AY with 3 voices, tunes and effects. It runs 50 times a second. An effect takes one voice, and the others go on. The table at 0xCFB5 has the voice, and it is A for all but effect 14: its place is one after the end of the table, where 1 stands, voice B.

**A tune** has a list of codes for each voice. A code below 0x60 is a note, 0x68 keeps what sounds, 0x69 and more are silence, and the next byte says how long, by the table of times. The others:

| Code | What |
|---|---|
| 0x80 | the end of the voice |
| 0x82, 0x84 a | return, call |
| 0x86 a | go on at a |
| 0x88 a | 15 bytes for the pitch |
| 0x8A a | 9 bytes for the volume |
| 0x8E a | 32 times |
| 0x92 n, 0x94 | repeat what is between n times |

**The pitch.** Bytes 0 to 3 are how many steps each of 4 parts has, and 4 to 11 what a step adds to the period, 2 bytes for each part. Part 3 comes first, twice, then 2, 1, 0. After that byte 14 decides: 0 the end, 1 to 0x7F the parts again from 3, 0x80 and more the parts again from the first period. Byte 12 is how long the pitch waits at the start, and 13 how many passes a step has.

**The volume** starts at byte 4 and goes up by byte 6 to byte 5, then down by byte 0 to byte 3, and stays there. Byte 7 is how many steps that takes in all. Then it goes down from byte 3 by byte 1, to 0. Byte 2 has no effect. Byte 8 is how many passes a step has. The AY gets an eighth of the volume.

**An effect** has its length, the bits of the mixer, the address of its pitch, the first period, the address of its volume, and the noise.

| Tune | When | Effect | When |
|---|---|---|---|
| 0 | a bat comes in | 1 | the bat hits a ball |
| 1 | the texts | 2 | a brick breaks |
| 2 | the high scores | 3 | the bat is lost |
| 3 | a boss | 5 | a bat more |
| 4 | a bat is lost | 6 | the bat grows |
| | | 7 | a hard brick |
| | | 8 | a shot |
| | | 9 | a ghost turns a ball |
| | | 10 | an alien bursts |
| | | 14 | the bat shrinks |

## Faults of the original

The new game has them too.

- An alien is hit when it is up to 6 pixels above the ball, not up to 14: the game changes the wrong set of registers.
- When a round ends with no brick left, the points for the bricks that are left are counted 256 times.
- An alien can walk out through an open door.
- A boss that breaks up loses most of its picture in the first step.
- A moving brick that is broken goes on, unseen, and still stops shots.
- `2` and a key of the right half of the lowest row at the same time move the bat to the left.

## What no code uses

The items `unused/`: a wait for a key, a second copy of the player, some tables of the player, text of the assembler, and 32 bytes of a pill 14. Gold bricks of some layouts have a pill 14. They never break with a pill: the large ball makes them plain first.
