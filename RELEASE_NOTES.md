## v0.1.30

- **`SoftText` VRAM halving & `wrap_px` LRU cache (`src/soft_ui.hpp`, `src/soft_ui.cpp`):** renders pure-white glyph textures once and tints via hardware `SDL_SetTextureColorMod`/`AlphaMod` (cuts outlined/shadowed dialogue VRAM in half and stops fading alpha from thrashing cache), lowers PSP glyph cap to `48`, and caches the last 16 `wrap_px()` layouts to eliminate per-frame `TTF_SizeUTF8()` storms on 333 MHz MIPS.
- **Full transition sync (`src/vn_vm.cpp`, `src/vn_render.cpp`):** pauses typewriter and Auto Mode during `bg_fade_active_` / `trans_active_` / opaque veils, and lets Confirm (`X`) finish active fades/wipes cleanly without skipping unread dialogue.
- **Reduced Memory Stick FAT32 wear (`src/vn_vm.cpp`, `src/vn_render.cpp`):** raised periodic autosave interval from every `10` to every `25` lines (scenario transitions, choices, and pause/exit still save immediately).
- No script rebuild required — just update **`EBOOT.PBP`** (via Luminous Hub or GitHub Releases).
- Synced `kVersion` and `APP_VERSION` to **`0.1.30`**.

---

## v0.1.29

- **Instant memory-only Save/Load replay (`src/vn_engine.hpp`, `src/vn_saves.cpp`):** rewritten `load_state_file()` replays `0..saved.pc` in RAM with zero intermediate Memory Stick I/O, saves/restores `C <last_select>` (backward-compatible) for `OP_IF`/`OP_JUMP`, clears sprites on `OP_BLACKOUT`, and restores camera, zoom, persistent screen veil, and tone state.
- **PSP VRAM FX texture cleanup & Z-order (`src/vn_engine.cpp`, `src/vn_render.cpp`):** added `clear_render_fx_textures()` called from `release_vram()` / `~VnEngine()` to clean up procedural iris/mosaic streaming textures on suspend/exit; switched sprite sorting to `std::stable_sort`.
- No script rebuild required — just update **`EBOOT.PBP`** (via Luminous Hub or GitHub Releases).
- Synced `kVersion` and `APP_VERSION` to **`0.1.29`**.

---

## v0.1.28

- **Setup Launcher reliability & Windows/Linux polish (`tools/setup_gui.py`, `tools/setup_base.py`):**
  - Fixed Python 3 `NameError` closure bug in conversion error dialogs.
  - Fixed **Play on PC** inside Linux AppImages (auto-injects bundled `usr/lib/player` into `LD_LIBRARY_PATH`) and Windows `pc_bin` DLL lookup, plus checks for `data/scripts` before launch.
  - Enabled **Windows HiDPI awareness** (`SetProcessDpiAwareness`), safe Windows PSP drive detection (`GetLogicalDrives` + `GetDriveTypeW` + `SetErrorMode`, zero "No Disk" popups), silent `CREATE_NO_WINDOW` `ffmpeg` calls, window icon (`iconphoto`), cross-platform fonts (`Segoe UI` / `Noto Sans`), remembered source/output folders, and `--version` CLI flag.
- Synced `kVersion` and `APP_VERSION` to **`0.1.28`**.

> **Note:** No copyrighted game files are included. Supply your own PC copy of the game.

---

## v0.1.27

- **Fixed PSP Memory Stick FX timing drift (`src/vn_engine.cpp`, `src/vn_render.cpp`):** all 7 animation clocks (`cam_start_`, `cam_zoom_start_`, `shake_start_`, `bg_fade_start_`, `flash_start_`, `slot.fade_start`, `slot.move_start`) now use deferred start sentinels (`-1.f` / `-2.f`) so every pan, zoom, shake, fade, and flash begins on the **first rendered frame AFTER Memory Stick PNG/audio I/O finishes**.
- Synced `kVersion` and `APP_VERSION` to **`0.1.27`**.

> **Note:** No copyrighted game files are included. Supply your own PC copy of the game.

---

## v0.1.26

- **Fixed PSP hardware `1×N` / `N×1` GU texture stride corruption (`src/vn_render.cpp`):** replaced `1×24` (`s_fe_v`) and `28×1` (`s_fe_h`) slide-feather textures with 8 zero-VRAM solid `fill()` bands and aligned `s_mos_tex` (`32×18`) and `s_circ_tex` (`64×36`) to 16px widths for clean PSP GU rendering.
- Synced `kVersion` and `APP_VERSION` to **`0.1.26`**.

> **Note:** No copyrighted game files are included. Supply your own PC copy of the game.

---

## v0.1.25

- **Squirrel `.nut` FX Parity & PSP Performance Overhaul (`tools/sq_compile.py`, `src/vn_vm.cpp`, `src/vn_engine.hpp`, `src/vn_engine.cpp`, `src/vn_render.cpp`):**
  - **Mapped previously ignored Muramasa FX opcodes** audited across all `884` scenes in `script.npk`:
    - `OP_ZOOM (33)` from `Scale` (`4,346` calls, **permille** `1000=100%`, sprite-only `@St*`/`絵st*` layers excluded from global camera zoom).
    - `OP_CAMERA (27)` from `Move` (`4,532` calls) with **double-division bug fixed** (removed inherited `/ 16` and `/ 20` in `set_camera()`), smooth ease-out deceleration, and **dynamic mathematical overscan** (zero black edges).
    - `OP_SHAKE (32)` from `Shake` (`1,303` calls) with proper `(ms, ax, ay)` parsing, stop on `0`, and clamped continuous ambience shakes.
    - `OP_FX (34)` persistent screen veil lifecycle (`CreateColorSP` opaque vs `CreateColorEX` + `Fade` permille alpha + `FadeDelete`/`Delete` → `veil_black`/`veil_white`/`veil_red`/`veil_clear`), preserved across `RollbackSnapshot`.
    - `OP_TRANSITION (35)` from `Transition` (`1,317` calls) and `DrawDelete` (`983` calls): signature Muramasa **`blind`** shutter slats (`blind_01`), GPU-cached **`circle`** iris (`60×34`, `1` draw call), **`mosaic`** (`30×17`, `1` draw call), feathered **`slide_u/d/l/r`** (`1×24`/`28×1`, `2` draw calls), and `noise`.
    - **Overlay layer stack & `OP_CG` deduplication:** `Delete`/`FadeDelete` (incl. wildcards like `絵背景*`) pops back to the underlying BG and resets zoom/camera; consecutive identical BGs are no longer re-emitted (saves Memory Stick `IMG_Load` stalls).
  - **Cohesive sprite scaling** with active `cam_zoom` and **clean textbox auto-hide** during `trans_active_` (pressing `X` completes the active wipe instead of skipping unread dialogue).
- Synced `kVersion` and `APP_VERSION` to **`0.1.25`**.

> **Note:** No copyrighted game files are included. Supply your own PC copy of the game.

---

## v0.1.24

- **Performance optimization (`src/vn_engine.cpp`):** added early-return in `VnEngine::set_char()` when the same sprite is already active at the slot (eliminating redundant `IMG_Load()`, RGBA conversion, CPU pixel scans, and VRAM uploads) plus in-memory `s_bottom_pad_cache` per sprite stem.
- Synced `kVersion` and `APP_VERSION` to **`0.1.24`**.

> **Note:** No copyrighted game files are included. Supply your own PC copy of the game.

---

## v0.1.23

- **Fixed long-paragraph truncation & unbroken token overflow:** `SoftText::wrap_px()` now breaks long unbroken tokens safely (UTF-8), and both ADV & NVL `Original` cards wrap once before sizing and auto-expand height cleanly (up to `7` ADV / `10` NVL lines).
- Synced `kVersion` and `APP_VERSION` to **`0.1.23`**.

> **Note:** No copyrighted game files are included. Supply your own PC copy of the game.

---

## v0.1.22

- **Upgraded Magic Cube (`OP_CUBE`) minigame:** `cube_is_solved()` now accepts **any valid `6×6` Latin square** (unique `1–6` in every row and column instead of a single hardcoded array), added **live conflict highlighting** for duplicate row/column entries, added a **filled cell counter (`X/36`)**, and fixed the `-Wformat-truncation` warning in `render_cube()`.
- **Authentic *Muramasa* PC textbox & advance cursor (`Original` style):**
  - Replaced the harsh crimson/gold rectangle on narration (`speaker.empty()`) with the **centered vertical rounded translucent dark card** matching `muramasa_en.exe`.
  - Replaced the inherited *Totono* white/blue horizontal bars with the **glowing golden-white flame/teardrop advance cursor**.
- **Version sync & UI fixes:** synced `kVersion` (`0.1.11` → **`0.1.22`**) and `APP_VERSION` (`0.1.20` → **`0.1.22`**), and fixed `Optional Add-Ons` copy-paste strings (`453 Scenes` → **`883 Scenes`**, `vo.ypf` → **`voice.npk`**).

> **Note:** No copyrighted game files are included. Supply your own PC copy of the game.

---

## v0.1.21

- Added `kMaxSeOggBytes` (`320 KB`) guard before `Mix_LoadWAV()` in `play_se()` / `play_env_se()` to skip **39 oversized ambient SE clips** (`320 KB – 2.6 MB` in `sound.npk`) that caused multi-second stalls and OOM risk on PSP.

> **Note:** No copyrighted game files are included. Supply your own PC copy of the game.

---

## v0.1.20

- Fixed Windows self-updater asset lookup to download and extract `<Game>-Windows-and-PSP.zip` (replacing `<Game>Setup.exe` + `EBOOT.PBP` in place and relaunching automatically).
- Synced launcher `APP_VERSION` to `0.1.20`.

> **Note:** No copyrighted game files are included. Supply your own PC copy of the game.

---

## v0.1.19

- Customized **Backlog** overlay palette (dark lacquer/crimson/gold & light `Ivory Washi`), replacing the inherited `euphoria` blue.
- Includes the fixed `--scripts-only` `/cg/` sprite classification in `tools/build_muramasa_data.py` (`OP_CHAR = 1,617`).

> **Note:** No copyrighted game files are included. Supply your own PC copy of the game.

---

## v0.1.18

- Windows Setup launcher now self-updates in place (downloads `.exe.new`, swaps via `.bat`, and relaunches automatically instead of downloading side-by-side or opening GitHub).
- Synced launcher `APP_VERSION` to `0.1.18`.

> **Note:** No copyrighted game files are included. Supply your own PC copy of the game.

---

## v0.1.17

- Replaced the inherited `Clinical White` light theme with **`Ivory Washi`** (*Lacquer, gold & paper*).

> **Note:** No copyrighted game files are included. Supply your own PC copy of the game.

---

## v0.1.16

- Fixed the 1-frame Auto Mode text flicker when advancing to the next line.
- Added **`Auto: Wait for Voice`** option in Settings (`Display, Fonts & Audio`).

> **Note:** No copyrighted game files are included. Supply your own PC copy of the game.

---

## v0.1.15

- Fixed `Display Font` override so dialogue fonts work independently of `GUI Font`.
- Dynamic `line_h` scaling and auto-sized choice hint pill for `480×272` PSP fit.
- Customized choice selector palette (crimson / gold).

> **Note:** No copyrighted game files are included. Supply your own PC copy of the game.

---

# Luminous Prohibited Release Notes

## v0.1.3

### Improved
- **Custom Music & SFX player:** replaced the inherited summer landscape with a bespoke themed deck, horizon, orb glow, status pill, and footer for this port.
- **Right-aligned XMB `PIC1.PNG`:** moved all title text, divider, and bunny art to the right so the PSP XMB game icon never covers them.
- **Authentic `PC Original` text box:** replaced *Yosuga no Sora*'s sky-blue strip with a game-accurate **stark clinical steel-white** dialogue box (selectable under **Display & Fonts → Style → PC Original**).
- **Custom theme pair:** replaced *Sora Summer* with **Prohibited Slate / Clinical White** themes and matching live backgrounds.

---

## v0.1.2

### Improved
- **Dynamic word-wrapping choice cards**: synced Milk's auto-wrapping `render_choices()` layout (preserving each game's signature dark palette).
- **Exact choice save/load**: saving right on a decision (`OP_START_SELECT`) now restores the exact choice menu and flags on reload.
- **UTF-8 / Latin-1 polish**: synced `utf8_snap_len()` typewriter clipping and printable Latin-1 support across all 6 Luminous engines.
- **Theme-matched backlog & comment cleanup**: matched backlog cards to each game's palette and cleaned up legacy template comments.

---

## v0.1.1

### Fixed
- **Leftover Saya no Uta references**: updated `start()` prologue ID (`sy00_00` → `yst00140`), `character_dialogue_color()` cast (*Nemu, Kanae, Rin, Rika, Natsuki, Keisuke*), `main.cpp` archive/status copy (`.ypf`), and `BoxColorId::Midnight` label (`Prohibited Slate`).
- **Status pill truncation**: long scenario IDs no longer overflow the top-right status pill.

---

## v0.1.0

First public release of **Luminous Prohibited** — bring your legal PC copy of *euphoria* (YU-RIS `YPF v474`) to **PSP**, **PPSSPP**, **Windows**, and **Linux** with zero copyrighted assets included.

### Added

- **100% pure-Python YU-RIS `YPF v474` / `YSTB` pipeline (`ypf_extract.py`, `ystb_compile.py`, `build_euphoria_data.py`):**
  - Parses all 6 `.ypf` archives (`bn.ypf`, `sn.ypf`, `se.ypf`, `cg.ypf`, `cgsys.ypf`, `vo.ypf`) cleanly and builds a **`~1.1 GB`** PSP/PC pack in **~80 seconds** (zero Mono, zero `ffmpeg`).
  - Compiles all **453 story scenes** (**`34,098` English lines**), `1,749` BGs/Event CGs, `765` flush-bottom RGBA sprites, `21` BGM + `211` SFX `.ogg`, `835` BGM cues (`bgm01..14 -> m01..14`), and `9,446` voices in `voice.pak` (`9,929` voiced cues).
- **Prohibited Slate aesthetic & unified *Luminous Series* XMB art:**
  - Deep obsidian & electric ice-cyan UI, matching text box, choice cards, `Log` pill, `PIC1.PNG` (`480×272`), and `ICON0.PNG` (`144×80`).
  - 3-column Route Flowchart (*Common*, *Heroines*, *Finale* — all `12 / 12` nodes verified).
- **GUI installers for Windows & Linux:**
  - **`LuminousProhibited-Windows-and-PSP.zip`**: `LuminousProhibitedSetup.exe`, `LuminousProhibited.exe` PC player, and PSP `EBOOT.PBP`.
  - **`LuminousProhibitedSetup-x86_64.AppImage`**: self-contained Linux GUI installer + PC player **+ bundled `EBOOT.PBP`** inside `usr/bin/EBOOT.PBP`.
  - Hardened `resolve_install_target()` so a drive labeled `PSP` is never mistaken for the inner `PSP/GAME/` directory.
- **Engine stability:**
  - Includes the `SDL_mutex` voice-thread safety fix, exact `kTotalScriptLines = 34098`, and exact save/load dialogue & flag restoration.
  - Verified full 453-scene headless QA: `SC_OK=453/453`, `FLOW_FAIL=0`, `ADV=34,002`, `VOICED=9,929`, `SAVE_LOAD=1`.
