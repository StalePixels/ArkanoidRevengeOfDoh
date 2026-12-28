-- Counts the pictures and the frames of a game, in rounds with nobody at the keys or in
-- the busiest scene. test/next/frames.py starts it.
--   A2_BUSY   1: before each pass the state gets 16 balls, 6 aliens, 12 shots, 2 pills
--             and 4 moving bricks
--   A2_60     1: the video at 60 Hz
local pinesy = ...
local m = manager.machine
local cpu = m.devices[":maincpu"]
local mem = cpu.spaces["program"]
local io_ = cpu.spaces["io"]
local S = {}
for l in io.lines(os.getenv("A2_SYMBOLS")) do local n, a = l:match("(%S+) (%d+)"); S[n] = tonumber(a) end
local busy_scene, sixty = os.getenv("A2_BUSY") == "1", os.getenv("A2_60") == "1"
local frames, start, pictures, passes, busy, sprites, done = 0, nil, 0, 0, false, 0, false
taps = {}
local function entry(name, page, f)
    local a = S[name]
    taps[#taps + 1] = mem:install_read_tap(a, a, name, function()
        if busy or (cpu.state["PC"].value - a) & 0xffff > 2 then return end
        busy = true
        local here = string.char(mem:read_u8(a), mem:read_u8(a + 1), mem:read_u8(a + 2), mem:read_u8(a + 3))
        if pinesy.ram_read(0x40000 + page * 0x2000 + a - 0xc000, 4) == here then f() end
        busy = false
    end)
end
local function put(name, at, ...) for i, v in ipairs { ... } do mem:write_u8(S[name] + at + i - 1, v & 255) end end
local first, late, last_picture = nil, 0, nil
-- The time from the start of each part to the start of the next
local sum, last_name, last_time = {}, nil, 0
local function part(name)
    local t = m.time:as_double()
    if last_name and start then sum[last_name] = (sum[last_name] or 0) + t - last_time end
    last_name, last_time = name, t
end
entry("view_pass", 34, function() part("view_pass") end)
entry("view_draw", 34, function() part("view_draw") end)
taps[#taps + 1] = mem:install_read_tap(S.tick_wait, S.tick_wait, "wait", function() if (cpu.state["PC"].value - S.tick_wait) & 0xffff < 3 and last_name ~= "wait" then part("wait") end end)
entry("view_make", 34, function()
    part("make")
    if not start then return end
    pictures = pictures + 1
    local n = mem:read_u8(S.sprite_n)
    if n > sprites then sprites = n end
end)
entry("pass", 32, function()
    part("pass")
    passes = passes + 1
    if passes == 30 then start, pictures, first = mem:read_u8(S.ticks), 0, m.time:as_double(); total = 0 end
    if not busy_scene then
        put("hold", 0, 100)             -- the ball stays, and so does the game
        return
    end
    put("lives", 0, 4); put("aliens_n", 0, 6); put("movers_n", 0, 4); put("speed", 0, 6); put("bat_has", 0, 0x20); put("door", 0, 1)
    for i = 0, 15 do
        if mem:read_u8(S.balls + i * 6) < 0xc0 or mem:read_u8(S.balls + i * 6 + 3) > 150 then put("balls", i * 6, 0xff, 80 + i * 10, 0, 145 - i % 4 * 6, 0, (i * 3 + 9) & 15) end
    end
    for i = 0, 5 do if mem:read_u8(S.aliens + i * 10) == 0 then put("aliens", i * 10, 0x87, 76 + i * 28, 120 + i % 2 * 24, i * 2, 0x18, 0x10, 0, i, 0, 0) end end
    for i = 0, 11 do if mem:read_u8(S.shots + i * 3) == 0 then put("shots", i * 3, 0xff, 80 + i % 6 * 26, 0xb0 - (i // 6) * 8) end end
    for i = 0, 1 do if mem:read_u8(S.pills + i * 3) == 0 then put("pills", i * 3, 0x10 * (i * 3 + 1), 88 + i * 80, 100) end end
    for i = 0, 3 do if mem:read_u8(S.movers + i * 3) == 0 then put("movers", i * 3, 0xf4 + i % 2 * 5, 80 + i * 40, 104) end end
end)
notifier = emu.add_machine_frame_notifier(function()
    frames = frames + 1
    if frames == 640 and sixty then
        local reg = io_:read_u8(0x243b)
        io_:write_u8(0x243b, 5); io_:write_u8(0x253b, io_:read_u8(0x253b) | 4); io_:write_u8(0x243b, reg)
    end
    if frames > 650 and passes < 1 then
        for _, f in pairs(m.ioport.ports[":LINE7"].fields) do if f.mask == 1 then f:set_value(frames % 40 < 12 and 1 or 0) end end
    end
    if start and not done then
        total = total + 1
        if total == 900 then
            done = true
            local over = io_:read_u8(0x303b)
            print(string.format("harness: frames %d pictures %d passes %d seconds %.3f sprites %d over %d hz60 %d", total, pictures, passes - 30, m.time:as_double() - first, sprites, over >> 1 & 1, mem:read_u8(S.hz60)))
            for n, s in pairs(sum) do print(string.format("harness: part %s %.3f of a frame in a pass", n, s * 50 / (passes - 30))) end
            m.video:snapshot()
            m:exit()
        end
    end
end)
