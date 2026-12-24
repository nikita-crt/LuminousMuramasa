<p align="center">
  <img src="docs/assets/luminous-muramasa.png" width="120" alt="Luminous Muramasa logo" />
</p>

<h1 align="center">Luminous Muramasa</h1>

<p align="center">
  <b>PSP, PPSSPP, Linux &amp; Windows port of <i>Full Metal Daemon Muramasa</i> (Nitroplus)</b><br/>
  Pure-Python NPK3 + Squirrel RIQS converter · Built on the <b>Luminous Series</b> C++17 / SDL2 engine
</p>

> [!CAUTION]
> **NO game assets, scripts, audio, images, or copyrighted content are included in this repository or its releases.**
> You must supply your own legally obtained PC copy of *Full Metal Daemon Muramasa* (JAST USA). This project is an unofficial open-source engine & converter (MIT License) intended for personal archival and preservation.

> [!NOTE]
> *Full Metal Daemon Muramasa* contains mature themes (18+). Intended for adult players who own the original game.

---

## What's Inside

| Stat | Value |
| --- | --- |
| **Source Engine** | Nitroplus `NPK3` (AES-256-CBC + Zstandard) &amp; Squirrel 3.x `RIQS` bytecode |
| **Scenes Compiled** | **883 / 883** (`0` errors — `.nut` + `lang/en/*.nut` → `LRVN v1`) |
| **Dialogue Lines** | **39,028** English lines |
| **Voices Matched** | **31,768** `.ogg` lines (from **35,531** in `voice.npk` → `voice.pak`) |
| **Backgrounds / CGs** | **479** BGs (`1,300` cues) + **911** CGs (`2,008` cues), resized to `480×272` |
| **Standing Sprites** | **523** base assets |
| **BGM / SE** | **56** BGM tracks (`1,429` cues via `@mbgmXX`) + **704** SEs |
| **Choices** | **166** choice prompts |
| **Defaults** | `x2` UI font · `VeraSerif` · `PC Original` text box · crisp vector button icons |
| **PSP Safety** | `scePowerRegisterCallback` + `PakArchive::reopen()` sleep/resume crash protection |

---

## XMB Preview

<p align="center">
  <img src="assets/PIC1.PNG" width="480" alt="Luminous Muramasa XMB PIC1" />
</p>

---

## Quick Setup (Zero Mono · Zero ffmpeg)

1. Download **`LuminousMuramasaSetup`** from the [Releases](https://github.com/nikita-crt/LuminousMuramasa/releases) page (or run from source).
2. Point it to your PC folder containing `script.npk`, `cg.npk`, `sound.npk`, and `voice.npk`.
3. Select your PSP drive (auto-routes to `PSP/GAME/LuminousMuramasa/`) or any local folder.
4. Click **Convert &amp; Install**.

### CLI Usage

```bash
pip install pillow cryptography
python3 tools/build_muramasa_data.py \
  --game-dir "/path/to/Full Metal Daemon Muramasa" \
  --work "/path/to/work_dir"
```

---

## Controls (PSP / PPSSPP)

- **Cross (`X`) / Right**: Advance dialogue
- **Left / L**: Rewind / previous scene
- **R**: Skip forward / next scene
- **Square**: Backlog
- **Triangle**: Quick menu / save &amp; load
- **Start / Select**: System menu &amp; display settings

---

## Part of the Luminous Series

Manage &amp; update every Luminous port from one app with **[LuminousHub](https://github.com/nikita-crt/LuminousHub)**.

- License: **MIT**
- Architecture notes: [ARCHITECTURE.md](ARCHITECTURE.md)
