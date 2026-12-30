![大肥鱼的杂活](assets/title/zh.webp)

# 大肥鱼的杂活

[English](README.md) | **简体中文** | [日本語 (完整说明)](README.ja.md)

以弹反为核心的类《只狼》3D 剑戟动作游戏。你是一位鲸鱼女仆，手持饭勺和银色水盆，依次挑战四位对手：Grok、Gemini、GPT 和 Claude。

**[在 itch.io 下载](https://gloomydog-game.itch.io/big-fat-fish-jobs)**

[![在 YouTube 观看宣传视频](docs/trailer.zh.webp)](https://www.youtube.com/watch?v=EMsYsyQQp2o)

- **靠弹反取胜。** 刀刃闪出黄光的瞬间，用水盆弹开攻击。打崩对手的架势后施展终结技，成功三次即可获胜。
- **红色的“危”招式无法防御。** 遇到突刺就迎面闪避将其看破，遇到扫腿就跳起，遇到擒抱就闪开。
- **四位对手，每位三个阶段。** 每位对手有 20 到 33 种招式，场景也会随阶段变换。
- **四种难度**，从简单到炼狱。在炼狱难度下，击败对手后不会恢复体力。
- **练习模式**可以只打一位对手、一个阶段或一个招式，并提示弹反过早还是过晚。
- **装备。** 击败对手可获得其服装，通关可获得武器和防具。
- 支持英语、简体中文和日语，可使用键盘或手柄。

## 用 C 语言编写，不使用游戏引擎

本游戏用 C 语言、SDL2 和 OpenGL 3.3 写成，没有使用 Unity、Unreal、Godot 等任何游戏引擎。渲染、骨骼动画、头发与裙摆的物理、战斗和菜单，全部由本仓库中的代码实现。模型、贴图和字体都已内嵌，整个游戏就是一个约 38 MB 的可执行文件。

## 音乐当场生成

游戏里没有任何音频文件。音乐和所有音效都由代码在游玩时实时合成 ([`src/audio.c`](src/audio.c))。音效可以在设置中切换为标准、厚重或电子风格。

## 角色

五位角色都是带完整骨骼的 3D 模型，文件位于 [`models/characters`](models/characters)。

| | 正面 / 侧面 / 背面 |
|---|:---:|
| **DeepSeek**，大肥鱼 (玩家) | <img src="docs/models/big-fat-fish.webp" width="640" alt="DeepSeek 的三视图：蓝发的鲸鱼女仆"> |
| **Grok**，黑冠女王 | <img src="docs/models/grok-chan.webp" width="640" alt="Grok 的三视图：金发，头戴王冠，身穿黑色哥特裙"> |
| **Gemini**，双星之猫 | <img src="docs/models/gemini-chan.webp" width="640" alt="Gemini 的三视图：猫耳，蓝紫渐变长发"> |
| **GPT**，白龙贤者 | <img src="docs/models/gpt-chan.webp" width="640" alt="GPT 的三视图：白发，头生龙角"> |
| **Claude**，花书千金 | <img src="docs/models/claude-chan.webp" width="640" alt="Claude 的三视图：橙发，身穿白裙"> |

武器和装备位于 [`models/weapons`](models/weapons)：

<img src="docs/models/weapons.webp" width="800" alt="饭勺、水盆、三叉戟、鲸之盾、银饭桶、鲸之盔、Claude 的剑与书、Gemini 的短剑、GPT 的法杖与光刃、Grok 的战斧">

## 内存占用

在 Linux、1920x1080、Intel Iris Plus 核芯显卡上实测。

| 场景 | 内存 (RSS) | 显存 |
|---|---:|---:|
| 标题画面 | 125 MB | 260 MB |
| Claude 第三阶段 | 129 MB | 260 MB |
| Grok 第三阶段 | 137 MB | 330 MB |
| Gemini 第三阶段 | 149 MB | 440 MB |
| GPT 第三阶段 | 158 MB | 410 MB |

内存数值包含与其他程序共用的系统库。核芯显卡的显存取自系统内存，其数值取决于驱动和分辨率，每次运行也会有所不同。

## 安装

需要支持 OpenGL 3.3 的显卡。请在 Releases 页面下载对应系统的文件。

| 系统 | 文件 | 安装方法 |
|---|---|---|
| Arch Linux | `big-fat-fish-jobs-1.2.0-1-x86_64.pkg.tar.zst` | `sudo pacman -U <文件>` |
| Debian 12 及以上、Ubuntu 24.04 及以上 | `big-fat-fish-jobs_1.2.0-1_amd64.deb` | `sudo apt install ./<文件>` |
| Windows 10 及以上 (64 位) | `big-fat-fish-jobs-1.2.0-windows-x64.zip` | 解压后运行 `shionari-gl.exe` |

在 Linux 上，可从应用菜单启动，或运行 `shionari-gl`。Windows 版使用自签名证书签名，Windows 默认不信任此类证书，因此 SmartScreen 可能会弹出警告。

## 操作

| | 方向键布局 | WASD 布局 | PlayStation 手柄 |
|---|---|---|---|
| 移动 | 方向键 | WASD | 左摇杆 |
| **弹反** (长按防御) | C | L | R1 |
| 攻击・终结 | X | J | □ |
| 闪避 | 空格 | 左 Shift | ○ |
| 跳跃 (空中可再跳一次) | Z | 空格 | × |
| 喝水 (恢复，3 次) | A | H | L2 |
| 暂停 | Tab、Esc | Tab、Esc | OPTIONS |
| 镜头 | – | – | 右摇杆 |

按 F11 切换全屏。如果运行不流畅，可在设置中开启轻量模式。

## 从源码构建

```sh
# Arch Linux
sudo pacman -S --needed base-devel sdl2-compat mesa
# Debian / Ubuntu
sudo apt install build-essential pkg-config libsdl2-dev libgl-dev

make -j && ./shionari-gl
```

`tools/release.sh` 会把三个系统的安装包生成到 `dist/`，需要 Podman。Windows 版使用 MinGW-w64 交叉编译。

| 路径 | 内容 |
|---|---|
| `src/` | 战斗规则、菜单、声音、输入 |
| `src3/` | 3D 移动、镜头、特殊招式、粒子 |
| `srcgl/` | OpenGL 渲染，以及打包好的模型和标题画 |
| `models/` | 角色 (`.blend`、`.glb`) 和武器 (`.glb`) |
| `tools/` | 打包模型、标题画和字体的脚本 |
| `tests/` | 自动对战与渲染检查 |

## 许可证

代码、3D 模型和美术素材均采用 [MIT 许可证](LICENSE)。内附字体沿用各自的许可证，见下方。

## 致谢

- 字体：[M+ BITMAP FONTS](tools/FONT_LICENSE) (PixelMplus12) 和 [Fusion Pixel Font](tools/FONT_LICENSE_FUSION_PIXEL) (SIL OFL 1.1)
- [SDL2](https://www.libsdl.org/) (zlib 许可证)

本作是非官方的同人作品，与 DeepSeek、xAI、Google、OpenAI、Anthropic、FromSoftware 均无关联，也未获其认可。
