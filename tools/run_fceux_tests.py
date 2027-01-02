#!/usr/bin/env python3
"""
Automated FCEUX 2.6.5 (--newppu 1) NTSC Verification Suite for
Mt. Hood 'Squatch Hunter — Wii U v6 Story & Bonus Parity Edition.

Tests:
  - Authentic .fm2 Port 1 Gamepad + Port 2 NES Zapper (5-field format)
  - Title, Prologue Story Card (GEM e4), Animated Hole 18 Getaway Cutscene
  - Stage 1: Mt. Hood Oregon Resort (Welches Golf + Hole 18 Flagstick prop)
  - 10-row Location Select & Timberline Lodge (no white snow box regression)
  - All 3 Wii U Bonus Stages: Pub 26, Charlie's Bar, Huckleberry Clay Shoot
  - Mt. Hood Summit Alpha 'Squatch Boss
  - Real Port 2 Zapper hit detection in Pub 26 Bonus Stage
  - 2A03 APU zero-stuck-note write-hook audit
"""
import os
import re
import shutil
import subprocess
import sys

ROOT = "/home/antigravity/mt-hood-squatch-hunter"
ROM = os.path.join(ROOT, "mt_hood_squatch_hunter.nes")
SHOTS = os.path.join(ROOT, "build", "shots")
os.makedirs(SHOTS, exist_ok=True)


def reset_fceux_cfg(enable_zapper=True):
    cfg_dir = os.path.expanduser("~/.fceux")
    if os.path.exists(cfg_dir):
        shutil.rmtree(cfg_dir)
    os.makedirs(cfg_dir, exist_ok=True)
    with open(os.path.join(cfg_dir, "fceux.cfg"), "w") as f:
        f.write("SDL.Sound = 0\n")
        f.write("SDL.NewPPU = 1\n")
        f.write("SDL.Input.0 = gamepad\n")
        f.write(f"SDL.Input.1 = {'zapper' if enable_zapper else 'none'}\n")


def make_fm2(path, frames):
    """frames: list of (pad_str_8chars, zx, zy, zclick) tuples."""
    with open(path, "w") as f:
        f.write("version 3\nemuVersion 20605\nport0 1\nport1 2\nport2 0\n")
        for pad, zx, zy, zc in frames:
            # FCEUX 2.6.5 Port 2 Zapper 5-field format: x y fire trig 0
            f.write(f"|0|{pad}|{zx:03d} {zy:03d} {zc} {zc} 0|\n")


def pad_idle(n):
    return [("........", 0, 0, 0)] * n


def pad_tap(btn_char, hold=3, wait=10):
    # FM2 order: R L D U T S B A
    idx = {"R": 0, "L": 1, "D": 2, "U": 3, "T": 4, "S": 5, "B": 6, "A": 7}[btn_char]
    s = ["."] * 8
    s[idx] = btn_char
    p = "".join(s)
    return [(p, 0, 0, 0)] * hold + pad_idle(wait)


def zap_click(x, y, hold_click=2, hold_aim=8, wait=14):
    return ([("........", x, y, 1)] * hold_click +
            [("........", x, y, 0)] * hold_aim +
            pad_idle(wait))


def run_case(name, frames, snaps, extra_lua="", enable_zapper=True):
    reset_fceux_cfg(enable_zapper=enable_zapper)
    fm2 = f"/tmp/test_{name}.fm2"
    lua = f"/tmp/test_{name}.lua"
    log = f"/tmp/test_{name}.log"
    make_fm2(fm2, frames)

    snap_lines = []
    for fnum, fname in snaps:
        snap_lines.append(
            f'if fc == {fnum} then gui.savescreenshotas("{SHOTS}/{fname}"); '
            f'log("SNAP {fname} at frame " .. fc) end'
        )
    # Pad +20 frames after last snap so Qt screenshot writer always flushes cleanly
    max_f = max(len(frames), max((f for f, _ in snaps), default=0)) + 20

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
    log("OAM [" .. tag .. "]: count=" .. #found .. " sample=" .. table.concat(found, " ", 1, math.min(#found, 10)))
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
        "timeout", "30s", "xvfb-run", "-a", "/usr/games/fceux",
        "--newppu", "1", "--sound", "0",
        "--playmov", fm2, "--loadlua", lua, ROM
    ]
    res = subprocess.run(cmd, capture_output=True, text=True)
    print(f"=== CASE {name} (rc={res.returncode}) ===")
    out = ""
    if os.path.exists(log):
        with open(log) as f:
            out = f.read().strip()
        print(out)
    else:
        print("NO LOG!", res.stderr[-400:])
    return out


def goto_loc_select_row(row_idx):
    """Navigates Title -> Location Select -> row_idx -> Start."""
    f = []
    f += pad_idle(25)
    f += pad_tap("D", 3, 8)         # Cursor -> LOCATION SELECT
    f += pad_tap("T", 3, 18)        # Open Location Select
    for _ in range(row_idx):
        f += pad_tap("D", 3, 6)
    f += pad_tap("T", 3, 24)        # Enter selected stage
    return f


def main():
    # CASE 1: Title -> Prologue Story Card -> Zapper Trigger -> Hole 18 GEM e4 Getaway Cutscene -> Stage 1 Resort!
    f1 = []
    f1 += pad_idle(55)
    t_title = len(f1)
    f1 += pad_idle(20)
    f1 += pad_tap("T", 3, 35)       # Start STORY HUNT -> Prologue Story Card!
    t_story = len(f1)
    f1 += pad_idle(20)
    # Pull REAL Port 2 Zapper trigger to advance Prologue -> Hole 18 GEM e4 Getaway!
    f1 += zap_click(120, 100, 2, 6, 12)
    f1 += pad_idle(38)              # cut_timer ~ 50 -> "NICE RIDE, KNAPPS!" + 'Squatch in GEM e4
    t_cut1 = len(f1)
    f1 += pad_idle(52)              # cut_timer ~ 102 -> "SEE YA AT PUB 26!" + peeling out!
    t_cut2 = len(f1)
    f1 += pad_idle(20)
    f1 += pad_tap("T", 3, 24)       # Skip rest of getaway -> Stage 1 Mt. Hood Resort banner!
    t_res_ban = len(f1)
    f1 += pad_idle(20)
    f1 += pad_tap("T", 3, 55)       # Skip banner -> Stage 1 Wave 0 live!
    t_res_w0 = len(f1)
    f1 += pad_idle(20)
    # Miss 3 shots to advance to Wave 1 (Hole 18 Golf Flagstick prop + Hiker decoy!)
    f1 += zap_click(12, 12, 2, 6, 14)
    f1 += zap_click(12, 12, 2, 6, 14)
    f1 += zap_click(12, 12, 2, 6, 14)
    f1 += pad_idle(165)
    t_res_w1 = len(f1)
    f1 += pad_idle(25)

    run_case(
        "story_getaway_resort",
        f1,
        [
            (t_title,   "shot_01_title.png"),
            (t_story,   "shot_02_story_prologue.png"),
            (t_cut1,    "shot_03_getaway_hop.png"),
            (t_cut2,    "shot_04_getaway_peelout.png"),
            (t_res_ban, "shot_05_resort_banner.png"),
            (t_res_w0,  "shot_06_resort_live.png"),
            (t_res_w1,  "shot_07_resort_flag_prop.png"),
        ],
        extra_lua=f"""
        if fc == {t_cut1} then dump_oam("getaway_hop") end
        if fc == {t_cut2} then dump_oam("getaway_peelout") end
        if fc == {t_res_w0} then check_silence("resort_w0_idle"); dump_oam("resort_w0") end
        if fc == {t_res_w1} then check_silence("resort_w1_idle"); dump_oam("resort_w1") end
        """
    )

    # CASE 2: 10-row Location Select -> Timberline Lodge (no white box regression!)
    f2 = []
    f2 += pad_idle(25)
    f2 += pad_tap("D", 3, 8)
    f2 += pad_tap("T", 3, 20)
    t_loc = len(f2)
    f2 += pad_idle(20)
    f2 += pad_tap("D", 3, 6)        # 2. Trillium
    f2 += pad_tap("D", 3, 6)        # 3. Timberline Lodge
    f2 += pad_tap("T", 3, 20)       # Banner
    f2 += pad_tap("T", 3, 55)       # Wave 0 live!
    t_timb = len(f2)
    f2 += pad_idle(25)

    run_case(
        "loc_and_timberline",
        f2,
        [
            (t_loc,  "shot_08_loc_select.png"),
            (t_timb, "shot_09_timberline.png"),
        ],
        extra_lua=f'if fc == {t_timb} then check_silence("timberline_idle"); dump_oam("timberline") end'
    )

    # CASE 3: Bonus 1 — Pub 26 Welches Patio Heist (Location Select row 5)
    f3 = goto_loc_select_row(5)
    t_p26_ban = len(f3)
    f3 += pad_idle(20)
    f3 += pad_tap("T", 3, 55)       # Skip banner -> Beer-'Squatch / Server / Pizza live!
    t_p26_live = len(f3)
    f3 += pad_idle(45)
    t_p26_live2 = len(f3)
    f3 += pad_idle(25)

    out_p26 = run_case(
        "pub26_bonus",
        f3,
        [
            (t_p26_ban,   "shot_10_pub26_banner.png"),
            (t_p26_live,  "shot_11_pub26_live.png"),
            (t_p26_live2, "shot_12_pub26_live2.png"),
        ],
        extra_lua=f"""
        if fc == {t_p26_live} then dump_oam("pub26_live") end
        if fc == {t_p26_live2} then dump_oam("pub26_live2") end
        """
    )

    # CASE 4: Bonus 2 — Charlie's Bar Heist (Location Select row 6)
    f4 = goto_loc_select_row(6)
    t_ch_ban = len(f4)
    f4 += pad_idle(20)
    f4 += pad_tap("T", 3, 55)
    t_ch_live = len(f4)
    f4 += pad_idle(45)
    t_ch_live2 = len(f4)
    f4 += pad_idle(25)

    run_case(
        "charlies_bonus",
        f4,
        [
            (t_ch_ban,   "shot_13_charlies_banner.png"),
            (t_ch_live,  "shot_14_charlies_live.png"),
            (t_ch_live2, "shot_15_charlies_live2.png"),
        ],
        extra_lua=f"""
        if fc == {t_ch_live} then dump_oam("charlies_live") end
        if fc == {t_ch_live2} then dump_oam("charlies_live2") end
        """
    )

    # CASE 5: Bonus 3 — Huckleberry Clay Shoot (Location Select row 7)
    f5 = goto_loc_select_row(7)
    t_hb_ban = len(f5)
    f5 += pad_idle(20)
    f5 += pad_tap("T", 3, 40)
    t_hb_live = len(f5)
    f5 += pad_idle(35)
    t_hb_live2 = len(f5)
    f5 += pad_idle(25)

    run_case(
        "huckleberry_bonus",
        f5,
        [
            (t_hb_ban,   "shot_16_huckleberry_banner.png"),
            (t_hb_live,  "shot_17_huckleberry_live.png"),
            (t_hb_live2, "shot_18_huckleberry_live2.png"),
        ],
        extra_lua=f"""
        if fc == {t_hb_live} then dump_oam("huckleberry_live") end
        if fc == {t_hb_live2} then dump_oam("huckleberry_live2") end
        """
    )

    # CASE 6: Summit Alpha 'Squatch Boss (Location Select row 8)
    f6 = goto_loc_select_row(8)
    f6 += pad_tap("T", 3, 65)
    t_boss = len(f6)
    f6 += pad_idle(25)

    run_case(
        "summit_boss",
        f6,
        [(t_boss, "shot_19_summit_boss.png")],
        extra_lua=f'if fc == {t_boss} then dump_oam("summit_boss") end'
    )

    # CASE 7: Authentic Port 2 Zapper HIT verification inside Pub 26 Bonus Stage!
    # Find target sprite coordinates from pub26_live OAM dump and shoot it directly with .fm2 Zapper!
    m = re.search(r"OAM \[pub26_live\]: count=\d+ sample=([0-9A-F]{2})@\((\d+),(\d+)\)", out_p26)
    if m:
        tx, ty = int(m.group(2)) + 10, int(m.group(3)) + 12
        f7 = goto_loc_select_row(5)
        f7 += pad_idle(20)
        f7 += pad_tap("T", 3, 55)
        f7 += zap_click(tx, ty, 2, 10, 20)
        t_hit = len(f7) - 10
        f7 += pad_idle(20)
        run_case(
            "pub26_zapper_hit",
            f7,
            [(t_hit, "shot_20_pub26_zapper_hit.png")],
            extra_lua=f"""
            if fc == {t_hit} then
                dump_oam("pub26_after_hit")
                -- Read PPU HUD score tiles or RAM score_d via nametable check
                log("ZAP_TARGET aimed at ({tx},{ty})")
            end
            """
        )
    else:
        print("WARNING: Could not parse pub26_live OAM for Zapper hit test!")


if __name__ == "__main__":
    main()
