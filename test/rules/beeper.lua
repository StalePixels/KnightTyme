-- The time of each change of the speaker, for the sounds of the original. For test/next/beeper.py.
local K = ...
local jobs = {{"FIRE", 0x9241}, {"OPEN", 0x9262}, {"ASK", 0x9272}, {"NOTE", 0x926A}, {"FLIGHT", 0x92A5}}
local on, last = nil, 0
local function now() return manager.machine.time:as_double() end
K.tap = K.cpu.spaces["io"]:install_write_tap(0x0000, 0xFFFF, "fe", function(port, v)
    if on and port & 1 == 0 and v & 16 ~= last then last = v & 16; on[#on + 1] = string.format("%.7f", now()) end
end)
-- A loop in the printer buffer calls each sound: EI, HALT, CALL, then a mark.
K.start(function(c)
    local a = 0x5B00
    local function put(...) for _, v in ipairs({...}) do K.write(a, v); a = a + 1 end end
    K.write(0xAF26, 0xC9)
    for i, j in ipairs(jobs) do
        local from = a
        put(0x76)
        K.at(from, function() on = {} end)
        put(0xCD, j[2] & 255, j[2] >> 8)
        K.at(a, function() K.log(j[1] .. " " .. table.concat(on, " ")); on = nil; if i == #jobs then K.done() end end)
        put(0x00)
    end
    K.write(0x6B02, 0xC3); K.write(0x6B03, 0x00); K.write(0x6B04, 0x5B)
end)
