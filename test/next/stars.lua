-- The view of each planet as the game makes it, 23040 bytes each, for stars.py.
local N = assert(loadfile(os.getenv("KNIGHT_LIB")))(...)
local out = io.open(os.getenv("KNIGHT_OUT") .. ".views", "wb")
local first, planet = true, 0
N.on("pick", function(c) if first then first = false; c.state["HL"].value = 6; return 0xC9 end end)
N.on("rules_pass", function(c)
    if planet > 0 then out:write(N.ram(61, 0, 23040)) end
    planet = planet + 1
    if planet == 50 then out:close(); N.log("done"); manager.machine:exit() return end
    N.write("more", 0, planet); N.write("more", 1, 1); N.write("more", 11, 1); N.orig_set(0x61BC, 100)
    c.state["PC"].value = N.at("rules_enter") - 1
    return 0
end)
