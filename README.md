# Tower Defence Game

This is a simple Tower Defence game written in C using the [raylib](https://www.raylib.com/) library. The game features a grid-based map, multiple enemy types, and various tower options.

## Features
- Grid-based tower defence gameplay
- Multiple enemy types (yellow, orange, red, boss)
- Several tower types with unique graphics
- Wave system with increasing difficulty
- Simple UI and controls

## Folder Structure
- `main.c` - Main source code for the game
- `build.bat` - Windows batch script to build the game using GCC and raylib
- `asset/`
  - `enemy/` - Enemy sprites (PNG images for different enemy types)
  - `tile/` - Tower and tile sprites
  - `map/` - Map tile images

## Requirements
- [raylib](https://www.raylib.com/) (C library for graphics)
- GCC (MinGW or w64devkit recommended for Windows)

## How to Build
1. Install [raylib](https://www.raylib.com/) and GCC (w64devkit recommended)
2. Make sure the paths in `build.bat` match your raylib installation
3. Run `build.bat` to compile the game
4. If successful, run `game.exe` to play

## Controls
- Use your mouse to place towers and interact with the UI
- Defend your base from waves of enemies!

## Credits
- Developed using [raylib](https://www.raylib.com/)
- All sprites and assets in the `asset/` folder are made by myself.

---
Enjoy defending your tower!
