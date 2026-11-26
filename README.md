# Slapland (Шлёпляндия)

![Language](https://img.shields.io/badge/language-C%2B%2B17-blue)
![Framework](https://img.shields.io/badge/GUI-Qt%206-41CD52)
![License](https://img.shields.io/badge/license-GPL--3.0--or--later-green)
![Platform](https://img.shields.io/badge/platform-Linux%20%7C%20Windows-lightgrey)

A small arcade game about octopuses and falling ice blocks.
Небольшая аркада про осьминогов и падающие ледяные глыбы.

![Gameplay](slapland_screenshot1.png)

---

## English

### About

**Slapland** is a small arcade game written in C++ using **Qt 6** and **FFmpeg**.
The blue octopus follows your cursor, while the red octopuses chase it.
Lure them under the falling ice blocks to slap them — but don't get slapped yourself!

- ⚙️ Self-contained CMake build, no exotic dependencies
- 🌍 Two interface languages: English and Russian
- 🎨 Day/night and season cycle with dynamically tinted sprites
- 🎵 Procedurally generated music and sound effects
- 🖥️ Adjustable resolution, fullscreen mode, font size and game speed
- 📄 Free software: **GPL-3.0-or-later**

### Gameplay

- The **blue octopus** follows your mouse cursor.
- The **red octopuses** chase the blue one.
- Drag them under an **ice block**: when the block falls, they get slapped and you score.
- The blue octopus must not touch a block or get caught — otherwise you lose.
- Reach the target number of slaps (**100 by default**, see [Configuration](#configuration)) to win.

### Controls

| Key | Action |
|---|---|
| Mouse | Move the blue octopus |
| `Esc` | Menu / back |
| `M` | Mute |
| `P` | Pause |
| `O` | Freeze the sky cycle |
| `T` | Show FPS/TPS counter |
| `F11` | Toggle fullscreen |

### Building from source

Requirements: **CMake ≥ 3.16**, a C++17 compiler (GCC/Clang/MSVC), **Qt 6** (base + multimedia), and **FFmpeg** development libraries.

Linux (ALT-based, e.g. Simply Linux):

    apt-get install cmake gcc-c++ qt6-base-devel qt6-multimedia-devel libavutil-devel libavcodec-devel libavformat-devel
    cmake -B build
    cmake --build build -j$(nproc)

Windows (Qt Creator or command line):

    cmake -B build -DCMAKE_PREFIX_PATH="C:/Qt/6.x.y/msvc2019_64"
    cmake --build build --config Release

### Configuration

All game settings are stored in a plain JSON file and preserved between launches.

**File location:**

| OS | Path |
|---|---|
| Linux | `~/.config/Slapland/slapland_settings.json` |
| Windows | `%APPDATA%\Slapland\slapland_settings.json` |
| Windows (portable) | `portable\slapland_settings.json` next to the .exe |
| Override | environment variable `OCTOPUS_ICE_HOME` — any directory |

**Available keys:**

| Key | Type | Default | Description |
|---|---|---|---|
| `target_score` | integer | `100` | **Number of slaps needed to win. Any value from 10 to 100 000.** |
| `game_speed` | integer ×100 | `100` | Game speed, 50–150 (= 0.5×–1.5×) |
| `sound_volume` | integer | `50` | Sound volume, 0–100 |
| `music_volume` | integer | `50` | Music volume, 0–100 |
| `font_size` | integer ×100 | `100` | UI font scale, 50–150 |
| `resolution_index` | integer | auto | Index into the resolution list from Settings |
| `language` | string | `en` | `en` or `ru` |
| `fullscreen` | bool | `false` | Start in fullscreen |
| `version` | integer | `1` | Settings file format version (do not edit) |

Example — to make the game shorter, open the file in any text editor and change:

```json
"target_score": 50

