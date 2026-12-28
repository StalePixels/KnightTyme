-- Saves a game with GADGET X, changes the state, loads it, and compares. For save.py.
local N = assert(loadfile(os.getenv("KNIGHT_LIB")))(...)
local picks = {6}               -- PLAY GAME
local kept, passes, phase = nil, 0, 0
local function state()
    local t = {}
    for i = 0, 539 do t[#t + 1] = string.format("%02x", N.read("game", i)) end
    for i = 0, 1 do t[#t + 1] = string.format("%02x", N.read("more", i)) end
    return table.concat(t)
end
N.on("pick", function(c)
    local p = table.remove(picks, 1)
    N.log("pick " .. tostring(p))
    c.state["HL"].value = p or 0
    return 0xC9
end)
N.on("show_wait", function() return 0xC9 end)
N.on("keys_wait_up", function() return 0xC9 end)
N.on("rules_tick", function() return 0xC9 end)
local function command(c, list)
    picks = list
    c.state["PC"].value = N.at("rules_command") - 1
    return 0
end
N.on("rules_pass", function(c)
    passes = passes + 1
    if passes < 5 then return end
    phase = phase + 1
    if phase == 1 then
        N.orig_set(0x61B5, 77); N.orig_set(0x62D9, 9); N.orig_set(0x61BC, 90)
        return command(c, {6, 0, 0, 5})     -- READ, GADGET X, EXECUTE, SAVE
    elseif phase == 2 then
        N.orig_set(0x61B5, 5); N.orig_set(0x62D9, 1); N.write("more", 0, 3); N.orig_set(0x61BC, 90)
        return command(c, {6, 0, 0, 6})     -- LOAD
    elseif phase == 3 then
        N.log(string.format("fuel %d thing %d planet %d", N.orig(0x61B5), N.orig(0x62D9), N.read("more", 0)))
        manager.machine:exit()
    end
end)
