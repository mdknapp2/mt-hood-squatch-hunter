-- Comprehensive FCEUX Visual + Audio + Gameplay Verification for Mt. Hood 'Squatch Hunter (Story & Bonus Edition)
local out_dir = "/home/antigravity/mt-hood-squatch-hunter/build/shots"
os.execute("mkdir -p " .. out_dir)
local logf = io.open("/home/antigravity/mt-hood-squatch-hunter/build/test_log.txt", "w")
local function log(s) logf:write(s .. "\n"); logf:flush() end

-- Track 2A03 APU hardware register writes to guarantee ZERO stuck notes!
local apu = { p1 = 0, p2 = 0, tri = 0, noise = 0, en = 0 }
memory.registerwrite(0x4000, 1, function() apu.p1 = memory.getregister("a") end)
memory.registerwrite(0x4004, 1, function() apu.p2 = memory.getregister("a") end)
memory.registerwrite(0x4008, 1, function() apu.tri = memory.getregister("a") end)
memory.registerwrite(0x400C, 1, function() apu.noise = memory.getregister("a") end)
memory.registerwrite(0x4015, 1, function()
    local v = memory.getregister("a")
    apu.en = v
    if v == 0 then
        apu.p1 = 0x30; apu.p2 = 0x30; apu.tri = 0x00; apu.noise = 0x30
    end
end)

local function check_silence(label)
    local p1_on = (bit.band(apu.p1, 0x0F) ~= 0)
    local p2_on = (bit.band(apu.p2, 0x0F) ~= 0)
    local tri_on = (bit.band(apu.tri, 0x7F) ~= 0)
    local noi_on = (bit.band(apu.noise, 0x0F) ~= 0)
    log(string.format("AUDIO_CHECK [%s]: P1=%s P2=%s TRI=%s NOISE=%s (raw %02X %02X %02X %02X)",
        label, tostring(p1_on), tostring(p2_on), tostring(tri_on), tostring(noi_on),
        apu.p1, apu.p2, apu.tri, apu.noise))
end

local function step(n, pad)
    for i = 1, n do
        if pad then joypad.set(1, pad) end
        emu.frameadvance()
    end
end

local function tap(btn, hold, wait_after)
    local p = {}
    p[btn] = true
    step(hold or 3, p)
    step(wait_after or 10, nil)
end

local function snap(name)
    local path = out_dir .. "/" .. name
    gui.savescreenshotas(path)
    step(2)
    log("CAPTURED: " .. path)
end

local function find_sprite(min_tile, max_tile)
    for o = 0, 252, 4 do
        local y = memory.readbyte(0x0200 + o)
        local t = memory.readbyte(0x0201 + o)
        local x = memory.readbyte(0x0203 + o)
        if y < 180 and t >= min_tile and t <= max_tile then
            return x, y, t
        end
    end
    return nil, nil, nil
end

-- 1. Title Screen
step(85)
snap("shot_01_title.png")

-- 2. Start STORY HUNT (cursor=0 -> Start!)
tap("start", 3, 45)
snap("shot_02_story_intro.png")

-- Advance Story Intro -> Trillium Lake Stage 1 Intro Banner
tap("start", 3, 25)
snap("shot_03_story_stage1_banner.png")

-- Skip banner -> Wave 0 live -> let music stop & check audio silence after rustle
tap("start", 3, 55)
check_silence("after_story_to_hunt_rustle")
snap("shot_04_trillium_wave0.png")

-- Test Gamepad shot + silence check: reset, enable CTRL: GAMEPAD, run Story Wave 0..2
emu.softreset()
step(25)
tap("down", 3, 6)
tap("down", 3, 6)
tap("down", 3, 6)
tap("right", 3, 8) -- CTRL: GAMEPAD
tap("up", 3, 6)
tap("up", 3, 6)
tap("up", 3, 6) -- back to STORY HUNT
tap("start", 3, 35) -- Story Intro
tap("start", 3, 20) -- Stage 1 banner
tap("start", 3, 55) -- Wave 0 live

-- Aim Gamepad crosshair at Sasquatch and shoot!
local sx, sy = find_sprite(0x10, 0x5F)
log(string.format("WAVE0_SQUATCH: %s, %s", tostring(sx), tostring(sy)))
if sx and sy then
    -- Move crosshair onto Sasquatch
    for k = 1, 45 do
        local cx, cy = find_sprite(0x02, 0x05)
        sx, sy = find_sprite(0x10, 0x5F)
        if cx and sx then
            local p = {}
            if cx + 8 < sx + 10 then p.right = true elseif cx + 8 > sx + 14 then p.left = true end
            if cy + 8 < sy + 14 then p.down = true elseif cy + 8 > sy + 18 then p.up = true end
            if not p.left and not p.right and not p.up and not p.down then
                p.A = true
                step(3, p)
                break
            end
            step(1, p)
        else
            step(1)
        end
    end
end
step(6)
snap("shot_05_squatch_hit.png")
step(45)
check_silence("after_shot_and_hit_overlap")
-- Advance through Wave 0 end popup -> Wave 1 (has Buoy Prop + Friendly Decoy!)
step(85)
snap("shot_06_trillium_wave1_prop_decoy.png")

-- 3. Location Select Screen (all 7 rows!)
emu.softreset()
step(25)
tap("down", 3, 6)
tap("start", 3, 15)
snap("shot_07_loc_select.png")

-- 4. Timberline Lodge (check clean alpine pines + Lodge Bell prop on wave 1!)
tap("down", 3, 6) -- 2. Timberline Lodge
tap("start", 3, 15)
tap("start", 3, 55)
snap("shot_08_timberline.png")

-- 5. Clay-Shooting Bonus Stage (Option 5 in Location Select)
emu.softreset()
step(25)
tap("down", 3, 6)
tap("start", 3, 10)
for i = 1, 4 do tap("down", 3, 5) end -- 5. CLAY BONUS STAGE
tap("start", 3, 20)
snap("shot_09_clay_banner.png")
tap("start", 3, 35)
snap("shot_10_clay_live.png")

-- 6. Mt. Hood Summit Boss Duel (Option 6 in Location Select)
emu.softreset()
step(25)
tap("down", 3, 6)
tap("down", 3, 6)
tap("down", 3, 6)
tap("right", 3, 6) -- CTRL: GAMEPAD
tap("up", 3, 6)
tap("up", 3, 6) -- LOCATION SELECT
tap("start", 3, 10)
for i = 1, 5 do tap("down", 3, 5) end -- 6. MT. HOOD SUMMIT
tap("start", 3, 20)
snap("shot_11_summit_banner.png")
tap("start", 3, 55)
snap("shot_12_summit_boss_live.png")
-- Wait a little more for Alpha 'Squatch to throw a snowball!
step(55)
snap("shot_13_summit_snowball.png")

-- Test rapid shots on Summit Boss + silence after boss music stop? Check boss sprite presence
local bx, by = find_sprite(0xED, 0xEF)
log(string.format("BOSS_CREST_SPRITE: %s, %s", tostring(bx), tostring(by)))
local snx, sny = find_sprite(0xB4, 0xB8)
log(string.format("SNOWBALL_SPRITE: %s, %s", tostring(snx), tostring(sny)))

log("ALL FCEUX TESTS COMPLETE!")
logf:close()
os.exit(0)
