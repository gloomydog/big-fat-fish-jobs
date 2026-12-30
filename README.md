![The Big Fat Fish's Odd Jobs](assets/title/en.webp)

# The Big Fat Fish's Odd Jobs

**English** | [简体中文](README.zh-CN.md) | [日本語 (full manual)](README.ja.md)

A Sekiro-like 3D sword-fighting game built around parrying. You are a whale maid armed with a rice paddle and a silver washtub, and four bosses stand in your way: Grok, Gemini, GPT and Claude.

**[Download on itch.io](https://gloomydog-game.itch.io/big-fat-fish-jobs)**

[![Watch the trailer on YouTube](docs/trailer.webp)](https://www.youtube.com/watch?v=OxrS0gjF5FM)

- **Parry to win.** Deflect a blow with the washtub just as the blade flashes yellow. Break the enemy's posture, then finish them off. Three finishers win the duel.
- **Red moves can't be blocked.** Dodge into a thrust to see through it, jump over a sweep, and dodge a grab.
- **Four bosses, three phases each.** Every boss has 20 to 33 moves, and the arena changes with each phase.
- **Four difficulty levels**, from Easy to Inferno, where nothing heals between bosses.
- **Practice mode** for a single boss, a single phase or a single move, with early/late timing feedback.
- **Equipment.** Beat bosses to unlock their outfits, and clear the game to unlock weapons and armor.
- English, Simplified Chinese and Japanese. Keyboard and gamepad.

## Written in C, without a game engine

The game is written in C with SDL2 and OpenGL 3.3. It uses no engine such as Unity, Unreal or Godot: the renderer, skeletal animation, hair and skirt physics, combat and menus are all code in this repository. Models, textures and fonts are embedded, so the game is a single executable of about 38 MB.

## Music generated on the spot

There are no audio files. The music and every sound effect are synthesized by code while you play ([`src/audio.c`](src/audio.c)). You can switch the sound effects between standard, heavy and electronic in the settings.

## Characters

All five are 3D models with full rigs. The files are in [`models/characters`](models/characters).

| | Front / side / back |
|---|:---:|
| **DeepSeek**, the big fat fish (you) | <img src="docs/models/big-fat-fish.webp" width="640" alt="Front, side and back views of DeepSeek, a blue-haired whale maid"> |
| **Grok**, Black Crown Queen | <img src="docs/models/grok-chan.webp" width="640" alt="Front, side and back views of Grok, blonde with a crown and a black gothic dress"> |
| **Gemini**, Twin-Star Cat | <img src="docs/models/gemini-chan.webp" width="640" alt="Front, side and back views of Gemini, with cat ears and blue-to-purple hair"> |
| **GPT**, White Dragon Sage | <img src="docs/models/gpt-chan.webp" width="640" alt="Front, side and back views of GPT, white-haired with dragon horns"> |
| **Claude**, Lady of Blossoms | <img src="docs/models/claude-chan.webp" width="640" alt="Front, side and back views of Claude, orange-haired in a white dress"> |

Weapons and equipment are in [`models/weapons`](models/weapons):

<img src="docs/models/weapons.webp" width="800" alt="Rice paddle, washtub, trident, whale shield, rice-tub hat, whale helm, Claude's sword and book, Gemini's dagger, GPT's staff and aura blade, Grok's axe">

## Memory usage

Measured on Linux at 1920x1080 with Intel Iris Plus integrated graphics.

| Scene | RAM (RSS) | Graphics memory |
|---|---:|---:|
| Title screen | 125 MB | 260 MB |
| Claude, phase 3 | 129 MB | 260 MB |
| Grok, phase 3 | 137 MB | 330 MB |
| Gemini, phase 3 | 149 MB | 440 MB |
| GPT, phase 3 | 158 MB | 410 MB |

RAM includes shared system libraries. Integrated graphics take their graphics memory from system RAM. That figure depends on the driver and resolution, and varies between runs.

## Install

You need a GPU with OpenGL 3.3. Download the file for your system from the Releases page.

| System | File | How to install |
|---|---|---|
| Arch Linux | `big-fat-fish-jobs-1.2.0-1-x86_64.pkg.tar.zst` | `sudo pacman -U <file>` |
| Debian 12 or later, Ubuntu 24.04 or later | `big-fat-fish-jobs_1.2.0-1_amd64.deb` | `sudo apt install ./<file>` |
| Windows 10 or later (64-bit) | `big-fat-fish-jobs-1.2.0-windows-x64.zip` | Unzip and run `shionari-gl.exe` |

On Linux, start it from the application menu or with `shionari-gl`. The Windows program carries a self-signed signature, which Windows does not trust by default, so SmartScreen may show a warning.

## Controls

| | Arrow layout | WASD layout | PlayStation pad |
|---|---|---|---|
| Move | Arrow keys | WASD | Left stick |
| **Parry** (hold to guard) | C | L | R1 |
| Attack / finisher | X | J | □ |
| Dodge | Space | Left Shift | ○ |
| Jump (again in the air) | Z | Space | × |
| Drink (heal, 3 times) | A | H | L2 |
| Pause | Tab, Esc | Tab, Esc | OPTIONS |
| Camera | – | – | Right stick |

F11 toggles full screen. If the game runs slowly, turn on Light mode in the settings.

## Build from source

```sh
# Arch Linux
sudo pacman -S --needed base-devel sdl2-compat mesa
# Debian / Ubuntu
sudo apt install build-essential pkg-config libsdl2-dev libgl-dev

make -j && ./shionari-gl
```

`tools/release.sh` builds all three packages into `dist/` and needs Podman. The Windows version is cross-compiled with MinGW-w64.

| Path | Contents |
|---|---|
| `src/` | Combat rules, menus, sound, input |
| `src3/` | 3D movement, camera, special attacks, particles |
| `srcgl/` | OpenGL rendering, and the packed models and title art |
| `models/` | Characters (`.blend`, `.glb`) and weapons (`.glb`) |
| `tools/` | Scripts that pack the models, title art and fonts |
| `tests/` | Automated fights and rendering checks |

## License

[MIT](LICENSE), covering the code, the 3D models and the artwork. The bundled fonts keep their own licenses, listed below.

## Credits

- Fonts: [M+ BITMAP FONTS](tools/FONT_LICENSE) (PixelMplus12) and [Fusion Pixel Font](tools/FONT_LICENSE_FUSION_PIXEL) (SIL OFL 1.1)
- [SDL2](https://www.libsdl.org/) (zlib license)

This is an unofficial fan work. It is not affiliated with or endorsed by DeepSeek, xAI, Google, OpenAI, Anthropic or FromSoftware.
