# Ratatouille - XBE Recomp

<a href="https://recomplauncher.com"><picture><source media="(prefers-color-scheme: dark)" srcset="https://recomplauncher.com/assets/press/launcher/badge-light.svg"><img alt="Get it on RecompLauncher" src="https://recomplauncher.com/assets/press/launcher/badge-dark.svg" height="48"></picture></a>

An unofficial native PC port of the original Xbox version of Ratatouille (USA, 2007), with extended graphics options and other enhancements.

This port was created using the [Xbox XBE Recomp](https://github.com/TGP482/XboxXBE-Recomp) tool.

> [!NOTE]
> This project does not include any game assets. You must provide the files from your own legally acquired copy of the game to install or build.

## Status

Checked from 27 December 2026 to 1 January 2027 on one Windows 11 PC (Intel Arc B390), with scripted input:

- **Works:** title screen and menus, creating, saving and loading a profile, the intro video, the start of the story levels, dream worlds, chases, slides and raft levels, Rat Race for two players through the opening seconds, sound output, 16:9 and 4:3 picture, the settings panel, Recomp Settings in the Options menu, quitting from the main and pause menus, 60 fps in a minute of the kitchen level. Game speed and movement are the same at 30, 60 and 120 fps in the first garden level (speed also uncapped, about 190 fps).
- **Renderers:** DirectX 12 for everything above. DirectX 11 and Vulkan were compared in one level and in the opening scene, and looked the same.
- **Not tested:** playing any level to its end, chases, slides and minigames above 60 fps, saving during the story, the cooking minigames as the story starts them, the other multi-player minigames (locked at the start), a real controller, HDR, texture replacement, MSAA and Linux. The v0.1.0 zip was extracted, set up and run into the first garden level on the same PC only, the v0.1.1 zip to the title screen, and the v0.1.2 zip through the opening scene of a new game. RecompLauncher itself was not tried: a script made the same calls it makes.

## Installation

You need Windows 10 or 11 (64-bit) and your own copy of the USA release for the original Xbox. Other releases have not been tried.

- Download the Windows zip from [Releases](https://github.com/jeremybris/Ratatouille-Recompiled/releases) and extract all of it into a folder of its own.
- Put your game files in the `assets` folder. This can be an ISO, or the extracted data files.
- Run `Ratatouille.exe`. The first start compiles the game's code for your PC, which takes a few minutes and only happens once for each version. Choose Start when it says the game is ready.
- To update, extract the new zip over the old folder. Saves (`hdd`) and settings stay.
- Recomp settings can be adjusted through the Settings overlay, which is opened with F10, or Back and Start together on a controller.
- The same settings are in the game itself: **Options > Recomp Settings**, from the main menu and from the pause menu. Up and Down pick a line, Left and Right (or A) change it, and the first line, `Page`, goes through Display, Graphics, General, Input Devices and Textures. Changes take effect and are saved at once.
- To close the game, choose **Quit** on the main menu or **Quit to Desktop** on the pause menu. Both ask first. **Quit Game** on the pause menu is the game's own line and goes back to the main menu.
- `SKIP INTRO VIDEOS` in the overlay (`skip_intro` in `settings.toml`) is on by default. It leaves out the five company logos at the start and the story's opening movie before the first level. Turn it off to see them; the logos come back at the next start.

### With RecompLauncher

Releases from v0.1.1 on carry a `recomplauncher.json`, so [RecompLauncher](https://recomplauncher.com) can ask for your copy of the game, translate its code and show the settings. Under the launcher everything the port writes (saves, settings, logs, caches, texture packs) is in the `recompdata` folder inside the game's folder.

- The launcher marks [Redump's full dump of the USA disc](http://redump.org/disc/49747/) (TQ-265, 7,825,162,240 bytes, CRC32 `7dc8f077`) as verified. A trimmed image (XISO) works too, without the mark.
- If you played a zip release before and add that folder to the launcher, your saves are not moved: copy `hdd` and `settings.toml` into `recompdata`.

## Features

### Display
- **Monitor** - Picks the monitor the game shows on, for Fullscreen and Borderless (and where Windowed opens). Lists every connected monitor by its Windows number and desktop resolution.
- **Display Mode** - Switch between Fullscreen, Borderless and Windowed.
- **Resolution** - Defaults to your desktop resolution, replacing the original 640x480 resolution.
- **Widescreen** - The game's own 16:9 mode, which shows more at the sides. Automatic follows the shape of the resolution, On is always 16:9, Off is the original 4:3. Changes at once, also in a level.
- **Render Resolution** - Renders the game at 20% to 200% of the output resolution, allowing supersampling or downscaling independent of the window size.
- **V-Sync** - Reduces screen tearing.
- **HDR Output** - Enables HDR10 output on displays with Windows HDR turned on, detected automatically. Highlights extend up to the display's peak brightness.
- **Max Frame Rate** - Caps the frame rate at 30, 60 (the default, as on the console), 75, 90, 120, 144, 165, 240 or 360, at the monitor's refresh rate, or not at all. The game's speed does not change with it. With V-Sync on, the monitor's refresh rate is the limit as well. If anything misbehaves above 60, go back to 60. On a screen without variable refresh, a cap that does not divide its refresh rate looks uneven (60 on 144 Hz).
- **Stutter** - `logs/Ratatouille.log` names every frame that came much later than usual, up to 300 a run, and what it waited for. `tools/stutter.sh` measures frame times.
- **FPS Counter** - Displays the frame rate on screen.

### Graphics
- **Renderer** - Choose between DirectX 12, DirectX 11 and Vulkan.
- **Multisample Antialiasing (MSAA)** - Enables 2x, 4x or 8x MSAA to smooth jagged edges while preserving a sharp image.
- **Anisotropic Filtering** - Off, 2x, 4x, 8x or 16x (the default). Keeps textures sharp on floors and walls seen at a steep angle. Most of the gain comes by 4x.
- **Console Contrast** - Deepens the shadows and lifts the highlights a little, with the gamma curve the Xbox version of Prince of Persia: The Sands of Time uses, as in [its port](https://github.com/jeremybris/PrinceOfPersia-SoT-Recompiled). Off by default: Ratatouille sets no such curve on the console.
- **Colour Blind Mode** - Adjusts the colours for Protanopia, Deuteranopia or Tritanopia.

### Textures
- **Texture Replacement** - Replaces the game's textures with the .dds or .png images in the textures\replacement folder beside the exe.
- **Texture Dumping** - Saves the game's ordinary 2D textures as they are used (not cube maps or movie frames) into the textures\dumps folder beside the exe.
- **Dump Format** - Choose between PNG or DDS, which keeps the original compression and mipmaps.

### Input
- **Controller** - Xbox, PlayStation and Switch controllers, with hot plugging and rumble.
- **Keyboard** - Shares the first player's port with a controller:

| Key | Button | Key | Button |
|---|---|---|---|
| W A S D | Left stick | Space, Enter | A |
| I J K L | Right stick (camera) | Left Shift, Backspace | B |
| Arrows | D-pad | E / Q | X / Y |
| Esc, P | START | F / G | Black / White |
| Tab | BACK | Left Ctrl / R | Left / right trigger |

### General
- **Pause On Focus Loss** - Pauses the game and its sound while the window is in the background or minimized.
- **Audio Mode** - Plays in 5.1 surround, stereo or mono, picked automatically by default.

### Miscellaneous
- **Boot Splash** - Place a `splash.png` (or `.bmp`) beside the exe to display a splash screen at launch.

## System Requirements

### Minimum
- **OS**
  - Windows 10 64-bit
- **CPU** - 64-bit with SSE4.2
- **GPU** with support for Direct3D 12, Direct3D 11 or Vulkan 1.3
- **Storage** - 2 GB for the port and its first start, besides the game

## Building

### 1. Clone the Repository
Clone this repository using [Git](https://git-scm.com/).

### 2. Add the Required Game Files
Place your extracted game data files in the `assets` folder. `default.xbe` must be there, with the game's folders beside it. `python tools/xiso.py extract <your.iso> assets` takes them out of a disc image (it needs [Python 3](https://www.python.org/)); any other Xbox disc image extractor will do.

### 3. Install Dependencies
Install Visual Studio 2022 with **Desktop development with C++**, **C++ Clang tools for Windows** and **C++ CMake tools for Windows** (`build.bat` offers to add the last two).

### 4. Build the Project
Run `build.bat`. The first build recompiles the game and takes a while. The exe is written to `out\build\release`. `release.bat v0.1.0` then packs a release zip, without game code or game data (it needs [7-Zip](https://www.7-zip.org/)).

## Credits

- [Xbox XBE Recomp](https://github.com/TGP482/XboxXBE-Recomp), the recompiler and runtime this is built on. The copy in `sdk` has changes made for this port; `sdk/UPSTREAM_COMMIT` names the version it started from.
- [XenonRecomp](https://github.com/hedge-dev/XenonRecomp) for the overridable function layout and instruction hooks.
- [Zydis](https://github.com/zyantific/zydis) for decoding x86 instructions, [toml++](https://github.com/marzer/tomlplusplus) for the configs, [Dear ImGui](https://github.com/ocornut/imgui) for the settings overlay and [SDL](https://github.com/libsdl-org/SDL) for the window, input and controllers.
