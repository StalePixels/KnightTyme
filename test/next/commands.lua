-- Plays the command cases of test/rules/rules.py on the Next, for commands.py. It writes the log of
-- test/rules/cases.lua, without the windows.
local N = assert(loadfile(os.getenv("KNIGHT_LIB")))(...)
local cases, case, n, seed, why, first, begun = {}, nil, 0, 0, 1, true, false
for line in io.lines(os.getenv("KNIGHT_CASES")) do
    local s, arg = line:match("^case (%d+) command ?(%S*)")
    local a, v = line:match("^(%x+) (%x+)$")
    if s then cases[#cases + 1] = {seed = tonumber(s), arg = arg, set = {}}
    elseif a then local t = cases[#cases].set; t[#t + 1] = {tonumber(a, 16), tonumber(v, 16)} end
end
-- Offsets in more_t of what the original has by itself, and of its lists.
local more = {[0x5C94] = 0, [0x5C95] = 1, [0x6445] = 7, [0x644A] = 8, [0x644B] = 9, [0x647B] = 10, [0x6490] = 11,
    [0x6481] = 12, [0x6482] = 13, [0x6483] = 14, [0x6484] = 15, [0x647F] = 16, [0x648F] = 17, [0x9B8A] = 168, [0x9B8E] = 169, [0x9B92] = 170, [0x646B] = 171}
local order = {0x5C94, 0x5C95, 0x6445, 0x644A, 0x644B, 0x647B, 0x6490, 0x648F, 0x6481, 0x646B, 0x6482, 0x6483, 0x6484, 0x647F, 0x9B8A, 0x9B8E, 0x9B92}
local reels = os.getenv("KNIGHT_REELS")
local base
local function get(a)
    if a < 0x63D0 and a >= 0x61B4 then return N.orig(a) end
    if a >= 0x64AE and a < 0x64AE + 50 then return N.read("more", 18 + a - 0x64AE) end
    if a >= 0x97D5 and a < 0x9839 then return N.read("more", 68 + a - 0x97D5) end
    return N.read("more", more[a])
end
local function state()
    local t = {}
    for a = 0x61B4, 0x63CF do t[#t + 1] = string.format("%02x", (a == 0x6246 or a == 0x6247) and 0 or get(a)) end
    for a = 0x64AE, 0x64AE + 49 do t[#t + 1] = string.format("%02x", get(a)) end
    for a = 0x97D5, 0x9838 do t[#t + 1] = string.format("%02x", get(a)) end
    for _, a in ipairs(order) do t[#t + 1] = string.format("%02x", get(a)) end
    return table.concat(t)
end
local function random()
    seed = (seed * 1103515245 + 12345) & 0x7FFFFFFF
    return seed >> 16
end
-- As in test/rules/cases.lua.
local function aimed(lines)
    local v = case.arg:match("^(-?%d+)")
    if v then
        case.arg = case.arg:gsub("^-?%d+,?", "")
        v = tonumber(v)
        if v ~= 99 then return (v < 0 and v + lines or v) % lines, true end
    end
end
local pages = {[4] = 55, [6] = 57}
local function byte(bank, a) return N.ram(pages[bank] + ((a - 0xC000) >> 13), a & 0x1FFF, 1):byte() end
local quick = {"step_wait", "frame_wait", "rules_tick", "sound", "press_fire", "beam", "magic", "flight", "flight_step", "flight_end",
    "flight_arrive", "show_wait", "screen_whole", "screen_back", "view_room", "face", "show_panel"}
for _, f in ipairs(quick) do
    N.on(f, function() if begun then if f == "press_fire" then N.log("wait") end return 0xC9 end end)
end
N.on("rules_pass", function(c)
    if not begun then
        begun, base = true, {}
        for i = 0, 539 do base[i] = N.read("game", i) end
        for i = 0, 171 do base[1000 + i] = N.read("more", i) end
    else N.log("stop " .. why); N.log("state " .. state()) end
    n = n + 1
    case = cases[n]
    if not case then manager.machine:exit() return end
    seed, why = case.seed, 1
    for i = 0, 539 do N.write("game", i, base[i]) end
    for i = 0, 171 do N.write("more", i, base[1000 + i]) end
    for _, s in ipairs(case.set) do
        if s[1] < 0x63D0 and s[1] >= 0x61B4 then N.orig_set(s[1], s[2]) else N.write("more", more[s[1]], s[2]) end
    end
    N.write("more", 172, 3)
    N.log("case")
    c.state["PC"].value = N.at("rules_command") - 1
    return 0
end)
-- A game that is over goes on as a command that ends, so that the next case can start.
N.on("game_over", function() if begun then why = 2 end end)
N.on("stop", function(c) if begun and why == 2 then c.state["HL"].value = 1; N.write("more", 2, 1) end end)
local function text(c, sp)
    local mem = N.mem
    local bank, a, k = mem:read_u8(sp + 2), mem:read_u8(sp + 3) + 256 * mem:read_u8(sp + 4), mem:read_u8(sp + 5)
    while k > 0 do if byte(bank, a) == 0 then k = k - 1 end a = a + 1 end
    N.log(string.format("text %d %04x", a < 0xC000 and 0 or bank, a))
end
N.on("text_nth", function(c) if begun then text(c, c.state["SP"].value) return 0xC9 end end)
N.on("command_nth", function(c) if begun then text(c, c.state["SP"].value) return 0xC9 end end)
N.on("command_new", function() if begun then N.log("text 6 c357") return 0xC9 end end)
N.on("number", function(c)
    if not begun then return end
    local sp, mem = c.state["SP"].value, N.mem
    N.log(string.format("number %d %04x %d", mem:read_u8(sp + 2), mem:read_u8(sp + 3) + 256 * mem:read_u8(sp + 4), mem:read_u8(sp + 5)))
end)
local function view(name)
    local a = N.at_raw(name)
    return N.ram(32 + ((a - 0xC000) >> 13), a & 0x1FFF, 1):byte()
end
N.on("pick", function(c)
    if first then first = false; c.state["HL"].value = 6; return 0xC9 end
    if not begun then return end
    local lines = view("window_c__y2") - view("window_c__y1") - view("window_c__head")
    local p = random() % lines
    p = aimed(lines) or p
    N.log(string.format("pick %d of %d", p, lines))
    c.state["HL"].value = p
    return 0xC9
end)
N.on("reels", function(c)
    if not begun then return end
    local d = {48 + random() % 10, 48 + random() % 10, 48 + random() % 10}
    if seed & 0x1000 ~= 0 then for i = 1, 3 do d[i] = reels:byte(N.read("more", 0) * 3 + i) end end
    N.log(string.format("reels %c%c%c", d[1], d[2], d[3]))
    local sp = c.state["SP"].value
    local to = N.mem:read_u8(sp + 2) + 256 * N.mem:read_u8(sp + 3)
    for i = 1, 3 do N.mem:write_u8(to + i - 1, d[i]) end
    return 0xC9
end)
