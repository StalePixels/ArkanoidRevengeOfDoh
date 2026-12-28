-- Plays a whole game: all rounds through both exits, both bosses to their end, the last
-- text, a name in the high scores, the cheat. test/next/scenes.py starts it. In each
-- round the exits open by force. The bat is held under the ball in a boss's round.
local pinesy = ...
local m = manager.machine
local cpu = m.devices[":maincpu"]
local mem = cpu.spaces["program"]
local S = {}
for l in io.lines(os.getenv("A2_SYMBOLS")) do local n, a = l:match("(%S+) (%d+)"); S[n] = tonumber(a) end
local frames, scene, since, busy, scores, stop = 0, "start", 0, false, 0, nil
local function say(...) print("harness: scene " .. string.format(...)) end
local function get(n, k) return mem:read_u8(S[n] + (k or 0)) end
local function key(line, mask, on) for _, f in pairs(m.ioport.ports[":LINE" .. line].fields) do if f.mask == mask then f:set_value(on and 1 or 0) end end end
local function go(s) scene, since = s, 0; key(0, 1, false); key(7, 1, false); key(1, 1, false) end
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
entry("scores_run", 34, function() scores = scores + 1; say("scores %d score %02x%02x%02x", scores, get("score"), get("score", 1), get("score", 2)); go("scores") end)
entry("text_run", 34, function() local sp = cpu.state["SP"].value; say("text %04x", mem:read_u8(sp + 2) | mem:read_u8(sp + 3) << 8); go("text") end)
entry("view_round", 34, function() say("round %d side %d bricks %d boss %d", get("round_"), get("bat_x") < 0x10 and 1 or 0, get("hits_left"), get("boss")); go("round") end)
entry("view_fade", 34, function() if cpu.state["DE"].value & 255 == 7 or cpu.state["HL"].value & 255 == 7 then say("fade %d", get("boss_fades")) end end)
entry("pass", 32, function()
    if scene ~= "round" then return end
    since2 = (since2 or 0) + 1
    if get("boss") ~= 0 then
        if get("hits_left") > 2 then mem:write_u8(S.hits_left, 2) end
        mem:write_u8(S.lives, 4)
        local x = get("balls", 1)
        if get("balls", 3) > 120 then mem:write_u8(S.bat_x, math.max(0x48, math.min(0xd0, x - 10 + since2 % 20))) end
        for i = 0, 6 do mem:write_u8(S.aliens + i * 10, 0) end
        key(1, 1, true)
    else
        mem:write_u8(S.game_has, get("game_has") | 1)
    end
end)
local names, at = os.getenv("A2_NAME"), 1       -- the name that gives the cheat
notifier = emu.add_machine_frame_notifier(function()
    frames, since = frames + 1, since + 1
    if frames < 600 then return end
    if scene == "scores" then
        if scores == 1 then key(7, 1, since > 60 and since < 75)
        elseif scores == 2 then
            -- The table is in bank view. Letters go up or down by one in each 18 frames.
            if since < 30 then return end
            local base = 0x40000 + 34 * 0x2000 + S.table - 0xc000
            local entry_at
            for n = 0, 4 do if at <= 6 and pinesy.ram_read(base + n * 20 + 9, 2) == "34" then entry_at = n end end
            if not entry_at then if at > 6 then key(7, 1, since > named + 60 and since < named + 75) end return end
            local now = pinesy.ram_read(base + entry_at * 20 + at - 1, 1):byte()
            local want = names:byte(at)
            key(7, 1, now ~= want)
            key(1, 1, now == want and since % 60 < 20)
            local after = pinesy.ram_read(base + entry_at * 20 + at, 1):byte()
            if now == want and since % 60 == 25 then at = at + 1; named = since end
        elseif scores == 3 then m:exit() end
    elseif scene == "text" then
        key(7, 1, (since > 200 and since < 215))
    elseif scene == "round" and get("boss") == 0 then
        -- the odd rounds end at the left, the even ones at the right
        local left = get("round_") % 2 == 1
        key(0, 1, left)
        key(7, 1, not left)
        if get("round_") == 34 or (scores == 2 and since > 100) then say("again round %d", get("round_")); m.video:snapshot(); m:exit() end
    elseif scene == "round" and scores == 2 and since > 250 then
        say("again round %d", get("round_")); m.video:snapshot(); m:exit()
    end
end)
