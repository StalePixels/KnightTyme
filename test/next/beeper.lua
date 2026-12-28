-- The time of each change of the speaker, for the game's own sounds. For beeper.py.
local N = assert(loadfile(os.getenv("KNIGHT_LIB")))(...)
local names, on, last, n = {"FIRE", "OPEN", "ASK", "NOTE", "FLIGHT"}, nil, 0, -1
local function now() return manager.machine.time:as_double() end
N.tap = N.cpu.spaces["io"]:install_write_tap(0x0000, 0xFFFF, "fe", function(port, v)
    if on and port & 1 == 0 and v & 16 ~= last then last = v & 16; on[#on + 1] = string.format("%.7f", now()) end
end)
-- `pick` turns into the sounds, one after the other: each comes back to the start of `pick`.
N.on("pick", function(c)
    if on then N.log(names[n + 1] .. " " .. table.concat(on, " ")) end
    n = n + 1
    if n == 5 then manager.machine:exit() return 0xC9 end
    on = {}
    local sp, back = c.state["SP"].value - 2, N.at("pick")
    c.state["SP"].value = sp
    N.mem:write_u8(sp, back & 255); N.mem:write_u8(sp + 1, back >> 8)
    c.state["HL"].value = n
    c.state["PC"].value = N.at("sound") - 1
    return 0
end)
