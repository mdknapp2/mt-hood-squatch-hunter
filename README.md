# Mt. Hood 'Squatch Hunter (NES)

An original homebrew light-gun game for original **Nintendo Entertainment System (NES)** hardware, **EverDrive N8 / N8 Pro** flash carts, and the **Nintendo Zapper** (Controller Port 2).

> **Direct ROM Download (EverDrive Ready):** [**Download `mt_hood_squatch_hunter.nes` (65,552 bytes)**](https://raw.githubusercontent.com/mdknapp2/mt-hood-squatch-hunter/main/mt_hood_squatch_hunter.nes) — save directly to your EverDrive SD card (verify it is exactly `65,552` bytes), plug a controller into Port 1 and a Nintendo Zapper into Port 2 on a CRT TV, and boot!

## Screenshots (Captured from FCEUX `--newppu 1`)

| Prologue: The Case of Knapp's Stolen GEM e4 | Animated Hole 18 GEM e4 Getaway Cutscene |
| :---: | :---: |
| ![Prologue](docs/nes_story_prologue.png) | ![Hole 18 Getaway](docs/nes_getaway.png) |

| Stage 1: Mt. Hood Resort (Welches Golf) | Bonus 1: Pub 26 Welches Patio Heist |
| :---: | :---: |
| ![Mt. Hood Resort](docs/nes_resort_golf.png) | ![Pub 26](docs/nes_pub26.png) |

| Bonus 2: Charlie's Bar Heist (Gov. Camp) | Bonus 3: Huckleberry Clay Shoot |
| :---: | :---: |
| ![Charlie's Bar](docs/nes_charlies.png) | ![Huckleberry Clay](docs/nes_huckleberry.png) |

| 9-Stage Location Select | Mt. Hood Summit Alpha 'Squatch Boss |
| :---: | :---: |
| ![Location Select](docs/nes_loc_select.png) | ![Summit Boss](docs/nes_summit_boss.png) |

## What's Inside (Wii U v6 Story & Bonus Parity Edition!)
- **STORY HUNT Campaign ("The Case of the Knapp's Stolen GEM e4"):** Follow all **10 story dispatches** + the animated **Hole 18 GEM e4 Getaway Cutscene** chasing the mischievous 'Squatch up Highway 26!
  1. **Prologue & Animated Hole 18 Getaway** → **Stage 1: Mt. Hood Oregon Resort (Welches Golf)**
  2. **Bonus 1: Pub 26 Welches Patio Heist**
  3. **Stage 2: Trillium Lake** → **Stage 3: Timberline Lodge**
  4. **Bonus 2: Charlie's Bar Heist (Government Camp)**
  5. **Stage 4: Ramona Falls**
  6. **Bonus 3: Huckleberry Clay Shoot**
  7. **Stage 5: Lost Lake Camp** → **Mt. Hood Summit Alpha 'Squatch Boss** → **Epilogue!**
- **LOCATION SELECT:** Jump straight into any of the **5 Tour Locations**, all **3 Bonus Stages** (`Pub 26 Heist`, `Charlie's Bar`, `Huckleberry Clay`), or the **Mt. Hood Summit Boss Duel** right away!
- **3 Authentic 20-Second Bonus Stages (Unlimited Fire):**
  - **Pub 26 Patio Heist (Welches):** Sunset Highway 26 covered cedar patio with Edison string lights! Stop thirsty 'Squatch bandits carrying frothy beer pints (`+500` / Golden `+1000`), blast arc-tossed **pepperoni pizza slices** (`+1500`), and **spare the friendly green-apron Server** (`-500`) — `0` pints escaped awards **`+5000` Perfect Heist**!
  - **Charlie's Bar Heist (Government Camp):** Cozy timber & oak tavern interior with framed Mt. Hood painting and bottle shelves! Save the cold pints, blast arc-tossed **salted pretzels** (`+1500`), and **spare Charlie the bartender** (`-500`) — `0` pints escaped awards **`+5000` Perfect Heist**!
  - **Huckleberry Clay Shoot:** Blast flying purple **huckleberry clay discs** (`+500`) and fast gleaming **golden pie tins** (`+1000`) across the sunset ridge — hit `10+` in 20 seconds for **`+5000` Sharpshooter**!
- **4 Bonus Target Types in Regular Hunts:**
  - **Rare Golden 'Squatch:** Fast shimmering variant worth **`+2000` pts**.
  - **Flying UFO Saucer:** Cruises across the Mt. Hood sky (`+1500` pts).
  - **Friendly "Don't Shoot" Decoys (Hiker & Black Bear):** Costs **`-500` pts** and triggers a Ranger scold.
  - **Signature Interactive Stage Props (1 per stage):** Shoot it for **`+1000` pts & `+1` shell refill** (`Hole 18 Golf Flagstick`, `Trillium Buoy`, `Timberline Brass Bell`, `Ramona Giant Pinecone`, `Lost Lake Lantern`).
- **Mt. Hood Summit Boss Duel:** Battle the **10-HP Alpha 'Squatch** darting behind rocky summit crags in a blizzard! Blast his snowballs out of midair (`+200` pts) to protect your **3 Ranger Hearts**.
- **2A03 NES Chiptune & SFX Engine (`src/audio.s`):** Hardware-safe zero-stuck-note audio engine with 4 looping chiptune tracks and 18 sound effects.

## ROM Specs (Real Hardware / EverDrive Ready)
- **File:** `mt_hood_squatch_hunter.nes` (`65,552` bytes, standard iNES format)
- **Mapper:** Mapper 3 (**CNROM**) — 32 KB PRG-ROM + 32 KB CHR-ROM (4 × 8 KB bus-conflict-free switchable CHR banks, 11 full screens)
- **Region:** NTSC (60 Hz)
- **Zapper Implementation (`src/zapper.s`):** Real CRT-accurate Port 2 (`$4017`) trigger debounce, anti-cheat all-black frame, and full-frame pure-white (`$30`) sequential multi-target hitbox polling.
- **Display:** Original Nintendo Zapper requires a standard **15 kHz CRT TV**. An optional **GAMEPAD** crosshair mode (`CTRL: GAMEPAD`) is built in for modern TVs and emulators!

## Controls
- **Title Screen / Menus:** Shoot options directly with the **Port 2 Zapper**, or use **Port 1 Gamepad** (`Up`/`Down`/`Select`, `Left`/`Right` on Mode/Ctrl, `Start`/`A` to confirm).
- **Story Cards & Getaway Cutscene:** Pull the **Zapper trigger anywhere** or press `Start`/`A` to advance/skip.
- **Gameplay (Zapper):** Aim at the CRT and pull the trigger!
- **Gameplay (Gamepad):** `D-Pad` moves the crosshair, `A` or `B` fires.

## Building from Source
Requires `cc65` (`cc65`, `ca65`, `ld65`) and `python3`:
```bash
make clean && make
```
