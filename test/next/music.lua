-- The registers of the first AY at the start of each tick of the player, for music.py.
local N = assert(loadfile(os.getenv("KNIGHT_LIB")))(...)
local regs, sel, hits, n = {}, 0, 0, 0
for i = 0, 13 do regs[i] = 0 end
N.tap = N.cpu.spaces["io"]:install_write_tap(0x0000, 0xFFFF, "ay", function(port, v)
    if port & 0xC002 == 0xC000 then sel = v & 15
    elseif port & 0xC002 == 0x8000 and sel < 14 then regs[sel] = v; if sel == 13 then hits = hits + 1 end end
end)
N.on("music_start", function() hits = 0; for i = 0, 13 do regs[i] = 0 end end)
N.on("music_tick", function()
    n = n + 1
    local t = {}
    for i = 0, 13 do t[#t + 1] = string.format("%02x", regs[i]) end
    N.log(table.concat(t) .. " " .. hits)
    if n == tonumber(os.getenv("KNIGHT_TICKS")) then manager.machine:exit() end
end)
