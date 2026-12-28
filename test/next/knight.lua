-- What the probes need: the game's variables by name, its state, and calls at an address.
-- local N = assert(loadfile(os.getenv("KNIGHT_LIB")))(...)
local pinesy = ...
local N = {taps = {}, frame = 0}
local cpu = manager.machine.devices[":maincpu"]
local mem = cpu.spaces["program"]
local BANKS = {BANK_16 = 32, BANK_17 = 34, BANK_18 = 36}
local names, banks = {}, {}
for line in io.lines(os.getenv("KNIGHT_MAP")) do
    local name, a = line:match("^(%S+)%s+= %$(%x+)")
    if name then
        names[name] = tonumber(a, 16) & 0xFFFF     -- a symbol of a bank has its page above that
        banks[name] = BANKS[line:match("BANK_1[678]") or ""] or line:match("bank_view") and 32 or line:match("bank_rules") and 34 or line:match("bank_load") and 36
    end
end
local out = io.open(os.getenv("KNIGHT_OUT"), "w")
N.cpu, N.mem = cpu, mem
function N.at_raw(name) return assert(names[name], "no variable " .. name) end
function N.log(s) out:write(s, "\n"); out:flush() end
function N.at(name) return assert(names["_" .. name], "no variable " .. name) end
-- State of the game is in main memory, which is always there.
function N.read(name, offset) return mem:read_u8(N.at(name) + (offset or 0)) end
function N.write(name, offset, v) mem:write_u8(N.at(name) + offset, v) end
-- A byte of the original's state, by its address in the original.
function N.orig(a) return N.read("game", a - 0x61B4) end
function N.orig_set(a, v) N.write("game", a - 0x61B4, v) end
-- Physical RAM: page and offset.
function N.ram(page, offset, n) return pinesy.ram_read(0x40000 + page * 0x2000 + offset, n) end
-- f runs when the CPU fetches the first byte of the function, from the start of the program on.
-- NextZXOS runs through the same addresses before that.
function N.on(name, f)
    local a, page, mark = N.at(name), banks["_" .. name], nil
    -- The banks have the same addresses. The bytes of the function tell which one is there.
    local function here()
        if not page then return true end
        mark = mark or N.ram(page + ((a - 0xC000) >> 13), a & 0x1FFF, 6)
        for i = 2, 6 do
            if mem:read_u8(a + i - 1) ~= mark:byte(i) then return false end
        end
        return true
    end
    N.taps[#N.taps + 1] = mem:install_read_tap(a, a, "n" .. name, function(_, data)
        if N.frame > 430 and cpu.state["CURPC"].value == a and here() then
            local ok, what = pcall(f, cpu, data)
            if ok then return what or data end
            N.log("FAILED " .. tostring(what))
            manager.machine:exit()
        end
    end)
end
N.keep = emu.add_machine_frame_notifier(function()
    N.frame = N.frame + 1
    if N.each then
        local ok, why = pcall(N.each)
        if not ok then N.log("error: " .. tostring(why)); N.each = nil end
    end
end)
N.pinesy = pinesy
return N
