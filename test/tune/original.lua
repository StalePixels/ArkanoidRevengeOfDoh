-- Writes what the original's player gets and gives: "T n" a tune, "E n" an effect,
-- "S" a step, "A reg value" a write to the AY. test/tune/run.py starts it.
local open = io.open
local out = assert(open(os.getenv("A2_LOG"), "w"))
local m = manager.machine
local cpu = m.devices[":maincpu"]
local mem, io_ = cpu.spaces["program"], cpu.spaces["io"]
local which, frames, reg, on = os.getenv("A2_TUNE"), 0, 0, false
taps = {}
local function at(a, f) taps[#taps + 1] = mem:install_read_tap(a, a, "t" .. a, function() if on and cpu.state["PC"].value - a & 0xffff < 3 then f() end end) end
at(0xc4a4, function() if mem:read_u8(0xc4a5) == 0x73 then out:write("S\n") end end)
at(0xc100, function() if mem:read_u8(0xc101) == 0xdd then out:write("T ", cpu.state["DE"].value & 255, "\n") end end)
at(0xc000, function() if mem:read_u8(0xc001) == 0xb5 then out:write("E ", cpu.state["DE"].value & 255, "\n") end end)
w1 = io_:install_write_tap(0xfffd, 0xfffd, "reg", function(_, v) reg = v end)
w2 = io_:install_write_tap(0xbffd, 0xbffd, "val", function(_, v) if on then out:write("A ", reg, " ", v, "\n") end end)
local function call(address, e)         -- as the original does, from its loop at the scores
    local sp = cpu.state["SP"].value - 2
    local pc = cpu.state["PC"].value
    mem:write_u8(sp, pc & 255); mem:write_u8(sp + 1, pc >> 8)
    cpu.state["SP"].value = sp
    cpu.state["DE"].value = e
    cpu.state["PC"].value = address
end
local n = 0
ticks = emu.add_machine_frame_notifier(function()
    frames = frames + 1
    if frames == 200 then m.natkeyboard:post("\n") end
    if frames == 700 then on = true end            -- before the first tune starts
    local pc = cpu.state["PC"].value
    if frames > 900 and pc >= 0xf98d and pc <= 0xf996 then
        n = n + 1
        if n == 3 then call(0x7eef, tonumber(which))
        elseif n > 20 and n % 37 == 0 then call(0x7f02, n // 37 % 14 + 1) end
    end
    if frames == 2700 then out:close(); m:exit() end
end)
