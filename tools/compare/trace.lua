-- a trace of player 0 for Flycast: set LuaFileName to this file in emu.cfg and
-- run flycast.exe on the US disc. each vertical blank whose state changed
-- writes a line to trace.txt beside flycast.exe: the blank's count, the work's
-- address, its mode, its place, its angles, the player's own speed, its
-- flags and the place's bits; then, between bars, the motion's words from
-- its speed to its drive, the record's from its level to its ground flags,
-- the camera's angles and place, and where the demo's recording stands with
-- the frame's step. Start is pressed at the 1500th blank, which skips the
-- opening, and the trace ends at the 20700th. play --script's watch 1 writes
-- the same of the port, each step. a line of each with the same place in the
-- recording is the same step of the demo, and the first pair that differs
-- names the step a run parts at (ENGINE.md, Versions).
--
-- the console runs a frame's two steps between two blanks, so the trace
-- holds every second step, and a blank that falls inside a slow frame holds
-- a step half done.
--
-- the addresses are the US disc's, and the reference's in brackets:
-- player_work 0x8c78c608 [0x8c795180], player_motion 0x8c78c628
-- [0x8c7951a0], player_records 0x8c78c668 [0x8c7951e0], camera_work
-- 0x8c18b7ec [0x8c1a1290], recording_next 0x8c19a8e8 [0x8c1b0848] and
-- frame_step 0x8c754ecc [0x8c75da24]
local read32 = flycast.memory.read32
local input = flycast.input
local out = io.open("trace.txt", "w")
local vblanks = 0
local last = ""
local function f(a) return string.unpack("<f", string.pack("<I4", read32(a))) end
local function vblank()
  vblanks = vblanks + 1
  if vblanks >= 1500 and vblanks < 1510 then input.pressButtons(1, 8) else input.releaseButtons(1, 0xffff) end
  local w = read32(0x8c78c608)
  if w >= 0x8c000000 and w < 0x8d000000 then
    local r = read32(0x8c78c668)
    local sx, sy, sz = 0, 0, 0
    if r >= 0x8c000000 and r < 0x8d000000 then sx, sy, sz = f(r + 56), f(r + 60), f(r + 64) end
    local line = string.format("%08x %d %.4f %.4f %.4f %04x %04x %04x %.5f %.5f %.5f %04x", w, read32(w) & 0xff, f(w + 0x20), f(w + 0x24), f(w + 0x28),
      read32(w + 0x14) & 0xffff, read32(w + 0x18) & 0xffff, read32(w + 0x1c) & 0xffff, sx, sy, sz, read32(w + 4) & 0xffff)
    line = line .. string.format(" %08x %08x %08x", read32(w + 0x20), read32(w + 0x24), read32(w + 0x28))
    local m = read32(0x8c78c628)
    if r >= 0x8c000000 and r < 0x8d000000 and m >= 0x8c000000 and m < 0x8d000000 then
      line = line .. " |"
      for i = 0, 12 do line = line .. string.format(" %08x", read32(m + 4 + i * 4)) end
      line = line .. " |"
      for i = 0, 17 do line = line .. string.format(" %08x", read32(r + 0x1c + i * 4)) end
    end
    local c = read32(0x8c18b7ec)
    if c >= 0x8c000000 and c < 0x8d000000 then
      line = line .. string.format(" | cam %08x %08x %08x %08x %08x %08x", read32(c + 0x14), read32(c + 0x18), read32(c + 0x1c), read32(c + 0x20), read32(c + 0x24), read32(c + 0x28))
    end
    line = line .. string.format(" | rec %08x %d", read32(0x8c19a8e8), read32(0x8c754ecc))
    if line ~= last then out:write(vblanks, " ", line, "\n"); last = line end
  end
  if vblanks % 600 == 0 then out:flush() end
  if vblanks >= 20700 then out:close(); local m = io.open("trace.done", "w"); m:close() end
end
flycast_callbacks = { vblank = vblank }
