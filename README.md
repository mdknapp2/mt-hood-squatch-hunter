# Mt. Hood 'Squatch Hunter (NES)

An original homebrew light-gun game for original **Nintendo Entertainment System (NES)** hardware, **EverDrive N8 / N8 Pro** flash carts, and the **Nintendo Zapper** (Controller Port 2).

> **Download & Play:** Grab [`mt_hood_squatch_hunter.nes`](mt_hood_squatch_hunter.nes) directly from this repository, copy it to your EverDrive SD card, plug a controller into Port 1 and a Nintendo Zapper into Port 2 (on a CRT TV), and boot!

## Screenshots (Captured from FCEUX)

| Title Screen | Ranger Field Dispatch (Story Hunt) |
| :---: | :---: |
| ![Title Screen](docs/nes_title.png) | ![Story Intro](docs/nes_story_intro.png) |

| Location Select (6 Stages!) | Trillium Lake (Buoy Prop & Hiker Decoy) |
| :---: | :---: |
| ![Location Select](docs/nes_loc_select.png) | ![Trillium Bonus Targets](docs/nes_trillium_bonus.png) |

| Clay-Shooting Bonus Stage | Mt. Hood Summit Alpha 'Squatch Boss |
| :---: | :---: |
| ![Clay Bonus](docs/nes_clay_bonus.png) | ![Summit Boss](docs/nes_summit_boss.png) |

| Timberline Lodge (Alpine Snow) | Summit Boss Zapper Hit! |
| :---: | :---: |
| ![Timberline Lodge](docs/nes_timberline_lodge.png) | ![Summit Boss Hit](docs/nes_summit_hit.png) |

## What's Inside (Story & Bonus Edition)
- **STORY HUNT Campaign:** A campy 80s Pacific Northwest cryptid mystery from **Trillium Lake** → **Timberline Lodge** → **Clay Bonus 1** → **Ramona Falls** → **Lost Lake Camp** → **Clay Bonus 2** → **Mt. Hood Summit Alpha 'Squatch Boss** → **Victory Ending**!
  - Crisp 6-target rounds (4/6 quota) per location, Ranger field dispatches between stops (pull the Zapper trigger anywhere or press `Start`/`A` to advance), and unlimited stage retries (zeroing that stage's points).
- **LOCATION SELECT:** Jump straight into any of the **4 regular locations**, the **Clay Bonus Stage**, or the **Mt. Hood Summit Boss Duel** right away!
- **4 New Bonus Target Types (in Regular Hunts):**
  - **Rare Golden / Albino 'Squatch:** Faster shimmering variant worth **`+2000` pts** with a special chime.
  - **Flying UFO / Cryptid Saucer:** Cruises across the Mt. Hood sky with pulsing lights and alien warble (`+1500` pts).
  - **Friendly "Don't Shoot" Decoys (Hiker & Black Bear):** Watch your fire! Hitting a hiker or bear costs **`-500` pts**, uses up the shell, and triggers the Forest Ranger scolding you.
  - **Signature Interactive Stage Props (1 per stage):** Glints during waves — shoot it for **`+1000` pts & `+1` shell refill**!
    - *Trillium Lake:* Floating red/white buoy
    - *Timberline Lodge:* Hanging brass lodge bell
    - *Ramona Falls:* Giant hanging pinecone
    - *Lost Lake Camp:* Glowing camp lantern
- **Clay-Shooting Bonus Stages:** Duck Hunt Clay Shooting style! 5 volleys of spinning pinecones & swooping UFO saucers across Sunset Ridge (Bonus 1) and Night Crater Sky (Bonus 2) — 3 shells per volley, no fail state, `+5000` Perfect Clear bonus!
- **Mt. Hood Summit Boss Duel:** Battle the towering **10-HP Alpha 'Squatch** darting behind rocky summit crags in a blizzard! Blast his incoming snowballs out of midair (`+200` pts each) to protect your **3 Ranger Hearts** with unlimited shells and snappy Zapper responsiveness.
- **2A03 NES Chiptune & SFX Engine (`src/audio.s`):** Hardware-safe zero-stuck-note audio engine with 4 looping chiptune tracks (Title, Story Mystery, Clay Bonus, Summit Boss) and 18 sound effects.

## ROM Specs (Real Hardware / EverDrive Ready)
- **File:** `mt_hood_squatch_hunter.nes` (65,552 bytes, standard iNES format)
- **Mapper:** Mapper 3 (**CNROM**) — 32 KB PRG-ROM + 32 KB CHR-ROM (4 × 8 KB bus-conflict-free switchable CHR banks)
- **Region:** NTSC (60 Hz)
- **Zapper Implementation (`src/zapper.s`):** Real CRT-accurate Port 2 (`$4017`) trigger debounce, anti-cheat all-black frame (with ~56-scanline phosphor afterglow delay), and full-frame pure-white (`$30`) sequential multi-target hitbox polling.
- **Display:** Original Nintendo Zapper requires a standard **15 kHz CRT TV**. An optional **GAMEPAD** crosshair mode (`CTRL: GAMEPAD`) is built in for modern TVs and emulators!

## Controls
- **Title Screen / Menus:** Shoot options directly with the **Port 2 Zapper**, or use **Port 1 Gamepad** (`Up`/`Down`/`Select`, `Left`/`Right` on Mode/Ctrl, `Start`/`A` to confirm).
- **Story Cutscenes:** Pull the **Zapper trigger anywhere** or press `Start`/`A` to advance at your own reading pace.
- **Gameplay (Zapper):** Aim at the CRT and pull the trigger!
- **Gameplay (Gamepad):** `D-Pad` moves the crosshair, `A` or `B` fires.

## Building from Source
Requires `cc65` (`cc65`, `ca65`, `ld65`) and `python3`:
```bash
make clean && make
```
