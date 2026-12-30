# Mt. Hood 'Squatch Hunter (NES)

An original homebrew light-gun game for original **Nintendo Entertainment System (NES)** hardware, **EverDrive N8 / N8 Pro** flash carts, and the **Nintendo Zapper** (Controller Port 2).

> **Download & Play:** Grab [`mt_hood_squatch_hunter.nes`](mt_hood_squatch_hunter.nes) directly from this repository, copy it to your EverDrive SD card, plug a controller into Port 1 and a Nintendo Zapper into Port 2 (on a CRT TV), and boot!

## Screenshots (Captured from FCEUX)

| Title Screen | Location Select |
| :---: | :---: |
| ![Title Screen](docs/nes_title.png) | ![Location Select](docs/nes_loc_select.png) |

| 1. Trillium Lake (Dawn Mist) | 2. Timberline Lodge (Alpine Snow) |
| :---: | :---: |
| ![Trillium Lake](docs/nes_trillium_lake.png) | ![Timberline Lodge](docs/nes_timberline_lodge.png) |

| 3. Ramona Falls (Emerald Falls) | 4. Lost Lake Camp (Moonlit Camp) |
| :---: | :---: |
| ![Ramona Falls](docs/nes_ramona_falls.png) | ![Lost Lake Camp](docs/nes_lost_lake_camp.png) |

| Zapper Hit Reaction | Mt. Hood Forest Ranger Popup |
| :---: | :---: |
| ![Zapper Hit](docs/nes_zapper_hit.png) | ![Forest Ranger Popup](docs/nes_ranger_popup.png) |

## ROM Specs (Real Hardware / EverDrive Ready)
- **File:** `mt_hood_squatch_hunter.nes` (65,552 bytes, standard iNES format)
- **Mapper:** Mapper 3 (**CNROM**) — 32 KB PRG-ROM + 32 KB CHR-ROM (4 × 8 KB bus-conflict-free switchable CHR banks)
- **Region:** NTSC (60 Hz)
- **Zapper Implementation (`src/zapper.s`):** Real CRT-accurate Port 2 (`$4017`) trigger debounce, anti-cheat all-black frame (with ~56-scanline phosphor afterglow delay), and full-frame 32×32 pure-white (`$30`) hitbox polling.
- **Display:** Original Nintendo Zapper requires a standard **15 kHz CRT TV**. An optional **GAMEPAD** crosshair mode is built in for modern TVs and emulators!

## The 4 Mt. Hood Locations
1. **Trillium Lake (Dawn Mist)** — Snow-capped Mt. Hood alpenglow reflecting in Trillium Lake, wooden fishing dock, cattails, and shimmering dawn water.
2. **Timberline Lodge (Alpine Snow)** — Close-up snowy Mt. Hood summit, historic A-frame Timberline Lodge with warm glowing windows, snowdrifts, and rare faster **Alpine Silverback** Sasquatches.
3. **Ramona Falls (Emerald Falls)** — Towering Pacific Northwest evergreens, stepped basalt canyon cliffs, roaring whitewater cascades, and giant mossy ferns.
4. **Lost Lake Camp (Moonlit Camp)** — Starry twilight sky, crescent moon, dark silhouetted Mt. Hood, glowing amber A-frame tent, and an animated crackling campfire.

## Game Modes & Controls
- **1 'SQUATCH TOUR** — Classic 1-target hunt cycling through all 4 Mt. Hood locations with escalating speeds & quotas.
- **2 'SQUATCH TOUR** — Fast-paced double-Sasquatch waves across all 4 locations.
- **SELECT LOCATION** — Jump straight to any of the 4 Mt. Hood locations.
- **CTRL: ZAPPER / GAMEPAD** — Toggle between real **Port 2 Nintendo Zapper** (default) and **Port 1 Gamepad Crosshair** (`D-Pad` to aim, `A`/`B` to shoot).

### Playing on Real NES + EverDrive
1. Copy `mt_hood_squatch_hunter.nes` onto your EverDrive N8 / N8 Pro microSD card.
2. Plug a **Controller into Port 1** and a **Nintendo Zapper into Port 2**.
3. On the Title Screen and Location Select screen, you can either **shoot menu options directly with the Zapper** or use Controller 1 (`Up`/`Down`/`Select` + `Start`/`A`).

### Playing in an Emulator (Mesen / FCEUX)
- Open `mt_hood_squatch_hunter.nes` and ensure **Port 2** is set to **Zapper** (mouse aims and left-click pulls the trigger).

## Building from Source
Requires `cc65` (`cc65`, `ca65`, `ld65`) and `python3`:
```bash
make clean && make
```
