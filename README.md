# Tetris — C Edition

A native Windows Tetris game written entirely in C with a no-dependency Win32/GDI frontend.

## Build

In PowerShell with MinGW installed:

```powershell
gcc -std=c11 -O2 -Wall -Wextra -mwindows -o tetris.exe main.c -lgdi32 -luser32
.\tetris.exe
```

## Controls

| Key | Action |
| --- | --- |
| Left / Right | Move |
| Up / X / Z | Rotate clockwise / clockwise / counter-clockwise |
| Down | Soft drop |
| Space | Hard drop |
| C | Hold piece |
| P | Pause |
| R | Restart |

Gameplay includes a seven-bag randomizer, ghost piece, hold queue, wall kicks, line clears, level speed-up, combos, and classic scoring.
