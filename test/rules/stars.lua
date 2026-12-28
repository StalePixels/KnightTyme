-- The view of each planet as the original makes it, 2880 bytes each, for test/next/stars.py.
local K = ...
local out = io.open(os.getenv("KNIGHT_LOG") .. ".views", "wb")
local ports, planet = K.cpu.spaces["io"], 0
K.start(function()
    K.write(0xAF26, 0xC9)
    -- LD E,n; CALL 0x6A6A (makes the view); and again, in the printer buffer.
    for i, v in ipairs({0x1E, 0, 0xCD, 0x6A, 0x6A, 0x18, 0xF9}) do K.write(0x5B00 + i - 1, v) end
    K.at(0x5B00, function()
        if planet > 0 then
            ports:write_u8(0x7FFD, 0x11)
            for a = 0xC122, 0xC122 + 2879 do out:write(string.char(K.read(a))) end
            ports:write_u8(0x7FFD, 0x10)
        end
        planet = planet + 1
        if planet == 50 then out:close(); K.done() return end
        K.write(0x5B01, planet)
    end)
    K.write(0x6B02, 0xC3); K.write(0x6B03, 0x00); K.write(0x6B04, 0x5B)
end)
