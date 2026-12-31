#!/usr/bin/env python3
"""
Automated FCEUX 2.6.5 NTSC Verification Suite for Mt. Hood 'Squatch Hunter (Story & Bonus Edition).
Uses authentic .fm2 input movies (Port 1 Gamepad + Port 2 NES Zapper) + Lua 2A03 APU write-hooks!
"""
import os
import subprocess
import sys

ROOT = "/home/antigravity/mt-hood-squatch-hunter"
ROM = os.path.join(ROOT, "mt_hood_squatch_hunter.nes")
SHOTS = os.path.join(ROOT, "build", "shots")
os.makedirs(SHOTS, exist_ok=True)


def make_fm2(path, frames):
    """frames: list of (pad_str_8chars, zx, zy, zclick) tuples."""
    with open(path, "w") as f:
        f.write("version 3\nemuVersion 20605\nport0 1\nport1 2\n")
        for pad, zx, zy, zc in frames:
            f.write(f"|0|{pad}|{zx:03d},{zy:03d},{zc},0|\n")


def pad_idle(n):
    return [("........", 0, 0, 0)] * n


def pad_tap(btn_char, hold=3, wait=10):
    # FM2 order: R L D U T S B A
    idx = {"R": 0, "L": 1, "D": 2, "U": 3, "T": 4, "S": 5, "B": 6, "A": 7}[btn_char]
    s = ["."] * 8
    s[idx] = btn_char
    p = "".join(s)
    return [(p, 0, 0, 0)] * hold + pad_idle(wait)


def zap_click(x, y, hold_click=2, hold_aim=6, wait=12):
    return ([("........", x, y, 1)] * hold_click +
            [("........", x, y, 0)] * hold_aim +
            pad_idle(wait))


def run_case(name, frames, snaps, extra_lua=""):
    fm2 = f"/tmp/test_{name}.fm2"
    lua = f"/tmp/test_{name}.lua"
    log = f"/tmp/test_{name}.log"
    make_fm2(fm2, frames)

    # Build Lua script that snaps at exact frame indices and logs 2A03 APU state!
    snap_lines = []
    for fnum, fname in snaps:
        snap_lines.append(
            f'if fc == {fnum} then gui.savescreenshotas("{SHOTS}/{fname}"); '
            f'log("SNAP {fname} at frame " .. fc) end'
        )
    max_f = len(frames) + 2

    lua_code = f"""
local logf = io.open("{log}", "w")
local function log(s) logf:write(s .. "\\n"); logf:flush() end
local apu = {{ p1 = 0x30, p2 = 0x30, tri = 0x00, noise = 0x30 }}
memory.registerwrite(0x4000, 1, function() apu.p1 = memory.getregister("a") end)
memory.registerwrite(0x4004, 1, function() apu.p2 = memory.getregister("a") end)
memory.registerwrite(0x4008, 1, function() apu.tri = memory.getregister("a") end)
memory.registerwrite(0x400C, 1, function() apu.noise = memory.getregister("a") end)
memory.registerwrite(0x4015, 1, function()
    local v = memory.getregister("a")
    if v == 0 then apu.p1 = 0x30; apu.p2 = 0x30; apu.tri = 0x00; apu.noise = 0x30 end
end)
local function check_silence(tag)
    local p1 = (bit.band(apu.p1, 0x0F) ~= 0)
    local p2 = (bit.band(apu.p2, 0x0F) ~= 0)
    local tri = (bit.band(apu.tri, 0x7F) ~= 0)
    local noi = (bit.band(apu.noise, 0x0F) ~= 0)
    log(string.format("AUDIO [%s]: P1=%s P2=%s TRI=%s NOISE=%s (%02X %02X %02X %02X)",
        tag, tostring(p1), tostring(p2), tostring(tri), tostring(noi),
        apu.p1, apu.p2, apu.tri, apu.noise))
end
local function dump_oam(tag)
    local found = {{}}
    for o = 0, 252, 4 do
        local y = memory.readbyte(0x0200 + o)
        local t = memory.readbyte(0x0201 + o)
        local x = memory.readbyte(0x0203 + o)
        if y < 200 then
            table.insert(found, string.format("%02X@(%d,%d)", t, x, y))
        end
    end
    log("OAM [" .. tag .. "]: count=" .. #found .. " sample=" .. table.concat(found, " ", 1, math.min(#found, 8)))
end
for fc = 1, {max_f} do
    emu.frameadvance()
    {chr(10).join(snap_lines)}
    {extra_lua}
end
log("DONE {name}")
logf:close()
os.exit(0)
"""
    with open(lua, "w") as f:
        f.write(lua_code)

    cmd = [
        "timeout", "25s", "xvfb-run", "-a", "/usr/games/fceux",
        "--no-config", "1", "--sound", "0",
        "--playmov", fm2, "--loadlua", lua, ROM
    ]
    res = subprocess.run(cmd, capture_output=True, text=True)
    print(f"=== CASE {name} (rc={res.returncode}) ===")
    if os.path.exists(log):
        with open(log) as f:
            print(f.read().strip())
    else:
        print("NO LOG!", res.stderr[-400:])


def main():
    # CASE 1: Title -> Story Hunt Intro -> Zapper Trigger advances Story! -> Trillium Stage 1 -> Wave 0 -> Wave 1 (Prop + Decoy!)
    f1 = []
    f1 += pad_idle(65)                  # 0..64 Title strolling
    t_title = len(f1) - 5
    f1 += pad_tap("T", 3, 45)           # Start STORY HUNT -> Story Intro!
    t_story = len(f1) - 5
    # Pull REAL Port 2 Zapper Trigger anywhere to advance Story Intro!
    f1 += zap_click(120, 100, 2, 4, 25)
    t_banner = len(f1) - 5
    f1 += pad_tap("T", 3, 55)           # Skip banner -> Wave 0 live!
    t_wave0 = len(f1) - 5
    # Deliberately fire 3 misses off-target with Zapper to force Wave 0 -> Wave End -> Wave 1 (has Buoy Prop + Friendly Decoy!)
    f1 += zap_click(16, 16, 2, 5, 16)
    f1 += zap_click(16, 16, 2, 5, 16)
    f1 += zap_click(16, 16, 2, 5, 16)
    f1 += pad_idle(165)                 # Wait through escape + Laughing Sasquatch popup + Wave 1 emerge!
    t_wave1 = len(f1) - 5
    # Shoot Wave 1 off-target 3 times -> Wave 2 (guaranteed UFO + Buoy Prop!)
    f1 += zap_click(16, 16, 2, 5, 16)
    f1 += zap_click(16, 16, 2, 5, 16)
    f1 += zap_click(16, 16, 2, 5, 16)
    f1 += pad_idle(155)
    t_wave2 = len(f1) - 5
    f1 += pad_idle(10)

    run_case(
        "story_and_bonus",
        f1,
        [
            (t_title, "shot_01_title.png"),
            (t_story, "shot_02_story_intro.png"),
            (t_banner, "shot_03_story_stage1_banner.png"),
            (t_wave0, "shot_04_trillium_wave0.png"),
            (t_wave1, "shot_05_trillium_wave1_decoy_prop.png"),
            (t_wave2, "shot_06_trillium_wave2_ufo_prop.png"),
        ],
        extra_lua=f"""
        if fc == {t_wave0} then check_silence("story_to_wave0_idle"); dump_oam("wave0") end
        if fc == {t_wave1} then check_silence("wave1_idle"); dump_oam("wave1") end
        if fc == {t_wave2} then dump_oam("wave2_ufo") end
        """
    )

    # CASE 2: Location Select -> Timberline Lodge (check clean pines + Lodge Bell prop on wave 1!)
    f2 = []
    f2 += pad_idle(30)
    f2 += pad_tap("D", 3, 8)            # Cursor -> LOCATION SELECT
    f2 += pad_tap("T", 3, 20)           # Open Location Select
    t_loc = len(f2) - 4
    f2 += pad_tap("D", 3, 8)            # 2. TIMBERLINE LODGE
    f2 += pad_tap("T", 3, 20)           # Banner
    f2 += pad_tap("T", 3, 50)           # Wave 0
    f2 += zap_click(16, 16, 2, 5, 16)
    f2 += zap_click(16, 16, 2, 5, 16)
    f2 += zap_click(16, 16, 2, 5, 16)
    f2 += pad_idle(165)                 # Wave 1 (Brass Lodge Bell + Hiker decoy!)
    t_timb = len(f2) - 5
    f2 += pad_idle(10)

    run_case(
        "loc_and_timberline",
        f2,
        [
            (t_loc, "shot_07_loc_select.png"),
            (t_timb, "shot_08_timberline_prop_hiker.png"),
        ],
        extra_lua=f'if fc == {t_timb} then dump_oam("timberline_w1"); check_silence("timberline_w1") end'
    )

    # CASE 3: Clay-Shooting Bonus Stage (Location Select option 5!)
    f3 = []
    f3 += pad_idle(30)
    f3 += pad_tap("D", 3, 8)
    f3 += pad_tap("T", 3, 12)
    for _ in range(4):
        f3 += pad_tap("D", 3, 6)        # 5. CLAY BONUS STAGE
    f3 += pad_tap("T", 3, 25)           # Clay Bonus Banner!
    t_clay_ban = len(f3) - 4
    f3 += pad_tap("T", 3, 28)           # Live flying pinecones & UFO!
    t_clay_live = len(f3) - 4
    f3 += pad_idle(10)

    run_case(
        "clay_bonus",
        f3,
        [
            (t_clay_ban, "shot_09_clay_banner.png"),
            (t_clay_live, "shot_10_clay_live.png"),
        ],
        extra_lua=f'if fc == {t_clay_live} then dump_oam("clay_live") end'
    )

    # CASE 4: Mt. Hood Summit Boss Duel (Location Select option 6!) + Real Zapper Boss Hit!
    f4 = []
    f4 += pad_idle(30)
    f4 += pad_tap("D", 3, 8)
    f4 += pad_tap("T", 3, 12)
    for _ in range(5):
        f4 += pad_tap("D", 3, 6)        # 6. MT. HOOD SUMMIT
    f4 += pad_tap("T", 3, 25)           # Summit Boss Banner!
    t_boss_ban = len(f4) - 4
    f4 += pad_tap("T", 3, 65)           # Alpha 'Squatch emerges above rocky crags!
    t_boss_live = len(f4) - 4
    f4 += pad_idle(45)                  # Alpha 'Squatch tosses incoming Snowball!
    t_boss_snow = len(f4) - 4
    f4 += pad_idle(10)

    run_case(
        "summit_boss",
        f4,
        [
            (t_boss_ban, "shot_11_summit_banner.png"),
            (t_boss_live, "shot_12_summit_boss_live.png"),
            (t_boss_snow, "shot_13_summit_snowball.png"),
        ],
        extra_lua=f"""
        if fc == {t_boss_live} then dump_oam("boss_live") end
        if fc == {t_boss_snow} then dump_oam("boss_snow") end
        """
    )


if __name__ == "__main__":
    main()
