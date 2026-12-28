-- A whole game on the Next, from the title to the end, for story.py. He is put into the rooms, and all
-- the rest goes through the menus: each pick is by what the line says, not by its number.
local N = assert(loadfile(os.getenv("KNIGHT_LIB")))(...)
local mem = N.mem
local menu, wants, first, passes = {}, {}, true, 0
local shots = os.getenv("KNIGHT_SHOTS")
local function shot(name) if shots then N.log("shot " .. name); manager.machine.video:snapshot() end end
local function stack(c, k) return mem:read_u8(c.state["SP"].value + k) end
local THINGS, PLANETS, COMMANDS, WHO, LINE = 0xE15C, 0xE602, 0xC548, 0x8AC8, 0xC354

N.on("menu", function() menu = {} end)
N.on("text_nth", function(c)
    local a, k = stack(c, 3) + 256 * stack(c, 4), stack(c, 5)
    if a == THINGS then menu[#menu + 1] = "thing " .. k
    elseif a == PLANETS then menu[#menu + 1] = "planet " .. k
    elseif a == COMMANDS then menu[#menu + 1] = "command " .. k + 5
    elseif a == WHO then menu[#menu + 1] = "who " .. N.read("who") end
end)
N.on("pick", function(c)
    if first then shot("title"); first = false; c.state["HL"].value = 6; return 0xC9 end
    local want, line = table.remove(wants, 1), nil
    assert(want, "a menu that the story does not expect: " .. table.concat(menu, ", "))
    if type(want) == "number" then line = want
    else
        for i, s in ipairs(menu) do if s == want then line = i - 1 end end
        assert(line, "no line " .. want .. " in: " .. table.concat(menu, ", "))
        if want:match("^command") then line = line + 5 end
    end
    c.state["HL"].value = line
    return 0xC9
end)
local over
N.on("game_over", function(c)
    N.log(string.format("end %x", stack(c, 3) + 256 * stack(c, 4)))
    over = true
end)
N.on("press_fire", function() if over then shot("end"); N.log("done"); manager.machine:exit() end return 0xC9 end)
N.on("show_wait", function(c) if c.state["HL"].value & 255 == 0 then shot("wait"); return 0xC9 end end)
N.on("keys_wait_up", function() return 0xC9 end)
for _, f in ipairs({"flight_step", "flight", "flight_arrive", "magic", "beam", "rules_tick", "sound"}) do
    N.on(f, function() return 0xC9 end)
end
local digits
N.on("reels", function(c)
    local to = stack(c, 2) + 256 * stack(c, 3)
    for i = 1, 3 do mem:write_u8(to + i - 1, digits:byte(i)) end
    return 0xC9
end)

local next_step
local function go(room, x, y)
    N.write("more", 1, room); N.orig_set(0x6244, x); N.orig_set(0x6245, y or 120); N.orig_set(0x61BC, 100)
    coroutine.yield("rules_enter")
    coroutine.yield()                   -- a pass in the room: its dangers are real
end
local function command(...)
    wants = {...}
    coroutine.yield("rules_command")
    assert(#wants == 0, "the command ended before " .. tostring(wants[1]))
end
local function holds(from, n) for i = 0, 4 do if N.orig(from + i) == n then return true end end end
local function carries(n) return holds(0x624C, n) end
local function worn(n) return holds(0x6251, n) end
local function pick_up(n, room)
    assert(N.orig(0x62D6 + 3 * n) == room, "object " .. n .. " is not in room " .. room)
    local x, row = N.orig(0x62D7 + 3 * n), N.orig(0x62D8 + 3 * n)
    go(room, x * 8, (row - 3) * 8)
    command(0, 0)
    assert(carries(n), "he has no object " .. n)
end
local function take(n, who) command(2, "who " .. who, "thing " .. n, 0); assert(carries(n), "not taken: " .. n) end
local function give(n, who) command(3, "thing " .. n, "who " .. who, 0); assert(holds(0x6256 + 5 * who, n), "not given: " .. n) end
local function wear(n) command("command 12", 0, "thing " .. n, 0); assert(worn(n), "not worn: " .. n) end
local function unwear(n) command("command 12", 1, "thing " .. n, 0); assert(carries(n), "still worn: " .. n) end
local function drop(n) command(1, "thing " .. n, 0); assert(not carries(n), "not dropped: " .. n) end
local function help(who) command("command 5", "who " .. who, 3, 0) end
local function person(who) return N.orig(0x62A6 + 3 * who) end
local function planet() return N.read("more", 0) end
local chart, silent = {}, {[18] = 1, [22] = 1, [30] = 1, [32] = 1, [47] = 1}   -- planets with nobody
local function fly(to)
    for i = 0, 63 do chart[i] = N.ram(48 + ((0xADF6 - 0x6680 + i) >> 13), (0xADF6 - 0x6680 + i) & 0x1FFF, 1):byte() end
    local away = N.read("more", 11) & 1 == 1
    local cost = away and 40 or 8
    -- Widest first over planets, with the most fuel at each. A way must leave enough fuel to go on.
    local function filled(p, fuel)
        local gives = silent[p] and 0 or N.orig(0x636C + 2 * p)
        return gives == 255 and 200 or math.min(200, fuel + gives)
    end
    local best, now, way = {}, {{planet(), N.orig(0x61B5), {}}}, nil
    while not way do
        local after = {}
        for _, s in ipairs(now) do
            local p, fuel, path = s[1], s[2], s[3]
            for i = 0, 63 do if chart[i] == p then for dy = -1, 1 do for dx = -1, 1 do
                local x, y = i % 8 + dx, i // 8 + dy
                local q = x >= 0 and x < 8 and y >= 0 and y < 8 and chart[8 * y + x] or 0
                if q ~= 0 and q ~= p and fuel > cost and (q ~= 22 or away) then
                    local f = filled(q, fuel - cost)
                    if f > (best[q] or 0) then
                        best[q] = f
                        local t = {table.unpack(path)}; t[#t + 1] = q
                        after[#after + 1] = {q, f, t}
                        if q == to and (f > 2 * cost or to == 32) then way = t end
                    end
                end
            end end end end
        end
        now = after
        assert(way or #now > 0, "no way to planet " .. to)
    end
    for _, p in ipairs(way) do
        go(1, 120)
        -- A slow flight needs less fuel. With the lifeboat away, pirates wait for the slow ones.
        command("command 13", "planet " .. p, N.read("more", 11) & 1 == 1 and 4 or 0, 0)
        assert(planet() == p, "the ship is not at " .. p)
        N.log("at planet " .. p .. ", fuel " .. N.orig(0x61B5))
        if N.orig(0x61B5) < 190 and N.orig(0x636C + 2 * p) > 0 and not silent[p] then
            command("command 15", 1, 0)
            N.log("fuel " .. N.orig(0x61B5))
        end
    end
end
local function beam(to, from_x, from_y)
    digits = to
    if from_x then go(N.read("more", 1), from_x, from_y) else go(2, 120) end
    command("command 14", 0)
    N.log("beamed to room " .. N.read("more", 1))
end
local function bolt() N.orig_set(0x61C0, 100); command("command 10", 4, 0) end

local trace = os.getenv("KNIGHT_TRACE")
if trace then
    N.each = function() if N.frame % 500 == 0 then N.log(string.format("frame %d pc %04x sp %04x", N.frame, N.cpu.state["PC"].value, N.cpu.state["SP"].value)) end end
    for _, f in ipairs({"window", "menu", "stop", "view_room", "load_wall", "room_to_screen", "rules_command", "show_wait"}) do N.on(f, function(c) N.log(N.frame .. " " .. f .. " " .. (c.state["HL"].value & 255)) end) end
end
local story = coroutine.create(function()
    -- The identity card
    go(3, 100); drop(7); help(9)
    pick_up(2, 3); take(10, 3)
    pick_up(8, 0)
    go(1, 80); take(4, 0)
    go(2, 40); give(8, 2); give(4, 2); unwear(1); drop(1); help(2)
    command(2, "who 2", "thing 5", 0)       -- the glue puts it on the card at once
    assert(carries(3) and not carries(5), "the card is not valid"); N.log("valid card")
    unwear(28); drop(28); wear(3)
    -- The star map for Gordon, the gas mask from Sharon
    pick_up(6, 5); go(1, 80); give(6, 0); shot("bridge")
    go(6, 40); take(27, 6); wear(27); unwear(27)
    -- A starbase: the refit, boots, runes, food and the bomb
    fly(5)
    go(1, 80); command("command 15", 2, 0); assert(N.read("more", 10) & 1 == 1, "no refit"); N.log("refit")
    beam("123"); shot("starbase")
    pick_up(22, 20); wear(22); pick_up(44, 27); go(20, 24); beam("000", 24)
    go(2, 40); give(44, 2)
    -- Hooper: cloak and gas mask on. After the lifeboat is away the flights cost more, so it stays.
    pick_up(1, 2)
    fly(46); go(2, 120); wear(1); wear(27)
    beam("184")
    pick_up(19, 44); go(45, 160); take(12, 4); take(18, 4)
    wear(12); go(42, 24); beam("000", 24)
    unwear(27); unwear(1)
    -- The droid takes the bomb to Reef
    fly(21); go(2, 40); help(2); assert(N.read("more", 11) & 1 == 1, "the lifeboat is here"); N.log("lifeboat")
    -- Murphy: his part is behind the barrier
    fly(37); go(2, 120); wear(1)
    beam("841"); N.orig_set(0x61C0, 100); go(18, 80)
    command("command 10", 0, 0); assert(N.read("more", 9) & 1 == 1, "the barrier stands"); N.log("no barrier"); shot("barrier")
    drop(27)
    go(19, 40); take(20, 5)
    drop(18); drop(19); drop(20); bolt(); assert(N.orig(0x62D6 + 39) == 19, "no sundial"); N.log("sundial")
    pick_up(13, 19); pick_up(27, 18)
    go(15, 24); beam("000", 24)
    -- The Time Guardians
    unwear(1); fly(41); go(2, 120); 
    wear(27)
    beam("896"); shot("outpost")
    for r = 37, 41 do go(r, 60, 152); N.log("room " .. r) end
    assert(N.read("more", 11) & 2 == 2, "no guardians"); N.log("guardians")
    go(36, 48, 152); beam("000", 48, 152)
    unwear(27)
    -- Home
    fly(32)
    go(49, 100); bolt(); assert(N.read("more", 9) & 2 == 2, "no energy"); shot("tyme"); command("command 6")
end)
N.on("rules_pass", function(c)
    passes = passes + 1
    if passes < 5 or over then return end
    local ok, what = coroutine.resume(story)
    if not ok then N.log("FAILED " .. tostring(what)); manager.machine:exit(); return end
    if what then c.state["PC"].value = N.at(what) - 1; return 0 end
end)
