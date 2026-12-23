# Research: in-game debug console and one-handed touch controls

Read on 2026-12-23 for sqgame's HUD and console spec. Where I give a source, I read it that day. Lines marked **[general knowledge]** were not checked against a source in this pass.

Sources read as code were cloned shallowly from GitHub. Nothing was built or run.
- StrongJoshua/libgdx-inGameConsole, master. Last commit 2021-09-17 (PR #59, GWT ClassReflection).
- Julow/Unexpected-Keyboard, master. Last commit 2026-12-19 (95a6f59).
- tribixbite/CleverKeys, master. Last commit 2026-12-23.
- a1studmuffin/Cataclysm-DDA-Android. Last commit 2018-10-15.
- CleverRaven/Cataclysm-DDA `src/options.cpp`, master.
- 00-Evan/shattered-pixel-dungeon: `Hero.java`, `Toolbar.java` and `CellSelector.java` from master.
- AOSP `ViewConfiguration.java`, main.

---

## 1. StrongJoshua libgdx-inGameConsole

Source: https://github.com/StrongJoshua/libgdx-inGameConsole (README and `src/com/strongjoshua/console/*.java`, about 2,000 lines). Issues come from https://api.github.com/repos/StrongJoshua/libgdx-inGameConsole/issues (#35 to #60). The issues page itself is closed to robots, so older issues were not read.

### Shape

- **`Console` interface.** One interface has two implementations.
  - `GUIConsole` is a scene2d `Window` with a log `ScrollPane`, a `TextField` and an optional Submit button.
  - `HeadlessConsole` extends `AbstractConsole` with every display method a no-op. Its constructor only sets `logToSystem = true`, so logs go to stdout and stderr.
  - The game code always talks to `Console`, so the same commands run on a server or in tests. This is the most reusable idea for sqgame's headless core.
- **Interface methods.**
  - Logging: `log(String)`, `log(String, LogLevel)`, `log(Throwable[, LogLevel])`, `printLogToFile(path)` and `setMaxEntries(n)` (default `UNLIMITED_ENTRIES = -1`), plus `clear()`.
  - Execution: `execCommand(String)`, `setCommandExecutor(CommandExecutor)`, `printCommands()` and `printHelp(cmd)`.
  - Hidden commands: `setDisabled`, `setExecuteHiddenCommands` (default true) and `setDisplayHiddenCommands` (default false).
  - Errors: `setConsoleStackTrace` prints the stack trace into the console.
  - Visibility: `isVisible/setVisible`, `select/deselect` (focus), and `get/setDisplayKeyID` for the toggle key.
  - Input: `hitsConsole(x, y)` lets the game skip input that lands on the console, and `getInputProcessor/resetInputProcessing` cover the rest.
  - Display: `setSize`, `setSizePercent` (0 to 100 % of the stage), `setPosition`, `setPositionPercent`, `setTitle`, hover and no-hover alpha and colour, `enableSubmitButton`, `setSubmitText` and `getWindow()`.
- **Commands by reflection.**
  - You subclass `CommandExecutor` and add public methods, and each public method is a command.
  - `execCommand` splits the line on single spaces, so there is no quoting and a String argument can't contain spaces.
  - It matches the method name case-insensitively and filters by `@HiddenCommand`. It then tries each overload whose parameter count equals the argument count and parses each argument by its parameter type: String, boolean, byte, short, int, long, float or double, boxed or primitive.
  - A parse failure moves silently on to the next overload. If none fits, the user sees only "Bad parameters. Check your code."
  - The class docs set two rules: arguments must be primitives or String, and no two methods may share a name and a parameter count.
- **Docs.**
  - `@ConsoleDoc(description, paramDescriptions[])` feeds `help <cmd>`.
  - `help` with no argument lists `name : Type, Type` for every visible method, walking the superclass chain.
  - `@HiddenCommand` hides a method from listing and completion, and can also block its execution.
- **Built-in commands** (final, in the base class): `help`, `help(String)`, `printLog(path)`, `exitApp` and `logView` (gives keyboard focus back to the game).
- **Completion.**
  - `CommandCompleter` gathers the public method names that start with the typed prefix, case-insensitively.
  - Tab cycles through them, and then back to the original prefix.
  - It completes command names only. Arguments are not completed, and it reads only the executor class and its direct superclass.
- **History.**
  - `CommandHistory` keeps an `Array<String>` with the newest command first and skips an entry identical to the last one. There is no cap in this code.
  - Up moves to older entries and wraps around. Down moves to newer ones and clears the field past the newest.
  - After Enter, Up recalls the same command again (issue #43 and PR #44, 2018-07).
- **Log levels.** `LogLevel` is a colour plus a prefix:
  - `DEFAULT`: white, no prefix
  - `ERROR`: red, "Error: "
  - `SUCCESS`: green, "Success! "
  - `COMMAND`: white, "> " (the echoed input)

  There is no level filtering. Levels only colour the lines. Clicking a log line opens a small context menu (`ConsoleContext`) with "Copy".
- **Toggle key.**
  - The default is apostrophe (`Keys.APOSTROPHE`). Enter can't be used as the toggle key.
  - A `FieldListener` removes the toggle character if it was typed into the field.
  - The console can use its own `InputMultiplexer` (constructor flag `useMultiplexer`) or let the game route input to it.
- **Skins.** The constructor takes a `Skin` and optional custom Window, Table, TextField, TextButton, ScrollPane and Label classes (for VisUI). The skin must contain "default-font".

### What is good

- The executor is just a class. Adding a command is one method, and help text is an annotation.
- The headless and GUI versions share one interface.
- Overloads are chosen by argument count and type.
- Commands can be hidden from listing but still executable, which suits cheats.
- The log can be printed to a file.

### What users complain about (issues read)

- **No programmatic registration.** #55 (2020-08, open) asks for `addCommandExecutor` so several executors can be combined. #51 (2020-02) asks how to reuse one console across screens. There is only one executor, and it has to be a subclass.
- **Help is not customisable.** #49 (2019-07, open).
- **Poor error messages.** A failing command used to say only "Bad parameters" or "Unknown Error". PR #50 (2019-10, open) surfaces the real exception.
- **No open/close hooks to pause the game.** #56 and PR #57 (2020-09, open).
- **Logging is not thread-safe.** #60 (2022-11): "Crash because of fast logging", random exceptions when `log()` is called quickly or from other threads. #38 (2018-06): IndexOutOfBounds when many messages are logged.
- **Resize and viewport.** #58 (2021-02, open) says the stage is private, so the viewport can't follow a window resize. #45 (2018-09) says it looks wrong after maximising.
- **Version drift.** #46 (2019-01) is a crash with libGDX 1.9.9. #52 (2020-04) asks for GWT support, fixed by #59 in 2021. #54 (2020-05) is an upgrade PR still open.
- Smaller requests: a title setter (#35), a window getter (#39, #41) and a Stage constructor (#42).
- The project looks dormant since 2021, with several PRs left open.

**Implications for sqgame** (my reading, not from the source):
- Use a command registry rather than reflection, since C++ has none.
- Allow several registrars per subsystem.
- Quote-aware argument parsing.
- Integer-only argument types fit the "all values integers" rule.
- A thread-safe log queue that background threads can push into.
- Argument completion.
- A hook on open and close.
- Explicit error text that names the expected signature.

---

## 2. Unexpected Keyboard and CleverKeys swipe detection

### Unexpected Keyboard (Julow)

Source: https://github.com/Julow/Unexpected-Keyboard (`srcs/juloo.keyboard2/Pointers.java`, `Gesture.java`, `Config.java`, `res/xml/settings.xml`, `res/values/prefs_values.xml`, `doc/Custom-layouts.md`).

- **Distance threshold.**
  - Movement is measured as **Manhattan distance** `|dx| + |dy|` from the touch-down point (`Pointers.onTouchMove`).
  - A swipe starts once that distance reaches `swipe_dist_px`. Below it, the pointer counts as still on the centre (a tap).
  - `swipe_dist_px = swipe_dist / 25 * swipe_scaling`, where `swipe_scaling = min(screenW, screenH) / 10 * dpi_ratio` and `dpi_ratio = max(xdpi, ydpi) / min(xdpi, ydpi)`.
  - The code comments say the baseline is about one key width in portrait, since most layouts have 10 columns, and that the setting's "unnamed scale" has its baseline around 25.
  - The setting `swipe_dist` offers 5, 7.5, **15 (default)**, 25 and 35. The default is therefore about 0.6 of a key width, which is about 6 % of the screen's short side.
- **Angle sectors.**
  - `a = atan2(dy, dx) + π`, then `direction = ((int)(a * 8 / π) + 12) % 16`. This gives **16 sectors of 22.5°**, numbered clockwise from the top.
  - `DIRECTION_TO_INDEX = {7,2,2,6,6,4,4,8,8,3,3,5,5,1,1,7}` folds them into **8 compass slots of 45°**, each centred on its compass point (N = sectors 15 and 0).
  - If the slot in that direction is empty, `getNearestKeyAtDirection` scans ±1, ±2 and ±3 sectors ("scanning 43% of the circle's area") for the nearest defined binding. A sparse key still catches sloppy swipes.
  - Sliders are only taken within ±1 sector, which is 18 % of the circle.
- **Gestures beyond a straight swipe** (`Gesture.java` state machine):
  - **Swipe**: the finger leaves the centre and is released.
  - **Roundtrip**: the finger swipes out and comes back inside the centre threshold.
  - **Circle** and **Anticircle**: after the first swipe, the direction changes by at least `circle_sensitivity` sectors in one rotation. The setting offers 2 (default, 45°), 3, 4 and 12. Reversing the rotation cancels the gesture (`Cancelled`).
  - `ROTATION_THRESHOLD = 2` is also defined in the code.
  - Circle and roundtrip results come from the Shift and Fn modmaps. `anticircle` can be bound per key in XML.
  - In theory a key can therefore carry tap + 8 swipes + roundtrip + circle + anticircle.
- **Timing.**
  - `longpress_timeout` defaults to 600 ms (range 50 to 2000).
  - `longpress_interval` (key repeat) defaults to 65 ms (range 5 to 100).
  - Holding a swipe repeats on keys that support repeat.
  - There is no tap-duration limit: a tap is decided by distance, not time.
- **Bindings.**
  - Layouts are XML: `<keyboard><row><key c="a" n="…" ne="…" e="…" se="…" s="…" sw="…" w="…" nw="…" anticircle="…"/></row></keyboard>`.
  - An older numbering also works: `key0` is the centre and `key1` to `key8` are, in order, nw, ne, sw, se, w, e, n, s.
  - Values are built-in key names (for example `copy`, `esc` and arrows) or literal text.
  - `<modmap>` remaps keys under Shift, Fn or Ctrl.
  - A web layout editor is linked from the doc.

### CleverKeys (tribixbite)

Sources: F-Droid page https://f-droid.org/en/packages/tribixbite.cleverkeys (v1.5.0, added 2026-07-18) and https://github.com/tribixbite/CleverKeys (`Pointers.kt`, `Config.kt`, README).

- The README describes CleverKeys as "began as a fork of Unexpected Keyboard", and F-Droid calls it a "complete Kotlin rewrite". It adds on-device neural swipe typing and "208 short-swipe actions" (26 letter keys × 8 directions), assignable per key and exported as JSON profiles. Layouts are still XML, with "8 sublabels" per key.
- It uses the **same angle maths**: `((atan2(dy, dx) + π) * 8 / π + 12) % 16` and the same `DIRECTION_TO_INDEX`.
- **Thresholds are relative to the key, not the screen:**
  - `SHORT_GESTURE_MIN_DISTANCE` = **28 %** of the key diagonal (range 10 to 60).
  - `SHORT_GESTURE_MAX_DISTANCE` = **140 %** of the key diagonal (range 50 to 140). Longer movement becomes word swipe typing.
  - `TAP_DURATION_THRESHOLD` = **150 ms** (range 50 to 500), the longest press that still counts as a tap.
  - `LONGPRESS_TIMEOUT` = 600 ms (range 200 to 1000).
  - `LONGPRESS_INTERVAL` = 25 ms.
  - The legacy `SWIPE_DIST` is "23".
- Distance here is Euclidean, `sqrt(dx² + dy²)`, compared with the min threshold.

**Ambiguity to raise with the designer:** "CleverKeys-style keys" could mean the 9-action key (tap + 8 swipes, as in both keyboards) or CleverKeys specifically. The upstream gesture set also has roundtrip and circle, which would give up to 12 actions per key. The 27-binding figure assumes 9.

---

## 3. One-handed and touch controls in mobile roguelikes

### Shattered Pixel Dungeon (SPD)

Sources: https://github.com/00-Evan/shattered-pixel-dungeon (`Hero.java`, `Toolbar.java`, `CellSelector.java`), https://shatteredpixel.com/blog/shattered-pixel-dungeon-v031.html (undated v0.3.1 changelog) and the developer's comment of 2023-01-11 at https://reddit.birdcat.cafe/r/PixelDungeon/comments/109a2hw/shattered_pixel_dungeon_in_2023/j3xc5ig/.

- **Tap to move and act.**
  - Tapping a cell runs `handle(cell)`, which picks an action: move, attack, pick up, open a chest, unlock, take stairs, or mine.
  - Tapping an enemy attacks it with **no confirmation**.
- **Danger stops tap-to-walk.**
  - `checkVisibleMobs()` runs on every observation. Any enemy that is newly visible triggers `interrupt()`, which clears `curAction` (the path) and `resting`.
  - Damage also interrupts, except mild damage over time (hunger, viscosity).
  - Serious damage always interrupts.
  - `resume()` restores `lastAction` and sets `damageInterrupt = false`, so the player can "continue moving" through chip damage.
- **Context safety.**
  - Walking onto an item doesn't auto-pick it up while enemies are visible, unless you tap your own cell.
  - Walking onto stairs doesn't take them while enemies are visible.
  - Jumping into a chasm asks for confirmation (`Chasm.jumpConfirmed`).
  - The developer (2023-01-11) declined a confirmation for stepping on visible traps. Chasms get one because "mistapping them is easy on some floor types". A player in the same thread said most of their trap steps are "accidental misclicks".
- **Toolbar.**
  - **Wait**: tap waits one turn, long press rests until disturbed.
  - **Search/Examine**: one tap starts an examine prompt for a cell. A second tap or a long press searches. Merging these two buttons drew "the most complaints in user testing" (v0.3.1 blog).
  - **Inventory**: on long press, radial menus for bags and items.
  - **Quickslots**: up to 6 with a swapper that shows 3 at a time on narrow screens. They auto-aim at the nearest enemy (`QuickSlotButton.autoAim`). The v0.3.1 limit was 4.
  - Toolbar modes are `SPLIT` (portrait default), `GROUP` (landscape default) and `CENTER`. `flipToolbar` mirrors it for left-handers.
- **Map gestures.**
  - Dragging scrolls the map once the finger moves more than **half a tile** (`dragThreshold = defaultZoom * TILE / 2`), so a short drift is still a tap.
  - Pinch zooms in 0.1 steps and snaps to whole zoom levels.

**Pixel Dungeon** (the original that SPD forks). **[general knowledge]** It has the same tap-to-move model and interrupt-on-sight. The potion warning SPD's developer mentions comes from it.

### Cataclysm: DDA on Android

Sources:
- In-game welcome text in `src/game.cpp` of https://github.com/a1studmuffin/Cataclysm-DDA-Android (2018)
- Android options in that port's `src/options.cpp`; the same options and defaults are still in CleverRaven master's `src/options.cpp`, with 57 `ANDROID_` references
- Discourse threads https://discourse.cataclysmdda.org/t/cataclysm-dda-android-port-controls/7884 (Nov 2014) and https://discourse.cataclysmdda.org/t/mobile-controls/28911 (Jul 2023)
- Reddit guide https://red.127.pp.ua/r/cataclysmdda/comments/ppwq9f/ (2021-09-17)
- Reddit post https://red.127.pp.ua/r/cataclysmdda/comments/1k9wis2/ (2025-04-28)

- **Gestures** (welcome text):
  - Swipe: move in a direction. Holding after the swipe gives a virtual joystick.
  - Tap: confirm in menus, or wait one turn in game (hold to wait several turns).
  - Double-tap: cancel or go back.
  - Pinch: zoom.
  - Back button: toggle the virtual keyboard (hold to toggle shortcuts).
  - Two-finger tap and swipes are bindable. Defaults: tap `i`, swipe up `K`, down `J`, left `L`, right `H`. The in-game tap key defaults to `.`.
- **Swipe direction maths** (`sdltiles.cpp`):
  - Movement counts only past the dead zone. The axis ratio then sets the direction: `|dy| < 0.5·|dx|` is horizontal and `|dy| < 2·|dx|` is diagonal.
  - Cardinal sectors are therefore about 53° and diagonal sectors about 37° (tan⁻¹ 0.5 = 26.6°). The pad favours cardinals.
- **Virtual joystick defaults** (all in options):

  | Option | Default | Range |
  |---|---|---|
  | Dead zone | 3 % of the longest screen edge | 1 to 20 % |
  | Full deflection ("joystick size") | +10 % of the longest edge | 5 to 50 % |
  | Repeat at centre | 500 ms | |
  | Repeat at full deflection | 100 ms | |
  | Curve exponent between the two | 0.75 | |
  | Initial hold delay before joystick and repeat | 300 ms | 150 to 1000 |
  | Joystick opacity | 20 % | |

  The joystick "follows finger" past its range. The initial hold delay also sets tap, double-tap and flick detection.
- **Quick shortcuts bar.**
  - It runs along the bottom, on the left by default (left or right), up to 100 % of the width, and overlaps the map by default.
  - Contextual shortcuts are added automatically: examine, close, butcher, stairs, vehicle control, pickup, safe-mode toggle and sleep.
  - Keys typed in a screen are added to that screen's shortcuts. Flicking a shortcut up removes it, and holding it shows its help.
  - There is a separate set for no-auto-pickup zones ("home base actions separate from exploring"). The default set is "?mi".
- **What players say.**
  - 2014 design thread: "There are far too many keys in Cata"; one poster feared they "accidentally took a step into the wrong direction" with a d-pad; another said the UI "without something like this is absolutely terrible on a phone".
  - 2021 guide:
    - vi-keys are "quite useless on Android".
    - Shortcuts should not overlap the map.
    - Hacker's Keyboard is needed for symbols.
    - Swiping to summon the keyboard can make the character move unintentionally.
    - Flicking up to remove a shortcut sometimes sends people to the home screen.
    - Several want portrait: "easier than playing it landscape since the keyboard didn't obscure the game".
  - 2023: one user could not get touch to work at all and was told to buy a Bluetooth keyboard and numpad.
  - 2025: menu redesigns broke the shortcut bar on some screens ("3 times harder"), with workarounds through `?` key rebinding.

  Overall, players report the port as functional but keyboard-dependent and fragile.

### Pathos: NetHack Codex

Sources: https://roguebasin.com/index.php/Pathos:_NetHack_Codex (undated) and TouchArcade thread page 2, https://toucharcade.com/community/threads/pathos-nethack-codex-by-callan-hodgskin.276688/page-2 (posts undated).

- RogueBasin calls it "touch-first" and says it is designed for both landscape and portrait.
- A TouchArcade reviewer praised its "brilliant touch for intelligently organizing all these options" and asked for swipe movement and a run versus walk choice.
- I found no detail on its button layout in what I read.

### Other notes

- **r/roguelikedev, "Working on a new mobile roguelike!" (2025, read via mirror)**: https://redlib.ssps.io/r/roguelikedev/comments/1lg3vab/working_on_a_new_mobile_roguelike/mytwug6/. A commenter wants it "playable with 1 hand" and more forgiving of misclicks than PC.
- **RuggRogue's auto-run guide**: https://tung.github.io/ruggrogue/source-code-guide/auto-run.html. Running stops on:
  - any key
  - a foe in view
  - stepping onto or next to an item or the stairs
  - hunger changes
  - a corridor that opens up or ends
  - a step limit (a fail-safe)
- **Brogue** **[general knowledge]**: travel and auto-explore stop when a monster comes into view or something new is noticed, the same pattern as SPD.
- **Lemmy and feddit threads** that search returned for SPD mobile controls were behind bot walls and were not read.

### Recurring themes

- **Thumbs cover the map.** CDDA players turn off shortcut overlap and prefer portrait so the keyboard doesn't cover the view.
- **Mis-taps** on hazards (SPD traps and chasms) and stray direction swipes (CDDA).
- **Deep menus and keyboard reliance** (CDDA).
- **Toolbar placement** (SPD offers flip and mode options).

---

## 4. Virtual d-pads, dead zones and repeat timing

- **Apple HIG, "Game controls"** (change log 2025-06-09): https://developer.apple.com/design/human-interface-guidelines/game-controls
  - Frequent controls at least **44×44 pt**, menus at least 28×28 pt.
  - Put frequent buttons near the thumb and menus at the top.
  - Prefer direct touch on game objects to extra buttons.
  - Show a floating thumbstick where the thumb lands rather than a fixed one.
  - Hide controls when idle.
  - Give a visible press state plus haptics, which matters because the finger covers the control.
  - Combine variants on one control with tap versus touch-and-hold.
- **Android `ViewConfiguration`** (AOSP main): https://raw.githubusercontent.com/aosp-mirror/platform_frameworks_base/main/core/java/android/view/ViewConfiguration.java

  | Constant | Value |
  |---|---|
  | `TOUCH_SLOP` | 8 dp |
  | `DEFAULT_LONG_PRESS_TIMEOUT` | 400 ms |
  | `TAP_TIMEOUT` | 100 ms |
  | `DOUBLE_TAP_TIMEOUT` | 300 ms |
  | `DOUBLE_TAP_SLOP` | 100 dp |
  | Key repeat: first repeat | 400 ms (= long press) |
  | Key repeat: interval | 50 ms |

  **[general knowledge]** Device configs can override these.
- **Pineight, "Virtual gamepad"** (undated): https://pineight.com/mw/page/Virtual_gamepad.xhtml
  - Fixed on-screen pads are "feedbackless", and the thumb drifts because there are no edges to feel.
  - Instead, treat the first contact point as the centre (a floating pad), measure displacement from it with a radial dead zone, and let lifting the thumb reset the centre.
- **Josh Sutphin, "Doing Thumbstick Dead Zones Right"** (Game Developer, 2013-04-16): https://www.gamedeveloper.com/disciplines/doing-thumbstick-dead-zones-right
  - Axial dead zones snap to cardinals, which the author calls fine for 4-way tile movement.
  - Radial dead zones avoid the snapping.
  - Scaled radial ramps smoothly from the edge. Typical values are 0.1 to 0.2 (0.25 in the samples).
- **Dungeon in My Pocket devlog** (undated, about 2017): https://zeromatrix.itch.io/dungeoninmypocket/devlog/6877/improved-movement-controls. Holding a direction repeats moves or attacks every **500 ms**.
- **Numbers seen across sources:**

  | Measure | Values seen |
  |---|---|
  | Dead zone | 3 % of the long edge (CDDA); 8 dp slop (Android); about 0.6 key width (Unexpected Keyboard); 28 % of the key diagonal (CleverKeys); half a tile (SPD drag) |
  | First repeat | 300 ms (CDDA); 400 ms (Android); 600 ms (keyboards) |
  | Repeat interval | 500 ms (Dungeon in My Pocket); 100 to 500 ms scaled by deflection (CDDA); 50 to 65 ms (keyboards, too fast for turn-based moves) |
  | Sector split | Even 8 × 45° (Unexpected Keyboard, CleverKeys) vs cardinal-weighted 53° / 37° (CDDA) |

**Implications for sqgame** (my reading):
- An 8-way pad for turn-based movement wants a short dead zone, even 45° sectors, or a slight cardinal bias, which CDDA chose.
- Turn-paced repeat should be around 300 to 500 ms rather than keyboard rates.
- Every repeat and every tap-to-walk path should stop when a new hostile is seen or the player takes damage, as SPD does.
- Confirmation belongs only on hazards that are easy to mis-tap, not on every attack.
