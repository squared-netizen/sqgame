# The player program, its screens and the game loop

Version 1. Status: accepted 2026-12-23 (Jesse, "Accept player program"),
including the parts marked ours; builds, crash logs and cartridge import
added the same day from his words. Design notes 16, 17, 18,
15 and 28; the plan's Sprint 4. Parts marked "ours" are our proposals.
Research: [../research/sprint4-tiles-rendering.md](../research/sprint4-tiles-rendering.md)
and [../research/sprint4-console-touch.md](../research/sprint4-console-touch.md).

What Sprint 4 builds: the program that runs a universe and a campaign on
Jesse's phone, from the title screen to a saved and reloaded game, on
squared's App and Stage.

## 0. Jesse's words

- "Mine and the goal is crazy efficientl, i am thinking 2gb ram max. but
  the code never lies." (question 4)
- "the pc and its reality bubble should NEVER wait on a background system"
  (2026-12-21)
- "Game play IS the simulation" (2026-12-21): the player character is
  never run by the mind.
- "The player needs a simple in-game debug console. Use libgdx's
  third-party console as inspiration." (Sprint 4 note; [commands.md](commands.md))
- The plan's Must: "The player. A separate program, built optimized
  (`-O3`, LTO), that runs a universe and campaign on the phone: title, new
  game, play, save, load."

## 1. Programs

| Build | Flags | Console | Use |
| --- | --- | --- | --- |
| Release | `-O3`, LTO | none: every line of debug code is compiled out (Jesse, 2026-12-23) | what players get |
| Debug | `-Og`, symbols, sanitizers on request | the console with every command ([commands.md](commands.md)) | Jesse's test builds on the phone, sqIDE's test play (Sprint 5) |

- One app, `sqgame`, written against `import squared;`: `squared_main`
  pushes the title screen and starts the model (ours, from squared's
  `docs/programmer/stage.md`).
- Android first (Jesse's phone, arm64), with a Linux desktop build of the
  same app for tests on the cloud machine (ours).
- The engine library is the package that Sprints 2 and 3 built; the app is
  a new `sq_app` in the sqgame cartridge (ours).

- **Release strips debug code** (Jesse, 2026-12-23): "A release build of
  the player strips out all the debug code." The console, its commands,
  the inspectors and decision traces exist only in the debug build (ours
  for the list).
- **Crash logs** (Jesse, same message): "Debug crash logs can be exported
  to shared storage from settings." Both builds keep a small crash log
  in the app's own storage, and Settings has **Export crash logs**, which
  writes them to a folder the player picks in shared storage (ours: the
  crash log itself is kept in release, as it is not debug tooling; the
  debug build's log is fuller).
- **Cartridges in shared storage** (Jesse, same message): "cartridges will
  need to start in shared storage and be imported / exported." Universes,
  campaigns and add-ons are `.sq` files the player puts in shared storage;
  **Import** copies one into the app's own storage, where the game reads
  it packaged, and **Export** writes one back out. Saves are cartridges
  too (save-format.md), so a save can be exported and imported the same
  way (ours). On Android both go through the system's file picker, never
  a storage permission (ours), using squared's file dialog
  (`sq.dialogs`).

## 2. Threads

| Thread | Holds | Never |
| --- | --- | --- |
| UI (squared's) | the Stage: screens, the HUD, the renderer, input | changes the model; waits on the model |
| Model (squared's `ModelRunner`) | sqgame's `Game`: the bubble, every actor, the clock | waits on the UI or on a background thread |
| Save packer | sqdrive packing the journal into the `.sq` ([save-format.md](save-format.md)) | blocks a turn |
| Background (dramas, later) | Sprint 9 | blocks a turn |

They talk only through squared's Telegraph: acts and commands go to the
model as telegrams; the model publishes the bubble view as a snapshot
([bubble-view.md](bubble-view.md)) and short news as telegrams. Neither
side ever waits (squared's rule for snapshots, and Jesse's).

## 2a. The Sprint 4 game

Jesse, 2026-12-23: "test compound. We will focus on the frontier fortress
town and specifically for the first test a small compound outside it."

- **Where:** a small compound outside the frontier fortress town, on the
  colony world. We read "the frontier fortress town" as the frontier fort
  in the test campaign and map-model.md (the shuttle runs from it to First
  Landing) (our reading).
- **What it holds:** the test compound that Sprints 2 and 3 build (a
  three-storey building with a two-level cellar), placed outside the
  town, with its doors, stairs and items, and one hostile creature (ours
  for the details).
- **What the player does:** walk, open doors, take stairs, pick up and
  wield items, fight the creature, save, quit to the title, and Continue
  to the same state.
- **Not in Sprint 4** (ours): the town itself (its land stays unmade, as
  map-model.md section 6 allows), its people, and new art; the art is
  placeholder ([tileset.md](tileset.md)).

## 3. Screens

A stack on squared's Stage, each a layout file (squared's
`docs/programmer/layouts.md`), so the screens are data a campaign can
restyle (ours):

| Screen | Holds | Leads to |
| --- | --- | --- |
| Title | Continue (the newest save), New game, Load, Cartridges, Settings, Quit | the rest |
| Cartridges | the imported universes, campaigns, add-ons and saves; Import and Export | back |
| New game | the installed universes and campaigns, each campaign under its universe; Start | play |
| Load | save slots, newest first: character, campaign, game date, real date | play |
| Play | the map canvas (a custom node) under the HUD ([hud.md](hud.md)) | pause menu, sheets, console |
| Pause menu | Resume, Save, Settings, Quit to title | title |
| Settings | the game's settings first, then squared's (Jesse, 2026-12-24: "when one goes to settings in the game it should go first to the apps settings"): bindings, animation speed, texture budget, autosave interval, Export crash logs; opened from play, Quit to title first, under Back ("There need to be a quit to title button in the in game settings") | back |

- **Character creation is not in Sprint 4** (ours): New game starts the
  campaign's own player character. Jesse's "Fallout 3 style" origin story
  (note 31) comes with the agent sprints.
- **Back** closes a pane, then goes back a screen; on Play it opens the
  pause menu, never leaves the game (ours).

## 4. The loop

The model has three states (note 16): **waiting for the player**,
**running actors**, **at the boundary**.

1. **Waiting for the player.** The player character has no act queued.
   The model publishes the view and sleeps until a telegram comes. No
   turns pass while it waits: the game is turn-based, so time stands
   still on the player's turn (CDDA's way).
2. **An act arrives** (from the HUD, a key or the console). The model runs
   it through the verb checks like any actor's (verbs.md). Refused: the
   reason goes back to the HUD, no points spent. Done: the queue goes on.
3. **Running actors.** Everyone else acts in queue order (play.cppm), the
   turn ends, the clock moves, and the model publishes the view with the
   turn's events. If the player character is in an activity (a long act, a
   walk along a route), the next turn runs straight away until the
   activity ends or is interrupted (section 5).
4. **At the boundary.** Autosave, a command from the console, and loading
   happen only here, between turns (note 15).

The model never waits for animations. The view plays the events as
decoration and skips ahead when new input comes ([bubble-view.md](bubble-view.md),
section 6).

## 5. Interruptions

An activity of the player character stops, and the model returns to
waiting, when (ours, from Shattered Pixel Dungeon, RuggRogue and CDDA):

- a hostile comes into the player character's sight that was not in sight
  when the activity started;
- the player character takes damage, other than a condition's own
  ticking (bleeding, hunger);
- a noise louder than the activity's own reaches it from out of sight;
- the route's next cell is blocked or its cost changed;
- the player taps anywhere, or opens the console or a sheet.

A walk along a route never steps onto stairs, a hazard the player
character knows of, or an item's cell to pick it up while a hostile is in
sight (ours, from Shattered Pixel Dungeon).

## 6. Saving and loading

- **Save** from the pause menu writes at the next boundary. The save is
  [save-format.md](save-format.md) version 1; Sprint 4 adds the entity
  byte stream (Sprint 3's `Store::write`) to the save's `entities/`
  entries, which Sprint 3 left for this sprint (decision 5).
- **Autosave** every 300 turns, five game minutes (ours; a setting), and
  whenever the app leaves the screen: squared calls the model's
  `background`, then `save` (squared's `stage.md`, "it may never come
  back").
- **Slots:** one per player character, named by the character and the
  campaign; a save over a slot replaces it (ours, CDDA's one world per
  game). Continue loads the newest.
- **Loading** checks the save's exact versions against the installed
  universe and campaign (save-format.md, section 6), rebuilds the bubble,
  and starts in "waiting for the player". A save that cannot load is
  named with its reason and kept, never deleted.
- **A swipe from the recent apps** or Android ending the process: the
  last autosave and sqdrive's journal are what come back (save-format.md:
  the journal survives a crash).

## 7. The app's life on Android

| Android | sqgame |
| --- | --- |
| leaving the screen | the model finishes its turn, saves, stops running activities |
| coming back | the view is published again; nothing ran meanwhile (turns only pass on the player's acts) |
| short of memory | drop tileset pages not on screen ([tileset.md](tileset.md)) and stored chunks outside the bubble |
| the GL context lost | squared's texture recovery reloads pages from the cartridge |

## 8. Frames

- **Draw only when something changed** (ours, from libGDX's non-continuous
  rendering, Hauberk and Android's power guide): a new snapshot, input, a
  tween or effect playing, or an animated sprite on screen. Idle, the app
  draws nothing.
- **At most 60 frames a second**, 30 as a battery setting (ours).
- The renderer is the one place floating point is used (positions on
  screen while tweening); the model stays integer (the plan's rule).

## 9. Measured and recorded

Each recorded in the plan, on Jesse's phone, player and debug builds:

- resident RAM and GL texture memory, at the title and after 10 minutes of
  play;
- frame time, median and 95th percentile, walking and in a fight;
- a turn's time with the test colony's 200 beings (Sprint 3 measured
  about 30 ms on the cloud machine);
- time to start, to load a save and to save;
- the app's install size.

## 10. Tests

Automated, on the desktop build:

- The compound outside the frontier fort loads from the test campaign
  and its creature is hostile to the player character.
- Title, new game, ten acts, save, quit to title, Continue: the world,
  the clock and every entity are the same as when saved.
- The model never waits: with the UI thread stopped, the model still ends
  its turns and publishes.
- An activity stops for each interruption in section 5.
- Background then foreground: a save is written and no turn passed.
- A save from an older campaign version is refused with its reason.
- A release build contains no console or debug command (its symbols are
  checked after linking).
- A cartridge imported from shared storage, then exported, is byte for
  byte the same file.
- Export crash logs writes the newest crash log where the player picked.

On the phone, a manual list (note 18): every screen reached and left with
one hand; the game from title to a reloaded save with one hand; the
measurements in section 9.

## 11. End goal and extension options

- **Needed:** the player program on the phone, title to a reloaded game,
  within 2 GB, measured.
- **Extension:** character creation (the origin story, note 31); cloud or
  file export of saves; a desktop window build for players; campaigns
  restyling every screen through their layout files; a monitor process for
  crashes (squared's `CONSOLE=monitor`).

## 12. Versions

Version 1. A change to the screens or the loop that a campaign's layouts
or saves depend on raises it.
