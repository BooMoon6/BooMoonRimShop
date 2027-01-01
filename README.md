# BooMoonRimShop

BooMoonRimShop is a wheel customization add-on for **Maze Speedworks**. It adds four options to **Performance → Wheels & Tyres** for cars supported by the Maze Speedworks workshop. All four use the side-view camera from Weight Reduction.

| Option | What it does |
| --- | --- |
| **Rear Rims** | Choose from 563 rear rim styles and keep the front rim style. |
| **All Rims** | Browse 586 main rim styles. For 490 styles with a matching rear part, the selection applies to both axles. The other styles follow the game's standard fitment behavior. |
| **Front Rim Size** | Choose a front rim size from 7 to 27 while keeping the tyre's outer diameter. |
| **Rear Rim Size** | Choose a rear rim size from 7 to 27 while keeping the tyre's outer diameter. |

The size numbers are 21 selection steps that correspond to rim scales from 0.50× to 0.90×. Some catalogue entries use generic names.

## Requirements

- **Maze Speedworks 1.5.0**. This add-on uses its workshop pages and requires it to be installed and enabled.
- **VODKA-RDNA with ViceHook** and game build **1.0.2.1**. The ASI targets this game build.
- **VISE** for the included Luau localization script.

## Installation

1. Close the game.
2. If you previously installed this add-on as `zz_MazeRearRims.asi`, remove that version from `mods`.
3. Download the installable BooMoonRimShop ZIP from [Releases](../../releases) and extract it into the VODKA-RDNA folder, merging the included `mods` and `scripts` folders with the existing folders.
4. Launch the game, take a car to a supported workshop, and open **Performance → Wheels & Tyres**.

## Package contents

- `mods/BooMoonRimShop.asi` registers the workshop pages and rim catalogue.
- `scripts/boomoon_rim_shop_names.luau` localizes the menu titles, descriptions, and size labels in English, Brazilian Portuguese, Spanish, French, German, and Polish. By default, it follows the Maze Speedworks language.
- `THIRD-PARTY-NOTICES.txt` contains the notices for code adapted from Maze Speedworks, Engine n' Drivetrain Swaps, and the ViceHook SDK.

## Build from source

Use an x64 Windows LLVM-MinGW toolchain with C++20 support. Run this from the repository root:

```powershell
clang++ -std=c++20 -O2 -Wall -Wextra -Werror -shared -static -finput-charset=UTF-8 src/BooMoonRimShop.cpp -o BooMoonRimShop.asi
```

Put the resulting ASI in `mods` and copy the Luau script to `scripts` in the VODKA-RDNA installation.

## Credits

- **maze179** for Maze Speedworks and its workshop integration.
- **Tokochev23** for Engine n' Drivetrain Swaps, which informed the native workshop code.
- **Ethan Aldrich** for the ViceHook SDK.
- **Save Garage** for the rim catalogue references, matching part IDs, and axle-specific sizing data used during development.

See [Third-Party Notices](THIRD-PARTY-NOTICES.txt) for the applicable notices.
