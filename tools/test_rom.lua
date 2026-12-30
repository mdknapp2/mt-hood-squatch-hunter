-- Automated FCEUX visual + Zapper + gameplay verification script
local out_dir = "/home/antigravity/mt-hood-squatch-hunter/build/shots"
os.execute("mkdir -p " .. out_dir)
local logf = io.open("/home/antigravity/mt-hood-squatch-hunter/build/test_log.txt", "w")
local function log(s) logf:write(s .. "\n"); logf:flush() end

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
    -- Advance 2 frames so FCEUX flushes screenshot before any softreset/exit!
    step(2)
    log("CAPTURED: " .. path)
end

local function find_squatch()
    for o = 0, 252, 4 do
        local y = memory.readbyte(0x0200 + o)
        local t = memory.readbyte(0x0201 + o)
        local x = memory.readbyte(0x0203 + o)
        if y < 180 and t >= 0x10 and t < 0xA0 then
            return x + 12, y + 16
        end
    end
    return nil, nil
end

-- Check FCEUX zapper Lua API
log("zapper API: " .. tostring(zapper))
if zapper then
    for k, v in pairs(zapper) do log("  zapper." .. tostring(k) .. " = " .. tostring(v)) end
end

-- 1. Title screen (let Sasquatch stroll across Mt. Hood!)
step(95)
snap("shot_01_title.png")

-- 2. Navigate down to SELECT LOCATION and press Start
tap("down", 3, 8)
tap("down", 3, 8)
tap("start", 3, 15)
snap("shot_02_loc_select.png")

-- 3. Location 0: TRILLIUM LAKE (Intro + Live + Real Zapper Port 2 Test!)
tap("start", 3, 20)
snap("shot_03_trillium_intro.png")
tap("start", 3, 55)
snap("shot_04_trillium_live.png")

-- Test REAL Zapper Port 2 hit detection!
if zapper and zapper.set then
    local sx, sy = find_squatch()
    log(string.format("ZAPPER TEST: aiming Port 2 Zapper at Sasquatch (%s, %s)", tostring(sx), tostring(sy)))
    if sx and sy then
        -- Pull Port 2 Zapper trigger while aimed directly at Sasquatch!
        zapper.set({x = sx, y = sy, click = 1})
        emu.frameadvance()
        -- Hold aim across anti-cheat black frame + white-hitbox target frame!
        for k = 1, 5 do
            zapper.set({x = sx, y = sy, click = 0})
            emu.frameadvance()
        end
        step(4)
        snap("shot_08_zapper_hit.png")
        local found_hit = false
        for o = 0, 252, 4 do
            local t = memory.readbyte(0x0201 + o)
            if t == 0xB0 or (t >= 0x60 and t < 0x80) then found_hit = true end
        end
        log("ZAPPER HIT DETECTED IN EMULATOR: " .. tostring(found_hit))
        step(46)
        snap("shot_09_ranger_popup.png")
    end
end

-- 4. Location 1: TIMBERLINE LODGE
emu.softreset()
step(25)
tap("down", 3, 6)
tap("down", 3, 6)
tap("start", 3, 10)
tap("down", 3, 6) -- Timberline Lodge
tap("start", 3, 15)
tap("start", 3, 55)
snap("shot_05_timberline_live.png")

-- 5. Location 2: RAMONA FALLS
emu.softreset()
step(25)
tap("down", 3, 6)
tap("down", 3, 6)
tap("start", 3, 10)
tap("down", 3, 6)
tap("down", 3, 6) -- Ramona Falls
tap("start", 3, 15)
tap("start", 3, 55)
snap("shot_06_ramona_live.png")

-- 6. Location 3: LOST LAKE CAMP (with Gamepad Crosshair + Hit + Laughing Taunt!)
emu.softreset()
step(25)
tap("down", 3, 6)
tap("down", 3, 6)
tap("down", 3, 6)
tap("right", 3, 8) -- CTRL: GAMEPAD
tap("up", 3, 6)
tap("start", 3, 10)
tap("down", 3, 6)
tap("down", 3, 6)
tap("down", 3, 6) -- Lost Lake Camp
tap("start", 3, 15)
tap("start", 3, 55)
snap("shot_07_lostlake_live.png")

-- Deliberately miss 3 shots in top-left corner to verify Cheeky Laughing Sasquatch popup!
tap("A", 3, 14)
tap("A", 3, 14)
tap("A", 3, 14)
step(95)
snap("shot_10_laughing_squatch.png")

log("ALL FCEUX VISUAL & HARDWARE TESTS COMPLETE!")
logf:close()
os.exit(0)
