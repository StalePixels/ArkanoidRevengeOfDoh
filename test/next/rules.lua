-- Plays a log of the original on the Next: its keys and random numbers go to the
-- rules, and the state goes to a file at each pass. test/next/rules.py starts it.
local pinesy = ...
local open = io.open
local m = manager.machine
local cpu = m.devices[":maincpu"]
local mem = cpu.spaces["program"]
local out = assert(open(os.getenv("A2_OUT"), "w"))
local S = {}
for l in io.lines(os.getenv("A2_SYMBOLS")) do local n, a = l:match("(%S+) (%d+)"); S[n] = tonumber(a) end
local FIELDS = {}
for l in io.lines(os.getenv("A2_FIELDS")) do local n, k = l:match("(%S+) (%d+)"); FIELDS[#FIELDS + 1] = { S[n], tonumber(k) } end
local set, events = {}, {}
for l in io.lines(os.getenv("A2_LIST")) do
    local w = {}
    for x in l:gmatch("%S+") do w[#w + 1] = tonumber(x) or x end
    if w[1] == "pill" or w[1] == "hits" then events[w[2]] = events[w[2]] or {}; table.insert(events[w[2]], w)
    elseif w[1] == "at" then set.at, set.left = w[2], w[3] elseif w[1] then set[w[1]] = w[2] end
end
-- For each pass the key and the random numbers
local plan, now = {}, nil
for l in io.lines(os.getenv("A2_LOG")) do
    local k, v = l:match("^(%u) (%d+)")
    if l:sub(1, 1) == "P" then now = { k = 0, r = {} }; plan[#plan + 1] = now
    elseif now and k == "K" then now.k = tonumber(v)
    elseif now and k == "R" then now.r[#now.r + 1] = tonumber(v) end
end
local snaps, snap_next = {}, 0         -- A2_SNAPS: the passes with a picture of the state before them
for n in (os.getenv("A2_SNAPS") or ""):gmatch("%d+") do snaps[tonumber(n)] = true end
local pass, at_r, ready, ended = 0, 0, false, false
taps = {}
local function finish(why)
    if ended then return end
    ended = true
    out:write(why, "\n"); out:close(); if report then report() end; m:exit()
end
local busy = false                      -- what a tap reads would call it again
local function entry(a, f)
    taps[#taps + 1] = mem:install_read_tap(a, a, "t" .. a, function()
        if busy or (cpu.state["PC"].value - a) & 0xffff > 2 then return end
        busy = true
        f()
        busy = false
    end)
end
-- Is bank rules at 0xC000? Its RAM is page 32 and on.
local function in_rules(a)
    local here = string.char(mem:read_u8(a), mem:read_u8(a + 1), mem:read_u8(a + 2), mem:read_u8(a + 3))
    return pinesy.ram_read(0x40000 + 32 * 0x2000 + a - 0xc000, 4) == here
end
local function w16(a, v) mem:write_u8(a, v & 255); mem:write_u8(a + 1, v >> 8) end
local function w8(name, v) mem:write_u8(S[name], v) end
entry(S.round_next, function()
    if ready or not in_rules(S.round_next) or mem:read_u8(S.lives) ~= 4 then return end
    ready = true
    w8("round_", set.round - 1)
    if S.round_shown then w8("round_shown", (set.round - 1) // 10 * 16 + (set.round - 1) % 10) end
    w16(S.next_at, set.at); w8("next_left", set.left)
    w8("bat_x", set.side == 1 and 0 or 0x1f)
    -- LD HL,(address) / RET, and the address is read here
    for name, get in pairs { keys_read = function() return plan[pass] and plan[pass].k or 0 end,
                             chance = function() at_r = at_r + 1; return plan[pass] and plan[pass].r[at_r] or 0 end } do
        local a = S[name]
        mem:write_u8(a, 0x2a); w16(a + 1, a + 6); mem:write_u8(a + 3, 0xc9)
        taps[#taps + 1] = mem:install_read_tap(a + 6, a + 6, name, get)
    end
end)
entry(S.pass, function()
    if not ready or not in_rules(S.pass) then return end
    local t = { string.format("%.7f ", m.time:as_double()) }
    for _, f in ipairs(FIELDS) do for i = f[1], f[1] + f[2] - 1 do t[#t + 1] = string.format("%02x", mem:read_u8(i)) end end
    for n = 0, 6 do for k = 0, 7 do t[#t + 1] = string.format("%02x", mem:read_u8(S.aliens + n * 10 + k)) end end
    out:write(table.concat(t), "\n")
    -- The last picture of the state comes with the next interrupt, and is there a frame later.
    if snaps[pass] then snap_next = 2 end
    for _, w in ipairs(events[pass] or {}) do
        if w[1] == "hits" then w8("hits_left", w[3])
        else for i, v in ipairs { w[3] << 4, ((mem:read_u8(S.bat_x) >> 3) + 1) << 3, 0x90 } do mem:write_u8(S.pills - 1 + i, v) end end
    end
    pass = pass + 1
    at_r = 0
    if pass >= #plan then finish("DONE") end
end)
taps[#taps + 1] = mem:install_write_tap(S.lives, S.lives, "lives", function(_, v) if ready and pass > 0 and v < mem:read_u8(S.lives) then finish("LOST") end end)
entry(S.leave_points, function() if ready and in_rules(S.leave_points) then finish("LEFT") end end)
-- How long the parts of a pass take, with A2_TIMES: the time from the start of each to
-- the start of the next
local times, last_name, last_time = os.getenv("A2_TIMES"), nil, 0
if times then
    local sum, count, most = {}, {}, {}
    local function part(name)
        local t = m.time:as_double()
        if last_name and ready then
            local d = (t - last_time) * 50
            sum[last_name] = (sum[last_name] or 0) + d
            count[last_name] = (count[last_name] or 0) + 1
            if d > (most[last_name] or 0) then most[last_name] = d end
        end
        last_name, last_time = name, t
    end
    for _, name in ipairs { "pass", "view_pass", "view_make", "view_draw", "tick_wait" } do
        local a = S[name]
        local page = name == "pass" and 32 or 34
        entry(a, function()
            if name ~= "tick_wait" then
                local here = string.char(mem:read_u8(a), mem:read_u8(a + 1), mem:read_u8(a + 2), mem:read_u8(a + 3))
                if pinesy.ram_read(0x40000 + page * 0x2000 + a - 0xc000, 4) ~= here then return end
            end
            part(name)
        end)
    end
    report = function()
        for name, s in pairs(sum) do print(string.format("harness: time %-9s mean %.3f most %.3f of a frame, %d times", name, s / count[name], most[name], count[name])) end
    end
end
-- Any key, to get from the scores to the game
local frames = 0
notifier = emu.add_machine_frame_notifier(function()
    frames = frames + 1
    if snap_next > 0 then snap_next = snap_next - 1; if snap_next == 0 then m.video:snapshot() end end
    if not ready and frames > 650 then
        for _, f in pairs(m.ioport.ports[":LINE7"].fields) do if f.mask == 1 then f:set_value(frames % 40 < 12 and 1 or 0) end end
    end
end)
