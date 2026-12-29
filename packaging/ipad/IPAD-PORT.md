# Warcraft III: Legacy for iPadOS

A native iPad port of [Open Work Work](https://github.com/saschb2b/open-work-work),
the open-source Warcraft III engine reimplementation targeting Legacy 1.29.2.

This fork adds a complete iPad experience on top of the upstream engine:
a launcher, touch controls designed for RTS play, and performance work so
enhanced lighting and real-time shadows run at 60 FPS.

Unofficial fan project. Not affiliated with Blizzard Entertainment.
You must own Warcraft III and supply your own game files.

## Features

- Split-screen launcher: Reign of Chaos / The Frozen Throne, tap to select,
  tap again to launch
- In-launcher game file import (MPQ files, Maps and Movies folders, or the
  whole Legacy folder at once) with a status checklist
- Touch controls:
  - Tap a unit to select, drag to box-select
  - One-tap context orders: tap ground to move, an enemy to attack, a gold
    mine or trees to send workers, an unfinished building to help build
  - Hold still for attack-move, with a red ring indicator
  - Two-finger tap to deselect, two-finger drag to pan, pinch to zoom
  - Building placement by drag, second finger cancels
  - Control groups I-VI overlay: tap to select, double-tap to center,
    hold to assign; home button jumps to your main base, Tab cycles subgroups
- LAN multiplayer against desktop builds (internet play needs an
  EOS-enabled build)
- Render scale (50-100%) and sharpening, live in video options
- Enhanced lighting and real-time shadows tuned for iPad GPUs
- Music, settings persistence, Game Mode support

## Requirements

- iPad with iPadOS 16 or later (tested on A16 iPad, iPadOS 27)
- Warcraft III Legacy 1.29.2 game files from your own Battle.net install:
  `War3.mpq`, `War3Local.mpq`, `War3x.mpq`, `War3xLocal.mpq`,
  optionally `Deprecated.mpq`, plus the `Maps` and `Movies` folders
- A sideloading tool such as AltStore or SideStore to install the IPA

## Install

1. Download `Warcraft_III_Legacy_iPadOS_v.0.3.0.ipa` from Releases.
2. Install it with AltStore/SideStore (it is unsigned/ad-hoc signed and
   gets re-signed with your Apple ID).
3. Open the app, tap the gear in the launcher, and import your game files.
   You can select the whole `Warcraft III (Legacy)` folder at once.
4. Pick an edition and tap again to launch.

Getting the game files: in the Battle.net desktop app, open Warcraft III,
use the Game Version dropdown and install "Warcraft III - Legacy TFT 1.29".
The MPQ files are in the install folder. The Legacy client itself does not
need to run.

## Performance tips

- Render scale 75% gives 60 FPS with enhanced lighting and shadows on A16.
- 100% is native resolution and still playable, around 50 FPS in a full base.
- Undead blight terrain is heavier than other races.

## Build from source

```bash
make ipad-ipa   # unsigned IPA in build/ipad/
make ipad       # .app bundle
make ipad-deploy
```

No Xcode project: the build uses clang and the iPhoneOS SDK through
`packaging/ipad/build.mk`, SDL2 is fetched and built automatically.
Optional launcher artwork (`packaging/ipad/launcher/roc.jpg` and `tft.jpg`)
is picked up if present on the build machine and is never committed.

## Credits

- Open Work Work by saschb2b and contributors (MIT)
- iPad port, launcher and touch controls by Wahadinho
