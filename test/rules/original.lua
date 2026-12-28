-- Runs the original in a +3 in MAME, from its disk, and writes its state at each
-- pass of the main loop. test/rules/run.py starts it.
--   A2_LIST   what to do: "round N", "side 0|1", "at ADDRESS LEFT" (where the
--             layouts of the round start), "seed N", "passes N", and
--             "pill PASS KIND", "hits PASS N", "miss PASS" (the player stops)
--   A2_LOG    the file to write
-- The keys come from a player that follows the lowest ball. Nothing else of the
-- original is different.
local open = io.open
local out = assert(open(os.getenv("A2_LOG"), "w"))
local m = manager.machine
local cpu = m.devices[":maincpu"]
local mem = cpu.spaces["program"]
local set, events = { side = 0, seed = 1, passes = 500 }, {}
for l in io.lines(os.getenv("A2_LIST")) do
    local w = {}
    for x in l:gmatch("%S+") do w[#w + 1] = tonumber(x) or x end
    if w[1] == "pill" or w[1] == "hits" or w[1] == "miss" then
        events[w[2]] = events[w[2]] or {}
        table.insert(events[w[2]], w)
    elseif w[1] == "at" then set.at, set.left = w[2], w[3]
    elseif w[1] then set[w[1]] = w[2] end
end
local RANGES = { { 0x5800, 0x5aff }, { 0x7c3a, 0x7c3c }, { 0x7fa9, 0x7fa9 }, { 0x9b74, 0x9c23 }, { 0x9c24, 0x9cd5 }, { 0x9d17, 0x9e6a },
    { 0xa000, 0xa0bf }, { 0xa0d0, 0xa0d9 }, { 0xa100, 0xa145 }, { 0x7808, 0x7809 }, { 0x8471, 0x8471 }, { 0x8b57, 0x8b59 }, { 0x8e14, 0x8e14 } }
local function hex(a, b)
    local t = {}
    for i = a, b do t[#t + 1] = string.format("%02x", mem:read_u8(i)) end
    return table.concat(t)
end
local seed, wander, missing, passes, running = set.seed, 0, false, 0, false
local function rnd() seed = (seed * 1103515245 + 12345) & 0x7fffffff; return seed >> 16 end
local function finish(why)
    if not running then return end
    running = false
    out:write(why, "\n"); out:close(); m:exit()
end
local function player()
    local x, y = nil, -1
    for i = 0, 15 do
        local b = 0xa000 + i * 6
        if mem:read_u8(b) >= 0xc0 and mem:read_u8(b + 3) > y then x, y = mem:read_u8(b + 1), mem:read_u8(b + 3) end
    end
    local r = rnd()
    if r % 30 == 0 then wander = r // 64 % 25 - 12 end
    local k = r % 8 == 0 and 4 or 0
    if mem:read_u8(0x9e48) & 1 == 1 and mem:read_u8(0x9e65) == 0 then return set.go or 1 end
    if missing then return x and x < 160 and 1 or 2 end
    if not x then return k end
    local c = mem:read_u8(0x9e58) + mem:read_u8(0x9e57) // 2 + wander
    if x > c + 3 then k = k | 1 elseif x < c - 3 then k = k | 2 end
    return k
end
local function pass_start()
    local t = { "P", tostring(passes), string.format("%.6f", m.time:as_double()) }
    for _, r in ipairs(RANGES) do t[#t + 1] = hex(r[1], r[2]) end
    out:write(table.concat(t, " "), "\n")
    for _, w in ipairs(events[passes] or {}) do
        if w[1] == "pill" then
            local p = 0xa146 + 44 * (w[3] - 1)
            for i, v in ipairs { w[3] << 4, 0x40 + (mem:read_u8(0x9e58) >> 3) + 1, 0x50, p & 255, p >> 8 } do mem:write_u8(0xa0cf + i, v) end
        elseif w[1] == "hits" then mem:write_u8(0x9e65, w[3])
        elseif w[1] == "miss" then missing = true end
    end
    passes = passes + 1
    if passes > set.passes then finish("DONE") end
end
taps = {}
local function at(a, f)
    taps[#taps + 1] = mem:install_read_tap(a, a, "t" .. a, function() if running and cpu.state["PC"].value - a & 0xffff < 3 then f() end end)
end
local function start()
    running = true
    local function put(a, ...) for i, v in ipairs { ... } do mem:write_u8(a + i - 1, v) end end
    put(0x8cce, 0x3a, 0x20, 0xfb, 0x57, 0xc9)       -- the keys: LD A,(FB20) / LD D,A / RET
    taps[#taps + 1] = mem:install_read_tap(0xfb20, 0xfb20, "keys", function()
        if running then local v = player(); out:write("K ", v, "\n"); return v end
    end)
    -- What LD A,R gave. The next instruction reads it.
    for _, a in ipairs { 0x8612, 0x872f, 0x9590, 0x959d, 0x96c2 } do
        at(a, function() out:write("R ", cpu.state["A"].value, "\n") end)
    end
    at(0x83c9, pass_start)
    for a, why in pairs { [0x929e] = "LOST", [0x8da1] = "LEFT", [0x95f1] = "WON" } do at(a, function() finish(why) end) end
    taps[#taps + 1] = mem:install_write_tap(0x7fa9, 0x7fa9, "lives", function() end)
    put(0x8894, set.at & 255, set.at >> 8, set.left)
    put(0x9e58, set.side == 1 and 0 or 0x1f)
    put(0x9e66, set.round - 1)
    put(0x7c3a, 0, 0, 0); put(0x7fa9, 4); put(0x7c44, 0)
    put(0x9e54, 0); put(0x9e5c, 1); put(0x9e5e, 0xd0, 0xa0); put(0x9e60, 0x19); put(0x9e68, 0x68); put(0x9e5b, 1); put(0x9e5d, 0)
    cpu.state["SP"].value = 0xfff2
    cpu.state["PC"].value = 0x812c
end
local frames, last, last_frame = 0, 0, 0
ticks = emu.add_machine_frame_notifier(function()
    frames = frames + 1
    if frames == 200 then m.natkeyboard:post("\n") end
    if frames == 800 then start(); last_frame = frames end
    if passes ~= last then last, last_frame = passes, frames end
    if frames > 800 and frames - last_frame > 1500 then finish(string.format("STOPPED %04x", cpu.state["PC"].value)) end
end)
