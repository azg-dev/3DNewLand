> **Fork note (azjhf-dev, 2026-12-10):** `main` tracks upstream [gminustwo/3DNewLand](https://github.com/gminustwo/3DNewLand) (GPL-2.0). This fork hosts the WebGPU browser port: design at `docs/WEBGPU_PORT.md`, work on the `webgpu-port` branch. Single-threaded Emscripten target (no SharedArrayBuffer) so it can live on static surge.sh hosting; saves in IndexedDB. Long-horizon project, no rush.

# 3DNewLand

[![release](https://img.shields.io/github/v/release/gminustwo/3DNewLand?filter=v%2A&sort=semver&display_name=tag&label=release&color=orange)](https://github.com/gminustwo/3DNewLand/releases/latest)
[![downloads](https://img.shields.io/github/downloads/gminustwo/3DNewLand/total?label=downloads&color=brightgreen)](https://github.com/gminustwo/3DNewLand/releases)
[![Discord](https://img.shields.io/discord/1578498908102066188?label=Discord&logo=discord&logoColor=white&color=5865F2)](https://discord.gg/capWGeHNm4)
[![Buy Me a Coffee](https://img.shields.io/badge/Buy%20Me%20a%20Coffee-support-FFDD00?logo=buymeacoffee&logoColor=black)](https://buymeacoffee.com/rengar)

*Super Mario 3D Land* (Nintendo 3DS) on PC, without an emulator: the game's own code,
recompiled from your copy into a native program, on one screen. The 3DS's top screen
fills your display at its shape (16:9, 16:10, 21:9 or 32:9) and the touch screen is never
shown: its menus are drawn over the game and its buttons are on your controller.

3DNewLand holds nothing from the game. You supply your own decrypted dump of
*Super Mario 3D Land*; the launcher builds the native code from it once.

## Features

- **One screen** in every view: the game's menus, notices and file select appear in the
  middle of the picture (a pause menu as its buttons alone); the stocked item and the camera's
  turns are buttons. **3DS mode** shows the game as the 3DS does instead: both screens, the top
  one above the touch screen, at 5:3, the mouse (or a touch screen) as the stylus.
- **Widescreen and ultrawide**: 16:9, 16:10 (Steam Deck, laptops), 21:9 and 32:9 show more
  of the level, with the HUD kept at its shape in the corners (or within the middle 16:9). The
  game's camera is widened to the whole view, so enemies, blocks and coins at the sides are there
  instead of popping in ("Draw only the 3DS's view" turns this off), and the world maps fill the
  view at the game's own framing.
- **30 FPS as the game runs it, and 60, 90, 120 or 144 FPS** by frame interpolation (pictures
  between the game's frames, one frame behind). Or the game itself draws 60 frames a second
  with AlonBorodAHub's 60 FPS patch (a preview; the MODS tab installs it), its play still at 30.
- **Up to 4K internal resolution** (9x, 2160 lines) and beyond, FSR 1 upscaling, FXAA,
  anisotropic filtering, video presets.
- **HDR** (HDR10 or scRGB), with highlight and paper-white levels and a reset.
- **Texture packs** in Azahar's format, and Henriko Magnifico's SM3DL 4K pack a click away:
  the TEXTURES tab downloads it and puts it in place.
- Stereoscopic 3D (side by side), V-Sync, an FPS counter.
- A launcher, a settings menu styled for the game (F1, or Back + Start on a controller),
  controller rebinding, save states (Select + R to save, Select + L to load: Back + RB and
  Back + LB on an Xbox pad), fast-forward (held), cheats (infinite lives, stop the timer), a
  log of every play session, in-game updates.

## Play

1. Download the newest release for your system from
   [Releases](https://github.com/gminustwo/3DNewLand/releases/latest): the Windows zip, the
   Linux AppImage (Steam Deck too) or the macOS zip (Apple Silicon). For Android, see
   [On Android](#on-android).
2. Unpack it anywhere you can write to. Your saves, settings and logs go in a `user` folder
   beside the program (beside the AppImage on Linux; on a Mac in
   `~/Library/Application Support/3dnewland`, or in a `user` folder you make beside
   `3dnewland.app`). The Mac app is not notarized: the first time, choose **Open Anyway** in
   System Settings, Privacy & Security (or run `xattr -dr com.apple.quarantine 3dnewland.app`).
3. Start `3dnewland.exe` (or the AppImage). In the launcher's GAME tab, choose your
   decrypted dump of **Super Mario 3D Land (USA, revision 1)**: a `.3ds`, `.cci`, `.cxi` or
   `.zcci` file. The launcher checks it and builds the native code (a few minutes, once).
4. Press **Play**. `3dnewland-direct.exe`, which the launcher writes beside the program,
   starts the game without the launcher; so does **Skip the launcher**.

Other releases of the game (Europe, Japan, the first USA printing) are not supported yet:
the launcher says so when it sees one.

### On Android

**[How to install on Android (video)](https://youtu.be/MQ2ipegMHRg)**

The app is `3dnewland-<version>-android-arm64.apk` on
[Releases](https://github.com/gminustwo/3DNewLand/releases) (the newest release that has it). It
needs Android 10 or newer on a 64-bit phone or handheld with Vulkan 1.1 or newer (1.3 is the
best tested), and a controller: it has no touch controls. It can't build the native code itself, so the PC version builds it:

1. On the PC, with your game file chosen: GAME tab, **Build for Android** (a few minutes).
2. Install the APK (allow your browser to install apps when Android asks) and start it once,
   so it makes its folder.
3. Connect the device to the PC over USB and open its storage. In
   `Android/data/io.github.gminustwo.newland/files/user`, put your game file, and copy the
   PC's `user/nl/recomp-android` folder into the `user/nl` folder there.
4. Start the app: the launcher finds both. Play.

The app has no in-app update: install a newer APK over it, and your saves and settings stay.
If its launcher then says the native code was built for another version, build it again on
the PC.

## Controls

| Action | Controller | Keyboard |
|---|---|---|
| Move | Left stick (or the D-pad) | W A S D (or the arrows) |
| Jump | A or B | Space (or F) |
| Run, throw | X or Y (hold) | V (or R) |
| Crouch; ground pound in the air | LB or RB, LT or RT | Q or E, Left Shift or C |
| Turn the camera (it eases back) | Right stick left / right | 2 / 3, or drag with the right mouse button |
| The game's 3D camera icons | Right stick up / down | 1 / 4 |
| Use the stocked item | Back (View, Share, -) | Backspace |
| The world map's touch screen (its worlds and courses): show, put away | Back; Back or B | Backspace; Backspace or Space |
| Pause | Start | Tab |
| Settings | Back + Start | F1 |
| Save state / load state | Back + RB / Back + LB (Select + R / Select + L) | F5 / F8 |
| Fast-forward (held, up to 3x) | Right stick click | G |
| Fullscreen | | F11 |

In menus, an Xbox or PlayStation controller chooses with its bottom button (A, Cross) and
goes back with its right one; in play its buttons keep the game's layout by position. The game's own
Ⓐ Ⓑ Ⓧ Ⓨ in its text follow the device: Cross, Circle, Triangle and Square with a PlayStation
controller, and the keys bound to them on the keyboard (Ⓕ, a space sign, Ⓡ, Ⓥ by default). A
Nintendo layout for menus, rebinding every control, the right stick's role, the trigger press
point and the stick's dead zone (5% by default) are on the settings' CONTROLS tab.

On the 3DS the stocked item and the camera arrows are on the touch screen: here they are
touches 3DNewLand makes for you while a course is on. On a world map, Back shows its touch screen
(the worlds' tabs and their courses) over the game, and Back or B puts it away; there LB and RB
choose the world, the stick or the D-pad moves a ring along the courses, and A takes Mario to
the one it rings. On the file select,
Left moves to a file's notebook and A opens it (Copy and Erase); there Left and Right choose and A
picks.

## Settings

The settings menu (F1, Back + Start) has these tabs:

- **GAME**: volume, 3DS mode (from the next start), quick save and load, restart, quit. In the
  launcher: the game file, the native code, the language (English, French, Spanish), saves
  import, updates, **Join the Discord** (chat and news; bugs still go to GitHub Issues) and
  **Buy Me a Coffee** (support the project). The game's menu has the Discord button too.
- **DISPLAY**: video presets, fullscreen, widescreen, ultrawide, fill 16:10, 4:3 mode (a quarter
  more of the level above and below), HDR, stereoscopic 3D, FXAA, smooth texture packs,
  brightness, contrast and saturation, internal resolution, anisotropic filtering, upscaling,
  frame rate (30, 60, 90, 120, 144), V-Sync, the FPS counter, the menu's size; for slower
  computers, power-saving waits, drawing only the 3DS's view, the texture packs' size and the
  graphics API (Vulkan or OpenGL).
- **HUD**: the HUD within the middle 16:9 on ultrawide screens; the size of the touch-screen
  menus drawn over the game and how much the game behind them is darkened. In a course, the
  touch screen's HUD is drawn on the top screen too, by the game itself: the stocked item's
  ring at the top, the course's number, the medals and the lives along the bottom.
- **CHEATS**: Infinite lives (no life is lost) and Stop the timer (a course's timer stays at
  its full time and never runs down).
- **TEXTURES**: texture packs (in `user/mods/textures/`, the first listed wins), a button that
  downloads Henriko Magnifico's SM3DL 4K pack (175 MB) into that folder, and the dumping of the
  game's textures.
- **CONTROLS**, **MODS** and **REPORT** (your session logs, and the bug report form). MODS lists
  the game mods (in `user/mods/game/`) and installs AlonBorodAHub's 60 FPS patch as one: it
  downloads the patch (3 KB) from its author's GitHub, checks it, and makes the executable
  header it needs from your game file. Turn the mod off in the list for the game's own 30.

## Saves

Saves are in `user/native-save/savedata/GameData.bin` (the game's own file: its three files
and its settings). **Import saves...** in the launcher brings them from a 3DS backup
(Checkpoint, JKSM) or a 3DS emulator's folder (Azahar, Citra, Lime3DS); the saves it replaces
go to `user/nl/save-backups/` first. Save states are in `user/states/` and load only into the
build that made them, with the same game mods (a state made with the 60 FPS patch on loads only
with it on).

## Known issues

- The game decides what to draw for the 3DS's own view, but it sends much beyond it (in World
  1-1, a quarter to a third of its draws lie wholly outside), so 21:9 and 32:9 show the level
  around it. Something that still appears late at the far left or right is worth a report.
- The title screen's "Press A to Start!" and the HOME Menu line are on the touch screen and
  are not shown: press A or Start on the title.
- The save import is built in (from msr2ds) but has not been tried with this game yet. Game
  mods (files in place of the game's, in `user/mods/game/<mod>/romfs/`) and texture packs (the
  TEXTURES tab dumps the game's textures with Azahar's names, and loads packs made from them)
  work.
- Only the USA release, revision 1, can be built.

## Reporting a problem

Open an issue on the [Issues](https://github.com/gminustwo/3DNewLand/issues/new/choose) page
and pick **Bug report** (or **Feature request** for an idea): the form asks for what helps.
Please check the open issues first, and report one problem per issue. The REPORT tab of the
settings lists your session logs by date and time and opens the form. What to have at hand:

- **3DNewLand's version**: at the bottom of the launcher's GAME tab and on the log's first
  line, e.g. "3DNewLand 0.1.0". Newer versions may already fix it: the launcher offers
  updates.
- **What happened and where**: the world and course (or menu, cutscene, the launcher) and
  the moment, whether it happens every time, and how to get there.
- **The session log (required)**: a bug report needs the log of the play session where the
  problem happened. Every start writes a new one, named by the date and time it started
  (`3dnewland_2026-12-05_09-43-50.log`), and the newest 10 are kept, so a later start never
  overwrites it: if you started the game again afterwards, pick the right one by its date
  and time, and drag it into the issue. It's in the `logs` folder of your user folder
  (**Open the user folder** in the launcher opens it):
  - Windows: `user\logs` next to `3dnewland.exe` (or `%LOCALAPPDATA%\3dnewland\user\logs` if
    that folder can't be written)
  - Steam Deck / Linux: `user/logs` beside the AppImage (or
    `~/.local/share/3dnewland/user/logs` if that folder can't be written)
  - Android: `Android/data/io.github.gminustwo.newland/files/user/logs` (over USB from a PC)

  It lists your settings, your PC, the frame rate every 30 seconds, where you were, and what
  the game was doing in a freeze or a crash. Your home folder is written as `%USERPROFILE%`
  or `~`, so you can attach it as it is.
- **Your setup**: the controller (and whether you start 3DNewLand from Steam), your display
  and aspect ratio, the frame rate, a texture pack or mods if you use them, your PC's CPU and
  graphics card.
- **A screenshot or a short video** for anything you can see.

Please report problems and ideas on Issues only.

## How it works

`tools/nl/recomp/` translates the game's ARM code (its `code.bin`, from your dump) into C++,
built into a library the program loads. `native/` runs it: the 3DS's operating system
services, the graphics chip (PICA200) on Vulkan or OpenGL, the DSP's audio, the touch screen
and buttons, all in the program, with no 3DS system files. The touch screen's draws are
recorded and drawn again over the top screen when they hold a menu, and the game's frames are
blended for the faster frame rates.

## Build

No dump is needed to build: the program holds nothing from the game. It needs CMake, Ninja,
GCC or Clang, SDL2, the Vulkan headers and loader, glslc (or glslangValidator), zstd, and
libpng with zlib. The version is `NL_NATIVE_VERSION` in `native/CMakeLists.txt`.

### Windows (MSYS2 UCRT64)

```sh
pacman -S --needed mingw-w64-ucrt-x86_64-{gcc,cmake,ninja,SDL2,zstd,libpng,vulkan-headers,vulkan-loader,shaderc}
cmake -S native -B build -G Ninja && cmake --build build -j 8
build/3dnewland.exe                      # from the UCRT64 shell; its user folder is build/user
python tools/package/windows.py build    # -> dist/3dnewland-<version>-windows-x64.zip
```

### Linux and the Steam Deck AppImage

```sh
sudo apt install cmake ninja-build g++ libsdl2-dev libvulkan-dev glslc libzstd-dev libpng-dev
cmake -S native -B build -G Ninja && cmake --build build
LINUXDEPLOY=<linuxdeploy AppImage> bash tools/package/appimage.sh build   # -> dist/3dnewland-<version>-x86_64.AppImage
```

### Android

The Android SDK with NDK 27.3.13750724, and JDK 17 or newer:

```sh
cd native/android
./gradlew assembleRelease -Pnl.sdl2=<SDL 2 source> -Pnl.zstd=<zstd source> -Pnl.png=<libpng source>
```

`NL_ANDROID_KEYSTORE`, `NL_ANDROID_KEYSTORE_PASS` and `NL_ANDROID_KEY_ALIAS` sign it with your
key.

### The native code by hand

```sh
python tools/nl/recomp/build_module.py --dump <dump.cci> --user <user folder> [--cxx clang++]
```

It needs Python 3 with capstone, and a C++ compiler. The library goes into
`<user>/nl/recomp/`. It is code translated from the game: keep it for your own use.

## Credits

3DNewLand is built on [msr2ds](https://github.com/gminustwo/msr2ds), the native
*Metroid: Samus Returns* port: its recompiler, 3DS runtime, renderer, launcher and menus.
The SM3DL 4K texture pack the TEXTURES tab downloads is Henriko Magnifico's; it comes from
their server and is not part of 3DNewLand. The 60 FPS patch the MODS tab installs is
AlonBorodAHub's ([mario-3d-land-60fps](https://github.com/AlonBorodAHub/mario-3d-land-60fps));
it is downloaded from its author's GitHub and is not part of 3DNewLand either.

## License

`native/` is GPL-3.0-or-later (`native/LICENSE`); `src/` and `tools/` are GPL-2.0-or-later
(`license.txt`). Dear ImGui and AMD FidelityFX FSR 1 are MIT. *Super Mario 3D Land* belongs to
Nintendo; this project contains none of it and is not affiliated with Nintendo.
