-- Runs the cases of rules.py in the original: KNIGHT_CASES is their file. See host.c for the form.
local K = ...
local cases, case = {}, nil
for line in io.lines(os.getenv("KNIGHT_CASES")) do
    local seed, kind, arg = line:match("^case (%d+) (%a+) ?(%S*)")
    local a, v = line:match("^(%x+) (%x+)$")
    if seed then case = {seed = tonumber(seed), kind = kind, arg = arg, set = {}}; cases[#cases + 1] = case
    elseif a then case.set[#case.set + 1] = {tonumber(a, 16), tonumber(v, 16)} end
end
local reels = os.getenv("KNIGHT_REELS")
local kind = cases[1].kind
local n, seed, why, steps, digits, base = 0, 0, 1, 0, nil, {}
local one = {0x5C94, 0x5C95, 0x6445, 0x644A, 0x644B, 0x647B, 0x6490, 0x648F, 0x6481, 0x646B,
    0x6482, 0x6483, 0x6484, 0x647F, 0x9B8A, 0x9B8E, 0x9B92}
local function each(f)
    for a = 0x61B4, 0x63CF do f(a) end
    for a = 0x64AE, 0x64AE + 49 do f(a) end
    for a = 0x97D5, 0x9838 do f(a) end
    for _, a in ipairs(one) do f(a) end
end
local function random()
    seed = (seed * 1103515245 + 12345) & 0x7FFFFFFF
    return seed >> 16
end
-- The first choices of a case are given; 99 is any, and -1 the last line.
local function aimed(lines)
    local v = case.arg:match("^(-?%d+)")
    if v then
        case.arg = case.arg:gsub("^-?%d+,?", "")
        v = tonumber(v)
        if v ~= 99 then return (v < 0 and v + lines or v) % lines, true end
    end
end
local function finish()
    if n > 0 then
        local t = {}
        each(function(a) t[#t + 1] = string.format("%02x", (a == 0x6246 or a == 0x6247) and 0 or K.read(a)) end)
        K.log("stop " .. why); K.log("state " .. table.concat(t))
    end
end
local function begin()
    n = n + 1
    case = cases[n]
    if not case then K.done() return end
    seed, why, steps, digits = case.seed, 1, 0, nil
    each(function(a) K.write(a, base[a]) end)
    K.write(0x646A, 0); K.write(0x6487, 0); K.write(0x6485, 0); K.write(0x5CB0, 0); K.write(0x6248, 0); K.write(0x6249, 0)
    for _, s in ipairs(case.set) do K.write(s[1], s[2]) end
    K.log("case")
end
local function at(a, f)     -- f gives a byte to run in place of the instruction, or nothing
    K.taps[#K.taps + 1] = K.mem:install_read_tap(a, a, "c" .. a, function(_, data)
        if K.pc() == a then return f(K.cpu, data) or data end
    end)
end
local function hl(c) return c.state["HL"].value end
local function a_f(c, a) c.state["AF"].value = a << 8 | (a == 0 and 0x40 or 0) end
local patches = {[0xB5F3] = 0xC9, [0x9246] = 0xC9, [0x9272] = 0xC9, [0xB85E] = 0xC9, [0x92B3] = 0xC9, [0x94D1] = 0xC9,
    [0x952F] = 0xC9, [0x817C] = 1, [0x820A] = 1, [0x842D] = 1, [0x92F0] = 1, [0x8735] = 1}
local begun = false
K.start(function()
    if begun then return end
    begun = true
    each(function(a) base[a] = K.read(a) end)
    if kind ~= "tick" then K.write(0xAF26, 0xC9) end
    for a, v in pairs(patches) do K.write(a, v) end
    K.write(0x76BB, 0x3E); K.write(0x76BC, 3); K.write(0x76BD, 0)
    K.write(0x680F, 0xC3); K.write(0x6810, 0xFF); K.write(0x6811, 0x6A)
    if kind == "command" then
        K.write(0x6B02, 0xC3); K.write(0x6B03, 0xDD); K.write(0x6B04, 0x76)
        at(0x76DD, function() finish(); begin() end)
        at(0x8E63, function(c)
            local a = hl(c)
            K.log(string.format("text %d %04x", a < 0xC000 and 0 or K.read(0x648E), a))
        end)
        local function window(c)
            local w = c.state["AF"].value >> 8
            K.log(string.format("window %d %d %d", w, K.read(0x984C + 8 * w), K.read(0x984D + 8 * w)))
        end
        at(0x8F76, window); at(0x8F7E, window)
        at(0x8E22, function(c) K.log(string.format("number %d %04x %d", K.read(0x648E), hl(c), c.state["AF"].value >> 8)) end)
        at(0x90B6, function(c)
            if K.read(0x8FDF) ~= 0x69 then return end
            local lines = K.read(0x64A8) - K.read(0x64A6) - K.read(0x6480)
            local p = random() % lines
            p = aimed(lines) or p
            K.log(string.format("pick %d of %d", p, lines))
            a_f(c, p)
            return 0xC9
        end)
        at(0xB5EF, function() K.log("wait") end)
        at(0xB3B3, function() return 0xC9 end)      -- a wait for any key
        at(0xB880, function() why = 2 end)
        at(0x8488, function(c)
            if not digits then
                digits = {48 + random() % 10, 48 + random() % 10, 48 + random() % 10, n = 0}
                if seed & 0x1000 ~= 0 then
                    for i = 1, 3 do digits[i] = reels:byte(K.read(0x5C94) * 3 + i) end
                end
                K.log(string.format("reels %c%c%c", digits[1], digits[2], digits[3]))
            end
            digits.n = digits.n + 1
            a_f(c, digits[digits.n])
            return 0xC9
        end)
    elseif kind == "tick" then
        -- A loop in the printer buffer that runs the interrupt's work.
        local code = {0xF3, 0xED, 0x4B, 0xFE, 0x5B, 0xC5, 0xCD, 0x26, 0xAF, 0xC1, 0x0B, 0x78, 0xB1, 0x20, 0xF6, 0x18, 0xEF}
        for i, v in ipairs(code) do K.write(0x5B00 + i - 1, v) end
        K.write(0x6B02, 0xC3); K.write(0x6B03, 0x00); K.write(0x6B04, 0x5B)
        at(0x5B00, function()
            finish(); begin()
            if case then K.write(0x5BFE, tonumber(case.arg) & 255); K.write(0x5BFF, tonumber(case.arg) >> 8) end
        end)
    else
        -- A case starts where the original draws the room, at 0x6AFF, and ends after 400 steps or with the game.
        local bits = {L = 1, R = 2, U = 4, D = 8, F = 16, l = 5, r = 6}
        local fresh = true
        local function ends(c, reason)
            why, fresh = reason, true
            finish()
            c.state["SP"].value = 0x667E
            K.write(0x667E, 0xFF); K.write(0x667F, 0x6A)
            return 0xC9
        end
        at(0x6AFF, function() if fresh then fresh = false; begin(); K.write(0x6492, 0) end end)
        at(0xACE5, function(c)
            local x, y = (K.read(0x6244) + K.read(0x6248)) & 255, (K.read(0x6245) + K.read(0x6249)) & 255
            K.log(string.format("at %d %d %d", K.read(0x5C95), x, y))
            steps = steps + 1
            if steps == 400 then
                K.write(0x6244, x); K.write(0x6245, y)
                return ends(c, 9)
            end
        end)
        at(0xB52B, function(c)
            local i = (steps // 8) % #case.arg + 1
            a_f(c, bits[case.arg:sub(i, i)] or 0)
            return 0xC9
        end)
        at(0xB880, function(c) return ends(c, 2) end)
        K.write(0x6B02, 0xC3); K.write(0x6B03, 0xFF); K.write(0x6B04, 0x6A)
        at(0x6B02, function(_, data) if n > 0 then K.write(0x6B02, 0xCD); K.write(0x6B03, 0x95); K.write(0x6B04, 0x70); return 0xCD end end)
    end
end)
