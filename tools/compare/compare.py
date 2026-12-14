#!/usr/bin/env python3
"""Compare the PC game's pictures with the Dreamcast's, as Flycast draws them.

One scenario, a script of play's (ENGINE.md, Scripts), plays twice: by
play.exe, headless, and by Flycast, which a Lua script drives. Each side keeps
every picture the game shows. The pictures pair by their count, the report
lists the stretches of pictures that differ, and the pictures a `shot` line
names compare at full size with a finer measure.

    compare.py run SCENARIO [--out DIR]     play both sides and report
    compare.py port|emu SCENARIO            play one side again
    compare.py report SCENARIO              the report from the kept pictures

A run's files go to build/compare/runs/NAME/: port/ and emu/ hold each side's
pictures, report.html and report.json the differences found.

A scenario's times are the port's vsyncs. The emulator loads from a disc and
shows black pictures while it does, so it plays a line when it has shown as
many pictures that weren't black as the port had at the line's vsync: the
game's lit pictures are the clock both sides keep. A line `# emu-offset N`
gives the emulator's lit pictures before the game's first, BOOT without it.

Only the lines both sides can play are a scenario's: pad, tap, shot, quit,
with times as counts or +N. A line `# card none` plays with no memory card; otherwise each side starts
with an empty one. A line `# region NAME X Y W H` names a part of the
picture the report measures apart, an interface's part among them.
"""
import argparse
import json
import os
import re
import shutil
import struct
import subprocess
import sys
import time

import numpy as np
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))


def find_root():
    at = HERE
    while not os.path.exists(os.path.join(at, "ENGINE.md")):
        up = os.path.dirname(at)
        if up == at:
            sys.exit("compare: no ENGINE.md above " + HERE)
        at = up
    return at


ROOT = find_root()
WORK = os.path.join(ROOT, "build", "compare")
BUTTONS = {
    "c": 1 << 0, "b": 1 << 1, "a": 1 << 2, "start": 1 << 3, "up": 1 << 4,
    "down": 1 << 5, "left": 1 << 6, "right": 1 << 7, "z": 1 << 8, "y": 1 << 9,
    "x": 1 << 10, "d": 1 << 11,
}
# the triggers are axes on the emulator's pad
TRIGGERS = {"l", "r"}
WIDTH, HEIGHT = 640, 480
# the pictures Flycast's BIOS shows before the game's first
BOOT = 0


class Scenario:
    def __init__(self, path):
        self.path = os.path.abspath(path)
        self.name = os.path.splitext(os.path.basename(path))[0]
        self.events = []  # (vsync, command, arguments)
        self.regions = []  # (name, x, y, w, h)
        self.offset = None
        self.end = 0
        self.card = True
        last = 0
        for raw in open(path, encoding="utf-8"):
            line = raw.strip()
            found = re.match(r"#\s*region\s+(\S+)\s+(\d+)\s+(\d+)\s+(\d+)\s+(\d+)", line)
            if found:
                self.regions.append((found[1],) + tuple(int(found[i]) for i in range(2, 6)))
            found = re.match(r"#\s*emu-offset\s+(-?\d+)", line)
            if found:
                self.offset = int(found[1])
            if re.match(r"#\s*card\s+none", line):
                self.card = False
            line = line.split("#")[0].split()
            if not line:
                continue
            if line[0].startswith("+"):
                at = last + int(line[0][1:])
            elif line[0].isdigit():
                at = int(line[0])
            else:
                sys.exit(f"compare: {path}: the emulator can't time \"{raw.strip()}\"")
            if len(line) < 2 or line[1] not in ("pad", "tap", "shot", "quit", "say"):
                sys.exit(f"compare: {path}: the emulator can't play \"{raw.strip()}\"")
            last = at
            self.events.append((at, line[1], line[2:]))
            if line[1] == "quit":
                self.end = at
        if not self.end:
            sys.exit(f"compare: {path}: no quit line")

    def out(self, given=None):
        return given or os.path.join(WORK, "runs", self.name)


# ---------------------------------------------------------------- the port

def port_pictures(directory):
    """each picture the port kept: (picture, vsync, path), in order. the
    vsyncs are --times', which writes a picture's line as the next is given"""
    vsyncs = {}
    times = os.path.join(os.path.dirname(directory), "times.txt")
    for line in open(times) if os.path.exists(times) else []:
        fields = line.split()
        vsyncs[int(fields[0]) + 1] = int(fields[1])
    found = []
    for name in os.listdir(directory):
        match = re.fullmatch(r"pic-(\d+)-t(\d+)\.png", name)
        if match:
            picture = int(match[1])
            found.append((picture, vsyncs.get(picture, 0), os.path.join(directory, name)))
    found.sort()
    # a picture --times has no line for takes the one before's
    for i in range(1, len(found)):
        if found[i][1] < found[i - 1][1]:
            found[i] = (found[i][0], found[i - 1][1], found[i][2])
    return found


def run_port(scenario, out, play=None):
    port = os.path.join(out, "port")
    shutil.rmtree(port, ignore_errors=True)
    os.makedirs(os.path.join(port, "pictures"))
    os.makedirs(os.path.join(port, "shots"))
    play = play or os.path.join(WORK, "port", "play.exe")
    if not os.path.exists(play):
        play = os.path.join(ROOT, "build", "engine", "native-windows-us", "play.exe")
    command = [
        play, "--script", scenario.path, "--headless", "build/dc", "--pace", "0",
        "--pictures", os.path.join(port, "pictures"),
        "--shots", os.path.join(port, "shots"),
        "--times", os.path.join(port, "times.txt"),
        *(["--card", os.path.join(port, "card.bin")] if scenario.card else []), "orig/us", str(scenario.end + 60),
    ]
    began = time.time()
    with open(os.path.join(port, "log.txt"), "w") as log:
        code = subprocess.call(command, cwd=ROOT, stdout=log, stderr=log)
    pictures = port_pictures(os.path.join(port, "pictures"))
    print(f"port: {len(pictures)} pictures in {time.time() - began:.0f} s, exit {code}")
    return pictures


# ------------------------------------------------------------ the emulator

LUA = r"""
-- written by tools/compare/compare.py: plays a scenario and keeps each picture
local OUT = "%(out)s"
local EVENTS = { %(events)s }
local LAST = %(last)d
local MOST = %(most)d
local read32, read16 = flycast.memory.read32, flycast.memory.read16
local input = flycast.input
local frames = io.open(OUT .. "/frames.bin", "wb")
local log = io.open(OUT .. "/log.txt", "w")
local vblanks, pictures, sof = 0, 0, -1
-- the pictures that weren't black, which the scenario's lines count by
local clock = 0
local next_event = 1
local held, tapped, tap_until = 0, 0, -1
local x, y, lt, rt = 0, 0, 0, 0
local shot = nil
local done = false

local function say(...)
  log:write(string.format(...), "\n")
  log:flush()
end

-- the framebuffer the display reads, every STEP'th pixel of every STEP'th row
local function picture(step)
  local ctrl, size = read32(0xa05f8044), read32(0xa05f805c)
  local depth = (ctrl >> 2) & 3
  local bytes = depth == 3 and 4 or depth == 2 and 3 or 2
  local width = ((size & 0x3ff) + 1) * 4 // bytes
  local height = ((size >> 10) & 0x3ff) + 1
  local row = width * bytes + (((size >> 20) & 0x3ff) - 1) * 4
  if bytes == 3 or width ~= 640 or height ~= 480 then
    return nil
  end
  local base = 0xa5000000 + (read32(0xa05f8050) & 0x7fffff)
  local read = bytes == 4 and read32 or read16
  local format = (bytes == 4 and "<I4" or "<I2"):rep(width // step)
  local rows, values = {}, {}
  local lit = 0
  for line = 0, height - 1, step do
    local at = base + line * row
    local n = 0
    for column = 0, width - 1, step do
      n = n + 1
      local value = read(at + column * bytes)
      values[n] = value
      lit = lit | value
    end
    rows[#rows + 1] = string.pack(format, table.unpack(values, 1, n))
  end
  lit = lit & (bytes == 4 and 0xf0f0f0 or depth == 1 and 0xe71c or 0x739c)
  return table.concat(rows), width // step, height // step, bytes, depth, lit ~= 0
end

local function apply()
  local now = held | tapped
  input.releaseButtons(1, 0xffff & ~now)
  input.pressButtons(1, now)
  input.setAxis(1, 1, x)
  input.setAxis(1, 2, y)
  input.setAxis(1, 5, lt)
  input.setAxis(1, 6, rt)
end

local function play(event)
  local kind = event[2]
  if kind == "pad" then
    held, x, y, lt, rt = event[3], event[4], event[5], event[6], event[7]
  elseif kind == "tap" then
    tapped, tap_until = event[3], vblanks + event[4]
  elseif kind == "shot" then
    shot = event[3]
  elseif kind == "quit" then
    done = true
  end
  say("%%d picture %%d clock %%d: %%s", vblanks, pictures, clock, kind)
end

local function vblank()
  if done then
    return
  end
  vblanks = vblanks + 1
  local now = read32(0xa05f8050)
  if now ~= sof then
    sof = now
    pictures = pictures + 1
    local pixels, width, height, bytes, depth, lit = picture(2)
    if lit then
      clock = clock + 1
    end
    if pixels then
      frames:write(string.pack("<I4I4I2I2I2I2", vblanks, pictures, width, height, bytes, depth), pixels)
    end
    if shot and pixels then
      local full, w, h, b, d = picture(1)
      local file = io.open(OUT .. "/shots/" .. shot .. ".raw", "wb")
      file:write(string.pack("<I4I4I2I2I2I2", vblanks, pictures, w, h, b, d), full)
      file:close()
      shot = nil
    end
    while next_event <= #EVENTS and EVENTS[next_event][1] <= clock do
      play(EVENTS[next_event])
      next_event = next_event + 1
    end
  end
  if tapped ~= 0 and vblanks >= tap_until then
    tapped = 0
  end
  apply()
  if vblanks %% 600 == 0 then
    say("%%d picture %%d", vblanks, pictures)
  end
  if not done and (pictures >= LAST or vblanks >= MOST) then
    say("gave up")
    done = true
  end
  if done then
    frames:close()
    say("done at %%d picture %%d", vblanks, pictures)
    log:close()
    local mark = io.open(OUT .. "/done", "w")
    mark:close()
  end
end

flycast_callbacks = { vblank = vblank }
"""

CONFIG = """[config]
Dreamcast.Cable = 0
Dreamcast.Region = 1
Dreamcast.Broadcast = 0
Dreamcast.Language = 1
rend.EmulateFramebuffer = yes
rend.Resolution = 480
rend.WideScreen = no
rend.ShowFPS = no
pvr.rend = 0
LuaFileName = flycast.lua
[audio]
backend = null
[input]
device1 = 0
device1.1 = %(card)d
device1.2 = 10
device2 = 10
device3 = 10
device4 = 10
[window]
width = 640
height = 480
maximized = no
fullscreen = no
"""


def lua_events(scenario, to_picture, axis=1):
    rows = []
    for at, command, arguments in scenario.events:
        picture = to_picture(at)
        if command == "pad":
            names = [a for a in arguments if not re.fullmatch(r"-?\d+", a)]
            numbers = [int(a) for a in arguments if re.fullmatch(r"-?\d+", a)] + [0, 0]
            mask = sum(BUTTONS.get(n, 0) for n in names)
            rows.append("{%d, \"pad\", %d, %d, %d, %d, %d}" % (
                picture, mask, numbers[0] * axis, numbers[1] * axis,
                255 * axis if "l" in names else 0, 255 * axis if "r" in names else 0))
        elif command == "tap":
            names = [a for a in arguments if not a.isdigit()]
            counts = [int(a) for a in arguments if a.isdigit()] + [4]
            rows.append("{%d, \"tap\", %d, %d}" % (
                picture, sum(BUTTONS.get(n, 0) for n in names), counts[0]))
        elif command == "shot":
            rows.append("{%d, \"shot\", \"%s\"}" % (picture, arguments[0]))
        elif command == "quit":
            rows.append("{%d, \"quit\"}" % picture)
    return ", ".join(rows)


def find(names, what):
    for name in names:
        if name and os.path.exists(name):
            return name
    sys.exit("compare: no " + what)


def run_emu(scenario, out, pictures, offset, flycast=None, disc=None, speed_note=True):
    emu = os.path.join(out, "emu")
    shutil.rmtree(emu, ignore_errors=True)
    os.makedirs(os.path.join(emu, "shots"))
    home = os.path.join(WORK, "flycast")
    source = find([flycast, os.environ.get("FLYCAST"), os.path.join(home, "flycast.exe"),
                   os.path.join(ROOT, "build", "flycast", "flycast.exe")], "flycast.exe")
    os.makedirs(home, exist_ok=True)
    if os.path.abspath(source) != os.path.abspath(os.path.join(home, "flycast.exe")):
        shutil.copy(source, os.path.join(home, "flycast.exe"))
    discs = [disc, os.environ.get("SA1_GDI")]
    for directory in (os.path.join(ROOT, "orig", "us"),
                      os.path.expanduser("~/Downloads/sonic-adventure-usa-en-ja-fr-de-es-rev-a-track-1")):
        if os.path.isdir(directory):
            discs += [os.path.join(directory, n) for n in os.listdir(directory) if n.endswith(".gdi")]
    disc = find(discs, "disc: give --disc FILE.gdi")
    import bisect
    import report
    ticks = [tick for _, tick, _ in pictures]
    lit = np.cumsum(report.lit(report.load_port(pictures, os.path.join(out, "port", "frames.npy"))))

    def to_picture(vsync):
        # the port's pictures that weren't black before the vsync, which the
        # emulator plays the line after as many of its own
        at = bisect.bisect_left(ticks, vsync)
        return int(lit[min(at, len(lit) - 1)]) + offset

    last = len(pictures) * 3 + 3600
    with open(os.path.join(home, "emu.cfg"), "w") as config:
        config.write(CONFIG % {"card": 1 if scenario.card else 10})
    # a fresh card each run, as the port has none
    shutil.rmtree(os.path.join(home, "data"), ignore_errors=True)
    with open(os.path.join(home, "flycast.lua"), "w") as lua:
        lua.write(LUA % {
            "out": emu.replace("\\", "/"), "events": lua_events(scenario, to_picture),
            "last": last, "most": scenario.end * 3 + 3600,
        })
    began = time.time()
    process = subprocess.Popen([os.path.join(home, "flycast.exe"), disc], cwd=home,
                               stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    try:
        while process.poll() is None and not os.path.exists(os.path.join(emu, "done")):
            time.sleep(0.5)
            if time.time() - began > scenario.end / 8 + 600:
                print("emu: gave up waiting")
                break
    finally:
        if process.poll() is None:
            process.kill()
            process.wait()
    count = unpack_emu(emu)
    print(f"emu: {count} pictures in {time.time() - began:.0f} s")


def decode(pixels, width, height, size, depth):
    if size == 4:
        data = np.frombuffer(pixels, dtype=np.uint8).reshape(height, width, 4)
        return data[:, :, [2, 1, 0]].copy()
    data = np.frombuffer(pixels, dtype="<u2").reshape(height, width).astype(np.uint32)
    if depth == 1:
        r, g, b = (data >> 11) & 31, (data >> 5) & 63, data & 31
        return np.dstack([r * 255 // 31, g * 255 // 63, b * 255 // 31]).astype(np.uint8)
    r, g, b = (data >> 10) & 31, (data >> 5) & 31, data & 31
    return np.dstack([r * 255 // 31, g * 255 // 31, b * 255 // 31]).astype(np.uint8)


HEAD = struct.Struct("<IIHHHH")


def unpack_emu(emu):
    """frames.bin to frames.npy (N, 240, 320, 3) and index.json; shots to PNGs"""
    index, frames = [], []
    path = os.path.join(emu, "frames.bin")
    if os.path.exists(path):
        with open(path, "rb") as file:
            while True:
                head = file.read(HEAD.size)
                if len(head) < HEAD.size:
                    break
                vblank, picture, width, height, size, depth = HEAD.unpack(head)
                pixels = file.read(width * height * size)
                if len(pixels) < width * height * size:
                    break
                index.append((picture, vblank))
                frames.append(decode(pixels, width, height, size, depth))
    np.save(os.path.join(emu, "frames.npy"), np.array(frames, dtype=np.uint8))
    json.dump(index, open(os.path.join(emu, "index.json"), "w"))
    if frames and os.path.exists(path):
        os.remove(path)
    shots = os.path.join(emu, "shots")
    for name in os.listdir(shots) if os.path.isdir(shots) else []:
        if name.endswith(".raw"):
            data = open(os.path.join(shots, name), "rb").read()
            vblank, picture, width, height, size, depth = HEAD.unpack(data[:HEAD.size])
            Image.fromarray(decode(data[HEAD.size:], width, height, size, depth)).save(
                os.path.join(shots, name[:-4] + ".png"))
            json.dump({"picture": picture, "vblank": vblank},
                      open(os.path.join(shots, name[:-4] + ".json"), "w"))
            os.remove(os.path.join(shots, name))
    return len(frames)


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("action", choices=["run", "port", "emu", "report"])
    parser.add_argument("scenario")
    parser.add_argument("--out")
    parser.add_argument("--play", help="play.exe, build/compare/port/play.exe by default")
    parser.add_argument("--flycast", help="flycast.exe")
    parser.add_argument("--disc", help="the disc's .gdi")
    parser.add_argument("--offset", type=int, help="the emulator's pictures before the game's first")
    arguments = parser.parse_args()
    scenario = Scenario(arguments.scenario)
    out = scenario.out(arguments.out)
    os.makedirs(out, exist_ok=True)
    offset = arguments.offset if arguments.offset is not None else scenario.offset
    if arguments.action in ("run", "port"):
        pictures = run_port(scenario, out, arguments.play)
    else:
        pictures = port_pictures(os.path.join(out, "port", "pictures"))
    if arguments.action in ("run", "emu"):
        run_emu(scenario, out, pictures, BOOT if offset is None else offset, arguments.flycast, arguments.disc)
    if arguments.action in ("run", "report"):
        import report
        report.write(scenario, out, BOOT if offset is None else offset)


if __name__ == "__main__":
    main()
