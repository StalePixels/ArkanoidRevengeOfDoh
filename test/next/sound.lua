-- Writes each write to the AY as "register value". test/next/sound.py starts it.
local m = manager.machine
local out = assert(io.open(os.getenv("A2_OUT"), "w"))
local space, reg = m.devices[":maincpu"].spaces["io"], 0
w1 = space:install_write_tap(0xfffd, 0xfffd, "reg", function(_, v) reg = v end)
w2 = space:install_write_tap(0xbffd, 0xbffd, "value", function(_, v) if reg < 16 then out:write(reg, " ", v, "\n") end end)
stop = emu.add_machine_stop_notifier(function() out:close() end)
