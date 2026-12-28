-- Plays cases of test/rules/rules.py on the Next: KNIGHT_CASES is the file, for play.py. It writes the
-- same log as the original does.
local N = assert(loadfile(os.getenv("KNIGHT_LIB")))(...)
local bits = {L = 1, R = 2, U = 4, D = 8, F = 16, l = 5, r = 6}
local cases, case, n, steps, first = {}, nil, 0, 0, true
for line in io.lines(os.getenv("KNIGHT_CASES")) do
    local arg = line:match("^case %d+ walk (%S+)")
    local a, v = line:match("^(%x+) (%x+)$")
    if arg then cases[#cases + 1] = {arg = arg, set = {}}
    elseif a then local s = cases[#cases].set; s[#s + 1] = {tonumber(a, 16), tonumber(v, 16)} end
end
local more = {[0x5C94] = 0, [0x5C95] = 1, [0x6490] = 11}
N.on("pick", function(c) if first then first = false; c.state["HL"].value = 6; return 0xC9 end end)
N.on("press_fire", function() return 0xC9 end)
local fresh = true
local function start(c)
    n, steps, fresh = n + 1, 0, false
    case = cases[n]
    if not case then manager.machine:exit() return end
    N.log("case")
    for i = 0, 7 do N.write("more", 2 + i, i == 0 and 1 or 0) end
    for _, s in ipairs(case.set) do
        if more[s[1]] then N.write("more", more[s[1]], s[2]) else N.orig_set(s[1], s[2]) end
    end
    N.orig_set(0x6248, 0); N.orig_set(0x6249, 0); N.orig_set(0x61BC, 100)
end
N.on("rules_enter", function(c) if not first and fresh then start(c) end end)
N.on("rules_tick", function() return 0xC9 end)
N.on("keys_now", function(c)
    if not case then return end
    local i = (steps // 8) % #case.arg + 1
    c.state["HL"].value = bits[case.arg:sub(i, i)] or 0
    return 0xC9
end)
N.on("show_step", function(c)
    if not case then return end
    N.log(string.format("at %d %d %d", N.read("more", 1), N.orig(0x6244), N.orig(0x6245)))
    steps = steps + 1
    if steps == 400 then fresh = true; c.state["HL"].value = 1; c.state["PC"].value = N.at("stop") - 1; return 0 end
end)
N.on("game_over", function(c) if case then fresh = true; c.state["HL"].value = 1; c.state["PC"].value = N.at("stop") - 1; return 0 end end)
