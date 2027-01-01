![MAME Wii saulfabreg Wii VC Edition logo](https://github.com/saulfabregwiivc/MAME-Wii/raw/MAME-Wii-sfg-MOD/MAME-Wii-saulfabreg-Wii-VC-Logo-transparent.png)

# MAME Wii - saulfabreg Wii VC Edition

An unofficial continuation of **ToadKing's MAME Wii 1.0** (a Wii port of **SDLMAME 0.134u4**) with various bugfixes and improvements, made by saulfabreg Wii VC with the assistance of Claude's Sonnet 5.5/5.6.

## GBAtemp thread: https://gbatemp.net/threads/687953/

Various changes has been made to the original MAME Wii 1.0:

* Fixed a long-lasting bug where it occurred multiple memory overflows in MAME Wii, resulting in crashes on game change and/or emulator exit.
* MAME Wii now uses both the Wii's **MEM1** and **MEM2** RAM memories.
* Implemented a **VM (virtual memory) pagefile system** configurable to use in **NAND** (default), **SD card**, or **USB drive**.
* Patched/fixed various DSI crashes causes, including these caused by not found folders or even troubles trying to write the NVRAM files.
* Fixes to get to compile with **devkitPPC r26** and **libOGC 1.8.15-1**.
* Supports **Wiimote sideways**, **Wiimote + Nunchuk** combo, **Wii Classic Controller** and **GameCube controller**. (See **Default Controls** below for default inputs)
* **Newer Wiimotes** (Wii Remotes with Wii MotionPlus inside) support.
* Increased maximum ROM limit number from 150 to **10000**.
* **IOS58 reload** to take advantage of **USB 2.0** speeds.
* Main folder is now **device_root:/mame-wii/** in order to avoid conflicts between other versions or forks of MAME Wii.
* **WiiFlow support** for autoload games via arguments.
* **Open source!**

Please keep in mind that while most of the crashes are now fixed, there could be a few more that still remain unpatched.

If you encounter an error or even a DSI/ISI crash/exception, please be sure to check and save a copy of the generated **mame_wii_log.txt** file found in the folder **device_root:/mame-wii/** on your SD card or USB drive, and report the issue on the issue tracker or on the GBAtemp thread, attaching the log txt file obtained. The issue tracker can be accessed here: http://github.com/saulfabregwiivc/MAME-Wii/issues/

If you want to help improving more further this unofficial continuation of MAME Wii by optimizing code, improving compatibility, and a large etc., any PRs and help are welcome.

## Default Controls

Default controls are shown in this following table, but controls can be always remapped by opening the **MAME menu** and selecting **Input (general)** (global input mappings) or **Input (this Game)** (per-game input mappings).

| Button                      | Wii Remote sideways | Wii Remote + Nunchuk combo | Wii Classic Controller | GameCube Controller |
|-----------------------------|---------------------|----------------------------|------------------------|---------------------|
| Joystick                    | D-Pad               | Nunchuk analog stick       | Left analog stick      | Control Stick       |
| Button 1                    | 2                   | A                          | A                      | A                   |
| Button 2                    | 1                   | B                          | B                      | B                   |
| Button 3                    | B                   | Z                          | X                      | X                   |
| Button 4                    | A                   | C                          | Y                      | Y                   |
| Coin                        | Minus               | Minus                      | Minus                  | Z                   |
| Start                       | Plus                | Plus                       | Plus                   | Start/Pause         |
| MAME menu                   | HOME                | HOME                       | HOME                   | L + R               |
| Page up (in menus)          | (none)              | (none)                     | ZL                     | L                   |
| Page down (in menus)        | (none)              | (none)                     | ZR                     | R                   |
| Return to Prior Menu        | 1                   | B                          | B                      | B                   |
| Quit game/Exit to loader*   | Plus + Minus        | Plus + Minus               | Plus + Minus           | Z + Start/Pause     |

(*) Exit to loader only when MAME Wii is booted via arguments (WiiFlow/Single ROM Loaders/etc.) to autostart a game.

## Changelog

### 2.0.1 - January 1, 2027

* **Quick hotfix for vector games** showing garbage square artifacts and other graphical issues. (sorry about that...)
* **Add default input mappings** for **asteroid** (Asteroids) driver for **Wiimote sideways**, **Wiimote + Nunchuk**, and **Wii Classic Controller**. (originally they only mapped to GameCube controller)
* **neogeo:** begin allocating sprite (graphics) size. Fixes loading **neobombe** (Neo Bomberman) and possibly various other **NeoGeo** games.

### 2.0 - January 1, 2027

* **tweaks in the code on konamigx machine, mystwarr video, GFX memory alloc.** Fixes loading **Gaiapolis** and **Monster Maulers**.
* **use better vector rendering** from nebiun's **MAME4Wii** to fix some vector games (**Asteroids**, **Star Wars**, etc.)
* backport **Dallas DS5002FP protection emulation** and **MCS51 random number generator** from current MAME, in order to get some **gaelco2** driver games working (**World Rally 2**, **Alligator Hunt**, **Touch and Go**, etc.)*
* segas32: **swap byte order to big-endian** in the protection emulation code for **SegaSonic the Hedgehog** (rev C, sonic romset). Fixes crashing after tutorial.
* add **zaxxon**, **kangaroo**, **gottlieb** drivers to MAME Wii.
* add **Wiimote + Nunchuk combo** support with their own input entries, and assigned default input mappings for these.
* **add deadzones for both Nunchuk and Classic Controller analog joysticks inputs.** Fixes input issues in these.
* add button to **return to prior menu** (**1** on Wiimote sideways, **B** on Wiimote+Nunchuk/Classic Controller/GameCube controller).
* correct some typos in the button mapping menus.
* fix VM pagefile not starting when MAME Wii is booted with arguments to autoload a game (WiiFlow/SRLs)
* remove the features of recording/snapshot/playback/cheats since they're useless and high-memory consuming on Wii.
* add option in MAME menu to **quit game/exit to loader** (when MAME Wii is booted with arguments to autolaunch a game).
* more memory overflow, UI, libc, alloc fixes.
* add **Wii Message Board** support to write play time in the playlog.

### IMPORTANT: If you have downloaded 2.0-RC1 and you are updating from 2.0-RC1 to 2.0 or newer, YOU MUST DELETE ALL THE .cfg FILES INSIDE device_root:/mame-wii/cfg/ IN ORDER TO AVOID ANY POSSIBLE INPUT ISSUES. 2.0-RC2 INTRODUCES NEW DEFAULT MAPPINGS FOLLOWING THE ADDITION OF NUNCHUK INPUT SUPPORT. (This continuation of MAME Wii can autogenerate and save the new default.cfg file in device_root:/mame-wii/cfg/ if it doesn't exist).

(*) In order to emulate the new working gaelco2 driver games, you MUST add the following files to your romsets:
- **World Rally 2: Twin Racing** (wrally2): **wrally2_ds5002fp_sram.bin** (32 kB, CRC32 4c532e9e)
- **Alligator Hunt** (aligator): **aligator_ds5002fp_sram.bin** (32 kB, CRC32 6558f215)
- **Touch and Go** (touchgo): **touchgo_ds5002fp_sram.bin** (32 kB, CRC32 6a238adb); **touchgo_scratch** (128 bytes, CRC32 f9ca54ff)
- **Snow Board Championship** (snowboar): no additional files required.

### 2.0-RC1 - December 24, 2026

* Initial release of MAME Wii - saulfabreg Wii VC Edition.
* main folder is now **device_root:/mame-wii/** in order to avoid conflicts between other versions or forks of MAME Wii.
* MEM1/MEM2/VM (experimental) usage implementations and fixes.
* Fix crashes related to folder handle/creation, NVRAM, and a few emulator behaviors (tilemaps, bitmaps, code handling, etc.)
* Memory overflow fixes. Now DSI exceptions because of these are no more.
* IOS58 reload to take advantage of USB 2.0 speeds.

## Pre-2.0 Changelog

### 1.0 - sfg Wii VC MOD v1.0.0 - October 1, 2023

* Fix compiling with devkitPPC r26
* Increased ROM limit number from 150 to 10000
* Newer Wiimote support
* WiiFlow support

## Original MAME Wii (ToadKing) changelog

### 1.0 - December 13, 2011

* Rewritten frontend code entirely, no longer uses SDL.
* Added better joystick support; Gamecube joystick works!

### 0.6 - January 12, 2011

* Compiled with libogc 1.8.6, USB loading should be faster now if you have IOS58
* Changed video code around. Most games get a speedup or remain the same from this, but at least one (frogger) is slower for some reason.
* Widescreen support
* Fixed some games giving duplication errors and causing the emulator to exit

### 0.5 - March 26, 2010

* Downgraded to MAME 0.134u4 due to issues with some ROMs not working
* SDL no longer used for video; FPS is increased
* WiiMote Sensor support more stable
* Fixed default font being too small; the custom font has been removed

### 0.4 - November 24, 2009

* Upgraded MAME to 0.135
* Added WiiMote Sensor support
* Stereo support fixed
* Game list now shows up to 150 ROMs instead of just 15
* Changed USB/SD detection (Tries USB first, then falls back to SD)

### 0.3.1 - November 3, 2009

* Upgraded libfat to 1.0.6, hopefully this fixes the SD card corruption bug
* Added USB support (Start SDL MAME Wii from a USB drive to enable it)
* Fixed "Unexpected option gl_lib queried" error log
* Fixed Nunchuck control mapping
* Switched Buttons 1 and 2 around (by public demand)
* Fixed support for some games (including Donkey Kong and Frogger)
* Moved errors.txt and ui.bdf files into /mame/

### 0.3 - October 29, 2009

* Added support for many more ROMs
* Fatal errors are now logged in errors.txt
* More default control changes

### 0.2 - October 27, 2009

* Fixed rom selection bug
* Changes to the layout of the configuration files to make it more like other Wii homebrew

## AI Usage

Since my programming skills are still basic, and because of the current criticism, complains and other stuff related to vibecoding and AI, I have to be clear about how I use artifficial intelligence (AI) to make possible this unofficial continuation project.
For this project, i've been mostly using **Claude** in its model **Sonnet 5.5/5.6** in **Medium** thinking, and in a few parts i'm using **OpenAI**'s (aka **ChatGPT**) **Codex**.
Please note that all the tests made in the code generated by these AIs are entirely done by humans, mostly on [Dolphin Emulator](https://dolphin-emu.org/), to ensure we don't have too many issues when using AI-generated code.

## Original description:

This is a port of MAME for the Wii.

Unlike the previous SDL MAME for the Wii, this is not based on Wii Linux.

Please note that although many games work well with the emulator, others may not work at all.

Please read the [original ToadKing's MAME Wii README](https://github.com/saulfabregwiivc/MAME-Wii/blob/MAME-Wii-sfg-MOD/original_MAMEWii_README.txt) for details.

## Credits

* [MAME Team](https://www.mamedev.org/), for their original project [MAME - Multiple Arcade Machine Emulator](https://github.com/mamedev/mame).
* [Toad King](https://code.google.com/archive/p/sdl-mame-wii/), for the original [MAME Wii](https://wiibrew.org/wiki/MAME_Wii) (formerly known as SDL MAME Wii) port.
* the developers behind the SDL port of MAME called [SDL MAME](https://web.archive.org/web/20240311014208/https://rbelmont.mameworld.info/?page_id=163).
* [nebiun](https://github.com/nebiun), for his fork [MAME4Wii (1.35.x)](https://github.com/nebiun/MAME4Wii_1.35.x) based on MAME 0.135.
* me ([saulfabreg Wii VC](https://github.com/saulfabregwiivc)), for this unofficial continuation.
