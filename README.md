# a_d_mouse — CS2 turnbind

A small external Windows utility. While **A/D** or **Mouse1/Mouse2** are held, it turns the view left or right. It does not patch, inject into, or read the game's memory; it only generates mouse movement through Windows input APIs (`SendInput` / `mouse_event`).

The goal is to provide the turnbind functionality that existed in CS:GO / CS: Source (useful for completing surf maps) as a standalone external tool for CS2.

## Features

- Two independent turn sources:
  - **A/D** — uses its own `sens` value
  - **Mouse1 / Mouse2** — uses its own separate `mouse_sens` value
- Independent enable/disable controls; `F2` stops both sides at once
- Rotation speed in degrees per second, with no upper limit
- 500 Hz loop with fractional pixel accumulation for smooth movement
- Settings stored in `a_d_mouse.ini`; every change is saved immediately
- Three mouse injection methods: `sendinput`, `mouse_event`, `1px`

## Installation

Requirements: Windows 10/11 and MinGW-w64 (for example, install MSYS2 and the package `mingw-w64-x86_64-gcc`).

1. Clone the repository:
   ```powershell
   git clone https://github.com/ekinxdesign-dev/cs2-strafe-turnbind.git
   cd cs2-strafe-turnbind
   ```
2. Build the executable from PowerShell (add your MinGW `bin` folder to `PATH`; adjust the path if MSYS2 is installed elsewhere):
   ```powershell
   $env:PATH = 'C:\msys64\mingw64\bin;' + $env:PATH
   c++ -O2 -std=c++20 -static -o a_d_mouse.exe a_d_mouse.cpp -lwinmm
   ```
3. Keep `a_d_mouse.ini` next to `a_d_mouse.exe` and edit the values you want (see Configuration below).
4. Double-click `a_d_mouse.exe`. A console window opens showing the current status.
5. Start CS2, then press `F1` (or `Mouse3`/`E`) to enable the A/D side, or `R` to enable the Mouse1/Mouse2 side.

Windows SmartScreen may warn about an unsigned executable built locally; choose "More info → Run anyway" if you trust the source and built it yourself.

## Controls

| Key | Action |
| --- | --- |
| `F1` | Enable the A/D side |
| `F2` | **Stop both sides** |
| `Mouse3` (middle button) / `E` | Toggle the A/D side |
| `R` | Toggle the Mouse1/Mouse2 side |
| `F6` / `F7` | `mouse_sens` +1 / −1 degrees per second |
| `F9` | Cycle the injection method |
| `F11` | Type the A/D sensitivity in the console |
| `F12` | Type the Mouse1/2 sensitivity in the console |
| `F3` | Exit (settings are saved) |

## Configuration (`a_d_mouse.ini`)

The file is always read from the folder that contains the executable. If you edit it by hand, restart the program; changes made while it is running are written to disk automatically.

```ini
enabled=0        ; 1 = start with the A/D side enabled
sens=64.0        ; A/D rotation speed in degrees per second
mouse_sens=64.0  ; Mouse1/Mouse2 rotation speed in degrees per second
mouse_turn=1     ; 1 = Mouse1/Mouse2 turning enabled
inject=sendinput ; sendinput | mouse_event | 1px
```

**Sensitivity calibration:** CS2 uses `m_yaw` 0.022. With in-game sensitivity `1.0` at `800 DPI`, one mouse count is about 0.022°, so **17.6 degrees/second equals 1 inch/second of physical mouse movement**. `17.6` is the reference point; increase the value for faster rotation (for example, 64 is roughly 2900 px/s).

**Injection methods:**
- `sendinput` — one call per tick; most efficient and the default
- `mouse_event` — the older Windows API
- `1px` — sends one pixel at a time; smoother but generates many more input events

## Building

No prebuilt binary is included in this repository — build it yourself. The resulting `a_d_mouse.exe` is compiled statically and needs no extra DLLs. MinGW-w64 is required (MSYS2 package `mingw-w64-x86_64-gcc` works). Make sure the MinGW `bin` directory is on `PATH` (adjust the path below for your installation) and run from PowerShell:

```powershell
$env:PATH = 'C:\msys64\mingw64\bin;' + $env:PATH
c++ -O2 -std=c++20 -static -o a_d_mouse.exe a_d_mouse.cpp -lwinmm
```

## Anti-cheat software

The following is adapted from the disclaimer in [ws-cs2/cs2-turnbinds](https://github.com/ws-cs2/cs2-turnbinds), which this project is conceptually based on:

> The program does not patch or inject anything into the game.
>
> Apart from simulating mouse input, it does not really do anything suspicious.
>
> It is fair to say it is about as VAC-bannable as an AutoHotkey script.
>
> Anti-cheat software (FACEIT AC, etc.) can easily detect the simulation of mouse movement, and either prevent it or prevent the program from running completely. This is expected — do not actively try to use this program in unintended scenarios.
>
> There was a lot of evidence that simulating mouse input was not bannable in CS:GO, and t5mat's turnbind program was used for years. This program does not do anything fundamentally different, but CS2 is a different game, so there may still be a risk.

**We do not endorse or guarantee this tool against VAC or any other anti-cheat system.** Use it at your own risk and only for its intended turnbind / surf purpose.

## Credits

- [ws-cs2/cs2-turnbinds](https://github.com/ws-cs2/cs2-turnbinds) — reference implementation and anti-cheat disclaimer
- [t5mat/turnbinds](https://github.com/t5mat/turnbinds) — original CS:GO turnbind concept
