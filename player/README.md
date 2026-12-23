# The sqgame player

The program that runs a universe and a campaign on the phone: title, new
game, play, save, load ([../docs/specs/player-app.md](../docs/specs/player-app.md)).
A workspace of squared's Android template (`template.android.cpp` 0.11.0),
built with sqmake against the SDK's squared; the engine comes from this
repository (`../cartridge/tree`, through `sq/build/package_sqgame.lua`).

## Build and install

In Termux, in this folder:

```sh
sqmake dev-tiles         # once: fetch and make the CDDA dev tiles (CC
                         # BY-SA, never committed; needs git and lua5.4)
sqmake --debug install   # the debug build on the phone: the Console with
                         # sqgame's commands (three fingers open it), the
                         # dev tiles if made (glyphs if not), debuggable
sqmake cartridges        # the test universe and campaign, packed into
                         # build/cartridges/ for shared storage
sqmake                   # the release build: -O3, no console, no debug
                         # code, no dev art
sqmake check-release     # after `sqmake`: no debug command in its symbols
sqmake console           # a debug build's Console here in Termux
```

A release build refuses to build while the debug build's copy of the dev
art is in `sq_app/assets/dev/` (CC BY-SA, never shipped): `rm -r
sq_app/assets/dev` first.

## Playing the test game

1. `sqmake cartridges`, then copy them to shared storage:
   `cp build/cartridges/*.sq ~/storage/downloads/`.
2. In the app: **Cartridges**, **Import...**, pick each `.sq` (the universe
   first). They are copied into the app's own storage.
3. **New game**, tap *First Landing*: the test compound outside the
   frontier fort.
4. The pad (bottom left) walks; its centre waits a turn, held it rests.
   The three keys (bottom right) tap or swipe in eight directions; hold
   one to see its nine actions. Tap a cell to look at it, tap it again to
   walk there. Back opens the pause menu: Save, Settings, Quit to title.
5. **Continue** on the title loads the newest save.

## Where things are

| File | Holds |
| --- | --- |
| `sq_app/src/main.cpp` | `squared_main`, and the Console's commands in a debug build |
| `sq_app/src/library.cppm` | the cartridges and saves in the app's storage: import, export, slots |
| `sq_app/src/model.cppm` | the game on the model thread: telegrams in, snapshots out |
| `sq_app/src/ui.cppm` | the screens, the play view (map and HUD), Settings |
| `sq_android/entry.cpp` | the template's platform side; it hands the Console to sqgame |
| `../test/player_test.cpp` | the app driven on the desktop, as a finger would |

The decisions made while building it are in
[../docs/plans/sprint4-decisions.md](../docs/plans/sprint4-decisions.md).
`sq/build/template.lua` says every setting of `build.lua`; `docs/app.md` is
the template's own guide.
