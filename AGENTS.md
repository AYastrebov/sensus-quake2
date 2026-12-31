# Quake II

A tile app for Volvo Sensus head units (IHU): Windows CE 7 on ARM, Qt 5.1.0, 768x1024 portrait. PackageID `0x000000C2`: never change it.
**GPL-2.0-or-later: nothing of it goes into the kit, and never Slint beside it. Never commit or package game data** (`pak0.pak`, anything taken out of it). A few screenshots of the running game are allowed in `images/` (the maintainer's decision, 2026-12-31), always with the credit to id Software beside them; never in the package.
**Read `kit/AGENTS.md` first**: the kit (`kit/`, a pinned submodule of sensus-kit) has the view program, the build, the simulator, and the rules that keep a unit working. They hold here.

## Layout

- `qml/main.qml`: the page. `import QtQuick 2.0` and ES5 only. **`kit/docs/design.md` says how it has to look**: read it before a change.
- `icons/icon.svg`: our own drawing, and the package's icons made of it.
- `host/`: the unit's side, against OpenIHU's headers. `app.c`: when it may play (`turn`, `want`), where the data is, the frames; `car.c`: driving, restart; `sound.c`; `ihupad.*`: the pad, from sensus-gamepad; `page.def`: the page's signals.
- `engine/`: instead of SDL and the engine's `backends`, against musl's headers. `plat.h` is the only bridge to `host/`. `names.py` (`make names`) finds names that the engine, renderer and game share.
- `third_party/yquake2`, `third_party/musl`: copies, `ORIGIN.txt` has the commits. Every change to the engine is a file in `patches/`, already applied; the test `patches` checks it.
- `app.conf`: name, ID and version, for the manifest and the program.
- `tests/run.py`: the program in the simulator and the page in the PC's Qt, with `kit/sim/ihu_app.py`.
- `site/page.json`: the texts and pictures of the landing page, which `kit/tools/ihu-site.py` makes with `app.conf` and GitHub serves on each push to `main` (`.github/workflows/pages.yml`). `make site` makes it in `build/site`. Keep it true to the README: what it does, and what has run in a car.
- `kit/`: never edit it here. Change the kit in its own repository, then move the pin: `git -C kit fetch && git -C kit checkout <commit> && git add kit`.

## Build and test

```sh
git submodule update --init      # once per clone
make test                        # every line must say PASS; ONLY="page drives" for some; pictures in build/test
make test KIT=../sensus-kit      # against a kit that is being changed
make try DEMO=FOLDER             # build/try, with the pak0.pak of that folder: for trials on this computer only, never to be given away
```

The simulator has no OpenGL ES 3 context for a second program part, so the tests end where the game would begin.
A pass says nothing about a car: say "simulator only" of a version until somebody reports a run in a car, with the IHU version.

## Release

`kit/skills/sensus-kit/scripts/release.py` has the steps and checks them: version in `app.conf`, `CHANGELOG.md`, tests, a tag `v<VersionName>`, the package. Ask the maintainer before a tag is pushed or a package goes to the store.

## Learnt

- Qt's context says it is ES 2.0. The app makes one of its own, version 3, with the same config, makes it current on Qt's window surface inside `on_draw`, and gives Qt's back (`enter`, `leave`). No car has shown yet that a unit takes it.
- The unit's library takes plain `float` arguments in whole-number registers: `glClearColor`, `glUniform1f`, `glUniform4f`, `glPolygonOffset`, `glDepthRangef` need a wrapper. A missed one gives a wrong picture and no error.
- `AudioPriority = 0`, or the car refuses its music output. The output may come seconds late: `patches/sound-lock.patch`.
