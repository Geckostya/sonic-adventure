-- a trace of player 0 for Flycast: set LuaFileName to this file in emu.cfg and
-- run flycast.exe on the US disc. each vertical blank whose state changed
-- writes a line to trace.txt beside flycast.exe: the blank's count, the work's
-- address, its mode, its place, its angles, the player's own speed, its
-- flags, and the place's bits. Start is pressed at the 1500th blank, which
-- skips the opening, and the trace ends at the 24000th. play --script's watch 1
-- writes the same of the port, each step, and the first line that differs
-- names the step a run parts at (ENGINE.md, Versions).
--
-- the addresses are the US disc's: player_work at 0x8c78c608 and
-- player_records at 0x8c78c668. the Dreamcast steps the game twice between
-- two blanks, so the trace holds every second step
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
    if line ~= last then out:write(vblanks, " ", line, "\n"); last = line end
  end
  if vblanks % 600 == 0 then out:flush() end
  if vblanks >= 24000 then out:close(); local m = io.open("trace.done", "w"); m:close() end
end
flycast_callbacks = { vblank = vblank }
