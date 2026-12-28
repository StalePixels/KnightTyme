-- The registers of the AY at the start of each interrupt of the original, for test/next/music.py.
local K = ...
local regs, sel, hits, n = {}, 0, 0, 0
for i = 0, 13 do regs[i] = 0 end
K.tap = K.cpu.spaces["io"]:install_write_tap(0x0000, 0xFFFF, "ay", function(port, v)
    if port & 0xC002 == 0xC000 then sel = v & 15
    elseif port & 0xC002 == 0x8000 and sel < 14 then regs[sel] = v; if sel == 13 then hits = hits + 1 end end
end)
K.at(0x6A59, function()
    n = n + 1
    local t = {}
    for i = 0, 13 do t[#t + 1] = string.format("%02x", regs[i]) end
    K.log(table.concat(t) .. " " .. hits)
    if n == tonumber(os.getenv("KNIGHT_TICKS")) then K.done() end
end)
