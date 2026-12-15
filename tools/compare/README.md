# compare

Plays one scenario twice, in the PC game and in the Dreamcast's as
[Flycast](https://github.com/flyinghead/flycast) emulates it, keeps every
picture each shows, and reports where the two differ.

```sh
python tools/compare/compare.py run tools/compare/scenarios/menu.txt
```

A run takes the US disc (`orig/us/`, and its `.gdi` for the emulator),
`play.exe` built with `VERSION=us`, and Flycast's Windows release unpacked in
`build/flycast/` (2.7 was used). Python needs `numpy`, `Pillow` and, for the
video, `opencv-python`. Everything a run writes goes to
`build/compare/runs/NAME/`:

| File | Holds |
|---|---|
| `report.html` | the page to read, which stands alone: the timeline, the shots, the stretches that differ |
| `report.json` | the same as data |
| `side-by-side.mp4` | port, Dreamcast and their difference, pair by pair |
| `timeline.png` | the run at a glance |
| `diff/` | each difference's picture: port, Dreamcast, difference in red |
| `port/`, `emu/` | each side's pictures and shots |

## Scenarios

A scenario is a script of `play --script` (ENGINE.md, Scripts), of the lines
both sides can play: `pad`, `tap`, `shot` and `quit`, at counts of vsyncs or
`+N`. Comment lines set the rest:

- `# card none` plays with no memory card. Otherwise each side starts with an
  empty one.
- `# region NAME X Y W H` measures a part of each shot apart.
- `# emu-offset N` moves the emulator's lines by N pictures.

`scenarios/` has the opening and the title screen (`boot`), the same with no
card (`boot-nocard`), the demos the title screen plays (`attract`) and the
menus to the start of Sonic's story (`menu`).

## How the sides stay together

The port runs first, headless and unpaced, and `--times` tells the vsync of
each of its pictures. The emulator's side is a Lua script the tool writes for
Flycast: at each vertical blank it reads the display's framebuffer address,
and a change is a picture. It reads the picture from video memory, so the
emulator's window needn't show, and it presses the scenario's buttons.

The emulator loads from a disc, which shows black pictures the port doesn't.
So both sides count the pictures that aren't black, and the emulator plays a
line when its count reaches the port's at the line's vsync. A `shot` is the
full 640 by 480 picture at that count.

## What the report measures

Every picture is kept at 320 by 240. The two runs pair by a time warp over
small copies of the pictures, so a load, a slow frame or a cut that comes
later on one side shifts the pairing and isn't a difference. A side slips
only where it holds a picture or cuts: a picture in the middle of a move
costs eight times as much to leave alone, so a stage's play pairs picture
for picture, and a demo that parts from its recording shows as a difference
at the same time on both sides, not as a pairing of two other moments. A pair's score
is the share of its 8 by 8 blocks whose mean colour differs by more than 28
of 255, the least of the emulator's pictures up to 3 either side, so an
animation a picture out of step doesn't count. Pairs past 12% make a stretch,
and the report shows each stretch's worst pair.

A shot compares pixel by pixel at full size: the share of pixels more than 24
apart, the mean difference, and the whole-pixel shift that fits best. Past
0.5% of pixels a shot is listed as differing. Use shots for an interface,
where a small difference matters, and take them on screens that stand still.

The thresholds are the constants at the top of `report.py`.

## Limits

- The game's events wait for the disc and the voices, so an event's cuts
  fall some pictures apart on the two sides. The warp follows them, but a
  shot taken in a moving scene catches different moments.
- Flycast is an emulator: its framebuffer has thin lines at the left and
  right edges the port doesn't draw, and it can differ from a console.
- The port's `stage`, `steer` and `warp` lines have no like in the emulator,
  so a scenario reaches a stage through the menus or a demo.

## Where a run parts

`trace.lua` has Flycast write player 0's place, angles and speed at each
vertical blank, to the bit, with the camera's and with where the demo's
recording stands, and `play --script` with `watch 1` writes the same of the
port at each step. A demo is a recording of the pad, a sample a step, so a
line of each with the same place in the recording is the same step, and the
two hold the same numbers until the code does something else: the first
pair that differs names the step and the player's mode, and so the function
to read in the disc's code.

Found so: the US disc's board turning in the air, and the third step of a
frame that reads the disc (ENGINE.md, Numbers). With them the reference's
six recorded demos hold Flycast's bits at every frame's end, from their
first step to their last. The US disc's hold them for the first seconds,
6 of Speed Highway, and then part by a last bit of the place: its collision
code was compiled another way, and fuses other products.

A demo other than the first plays at once where `demo_next` is written
before the first starts: `5000 poke demo_next 3` in a script, and
`flycast.memory.write32` at the 5000th blank in `trace.lua`. 1 is Speed
Highway, 3 Ice Cap, 5 Red Mountain, 7 Hot Shelter, 9 Windy Valley and 11
Big's Emerald Coast. The US disc keeps `demo_next` at 0x8c19a8e4 and the
reference at 0x8c1b0844.
