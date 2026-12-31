# Quake II for the Sensus

[Yamagi Quake II](https://github.com/yquake2/yquake2) on the Volvo Sensus head unit (IHU, Windows Embedded Compact 7 with Qt 5.1), with touch controls or an Xbox pad. For a parked car.

**0.1.1-beta. No car has run it yet:** it was tried on a PC only, in a simulator and in an emulation of the head unit. Whether a unit is fast enough, or takes the app's graphics set-up at all, is not known.

> [!CAUTION]
> Unofficial software can damage the head unit; you use this at your own risk. Do not use it while driving.

| With an Xbox pad | With touch | Is the car parked? |
|---|---|---|
| ![Quake II fills the app area](images/game-pad.png) | ![The game above, a stick and buttons below it](images/game-touch.png) | ![The page asks whether the car is parked](images/parked.png) |

The pictures are from the unit's own system in an emulator on a PC, with id Software's free demo; the frame rate in one of them is the PC's, not a unit's.

## The game data is yours to bring

**The app has no game data and does nothing without it.** It needs `pak0.pak`, from

- your own copy of Quake II (the folder `baseq2`), or
- id Software's free demo: [where to find it and which file to take](https://github.com/yquake2/yquake2/blob/master/doc/020_installation.md).

Put it on a FAT32 USB stick as `baseq2/pak0.pak`. The stick has to stay in while you play. Only the demo's data has been tried.

## Playing

- Open the app, put in the stick and tap for the full screen. The first load may take a while.
- **It plays only in full screen and only while the car is parked.** If the unit says that the car drives, the game stops, gives the sound back, and goes on only after you tap **Go on**.
  A unit that has not moved since its start says nothing about it; the app then asks you.
- **Touch**: the picture is above, a stick and buttons below.
- **An Xbox pad** needs the app [Gamepad](https://github.com/AYastrebov/sensus-gamepad), which has the driver and is an alpha. With a pad the picture fills the whole app area.

| Pad | In the game |
|---|---|
| Left stick, right stick | walk, look |
| RT; LT or A | shoot; jump |
| B; X | duck; use the selected item |
| Y or RB; LB | next weapon; inventory |
| Menu | menu: A selects, B goes back |

No music, no rumble and no typing yet. The log `Quake2`, on the unit and on the stick, has the frame rate each five seconds: please send it with a report.

## Install

With [Homebrew](https://github.com/aaayd/SPAppstore) on the unit: **Repositories**, **Add repository**, type `AYastrebov/sensus-apps`, **Add**, then the **Branch** button under it and `beta`. Then **Apps**, **Quake II**, **Install**, while parked.
The package of each version is also on the [releases](../../releases) page, as the zip that Homebrew takes. [What changed in each version](CHANGELOG.md).

## Building

Linux with clang, lld, llvm, make and uv.

    git clone --recursive https://github.com/AYastrebov/sensus-quake2
    make test          builds, then runs it in the simulator: every line must say PASS
    make run           by hand in the simulator
    make dist          dist/: the package as a zip

The build, the view program and the simulator are [sensus-kit](https://github.com/AYastrebov/sensus-kit), pinned in `kit/`.

## Licences

GPL-2.0-or-later, [LICENSE](LICENSE), because of the engine. Other people's parts: [THIRD-PARTY.md](THIRD-PARTY.md). The game data is under id Software's own terms and is not here. Quake II is a trademark of id Software, which has nothing to do with this app. The game's graphics in the pictures belong to id Software and are not included in the app.
