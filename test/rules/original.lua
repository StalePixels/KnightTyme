-- Runs the original on MAME's 128K Spectrum. The tape's blocks go straight to memory.
-- KNIGHT_TAPE is the tape file. KNIGHT_DO is Lua, or @ and the name of a file, that gets a table: read, write, bank, keys,
-- press(name, frames), at(address, function), frame (a number), log(text).
local K = {frame = 0, taps = {}}
local cpu = manager.machine.devices[":maincpu"]
local mem, io_space = cpu.spaces["program"], cpu.spaces["io"]
local tape = io.open(os.getenv("KNIGHT_TAPE"), "rb"):read("a")
local out = io.open(os.getenv("KNIGHT_LOG"), "w")
K.cpu, K.mem = cpu, mem
function K.pc() return cpu.state["CURPC"].value end
function K.log(s) out:write(s, "\n"); out:flush() end
function K.read(a) return mem:read_u8(a) end
function K.word(a) return mem:read_u8(a) + 256 * mem:read_u8(a + 1) end
function K.write(a, v) mem:write_u8(a, v) end
local held = {}
function K.press(name, frames)
    for _, port in pairs(manager.machine.ioport.ports) do
        for field_name, field in pairs(port.fields) do
            if field_name == name then field:set_value(1); held[#held + 1] = {field, K.frame + (frames or 6)}; return end
        end
    end
    error("no key " .. name)
end
-- Calls f each time the CPU fetches the instruction at the address.
function K.at(a, f)
    K.taps[#K.taps + 1] = mem:install_read_tap(a, a, "k" .. a, function(offset, data)
        if cpu.state["PC"].value == a or cpu.state["CURPC"].value == a then f(cpu) end
        return data
    end)
end
-- Lets the menu that is open return this choice when fire is pressed.
K.choice = nil
K.at(0x917F, function()
    if K.choice then K.write(0x6495, K.read(0x6480) + K.read(0x64A6) + 1 + K.choice); K.choice = nil end
end)
-- Starts a game from the main menu, then calls f once at the first pass of the main loop.
function K.start(f)
    local begun = false
    K.at(0x6B02, function(c) if not begun then begun = true; f(c) end end)
    K.each = function() if not begun and K.frame == 40 then K.choice = 6; K.press("SPACE", 8) end end
end
function K.screen(path)
    local f = io.open(path, "wb")
    for a = 0x4000, 0x5AFF do f:write(string.char(mem:read_u8(a))) end
    f:close()
end
function K.done() out:close(); manager.machine:exit() end
local function put(offset, length, address)
    for i = 0, length - 1 do mem:write_u8(address + i, tape:byte(offset + i + 1)) end
end
local started = false
K.keep = emu.add_machine_frame_notifier(function()
    K.frame = K.frame + 1
    for i = #held, 1, -1 do
        if held[i][2] <= K.frame then held[i][1]:clear_value(); table.remove(held, i) end
    end
    if not started and K.frame == 120 then
        started = true
        for _, b in ipairs({{3, 7478, 16384}, {7, 23887, 6912}, {6, 30824, 16384}, {4, 47233, 16384}, {1, 63642, 16384}}) do
            io_space:write_u8(0x7FFD, 0x10 + b[1]); put(b[2], b[3], 0xC000)
        end
        io_space:write_u8(0x7FFD, 0x10)
        put(541, 6912, 0x4000)
        put(80051, 39296, 0x6680)
        cpu.state["IY"].value = 0x5C3A
        cpu.state["SP"].value = 0x6680
        cpu.state["PC"].value = 0x6800
        K.frame = 0
    elseif started and K.each then
        local ok, why = pcall(K.each, K)
        if not ok then K.log("error: " .. tostring(why)); K.done() end
    end
end)
KNIGHT = K
local script = os.getenv("KNIGHT_DO")
local ok, why = pcall(function()
    assert(script:sub(1, 1) == "@" and loadfile(script:sub(2)) or load(script, "KNIGHT_DO"))(K)
end)
if not ok then K.log("error: " .. tostring(why)); K.done() end
