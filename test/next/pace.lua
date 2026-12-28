-- Walks and jumps through the rooms and measures time, for pace.py: frames for each step, the
-- video lines that a step needs, and frames for a new room.
local N = assert(loadfile(os.getenv("KNIGHT_LIB")))(...)
local first, last, pass, steps, room_from = true, nil, 0, 0, nil
local keys = "RRRRRRRRRRRRRRRRRrrrrrrRRRRRRRR.rRRRR"
local bits = {R = 2, L = 1, U = 4, r = 6, ["."] = 0}
local function line() return N.cpu.spaces["program"] and manager.machine.screens[":screen"]:vpos() end
N.on("pick", function(c) if first then first = false; c.state["HL"].value = 6; return 0xC9 end end)
N.on("keys_now", function(c)
    if first then return end
    local i = (steps // 20) % #keys + 1
    c.state["HL"].value = bits[keys:sub(i, i)]
    return 0xC9
end)
N.on("view_room", function() room_from = N.frame end)
N.on("rules_enter", function() N.orig_set(0x61BC, 100) end)
N.on("show_step", function()
    steps = steps + 1
    if room_from then N.log("room " .. N.read("more", 1) .. " " .. N.frame - room_from); room_from, last = nil, nil end
    if last then N.log("step " .. N.frame - last) end
    last = N.frame
    N.log(string.format("at %d %d %d %d", N.read("more", 1), N.orig(0x6244), N.orig(0x6245), N.read("hero_x")))
    if steps == tonumber(os.getenv("KNIGHT_STEPS")) then manager.machine:exit() end
end)
