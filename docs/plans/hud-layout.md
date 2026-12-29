# The HUD in the GUI editor (plan)

Status: decided 2026-12-28, Jesse: "go with choice one 1. Nodes." Being built.

## Why

Jesse, 2026-12-26: "lack of a gui editor in player despite it being a
squared app". Since sqgame PR 277 the player's nine screens are layout
files and sqIDE's GUI editor edits them, but the game screen is still one
node: `player/sq/layouts/play.json` holds a single custom node, `play`, and
`PlayView` (player/sq_app/src/ui.cppm) draws the map and every HUD part
itself. So the editor shows the HUD as one box.

His standing words on widgets (2026-12-23): "use squareds widgets instead
of rolling our own. If squared lacks the widget or the game shows that the
widget is inadequate we change it in squared." The accepted plan
player-ui-on-squared.md (step 2) already says the HUD becomes squared's
widgets beside a `MapView`; that part is not done.

## What the HUD is today

`PlayView` places each part with `rect_of(Part)` and draws it in
`draw_hud`: the status (pools as numbers in two columns, red at a third
or less, the light gem), the clock (date, AP under it, debt in red), the
drawer tabs (S, C), the minimap, the HUD cards (wielded, armour), the log
line, the three swipe keys, Settings and the Action key, the pad, the
attack window, the look pane and the drawers. Positions, sizes and the
growing-left rule live in C++.

## Options

1. **Each part a node of play.json** (my pick). play.json becomes a stack:
   the map (custom `map`) under a table that places each part as its own
   node. Parts squared has a widget for use it (the clock and status as
   Labels in a Table, the swipe keys as SwipeKey, the pad as Joystick, the
   cards as Card); the game's own stay custom nodes (the minimap, the light
   gem). The editor moves, sizes and hides each part; the play view fills
   their values by name (sq/names.json) when a value changes, not each
   frame. Text then zooms and selects like every other screen ("no text in
   the game may be unreadable").
2. **Positions only.** PlayView keeps drawing, but reads each part's
   rectangle from placeholder nodes in play.json. The editor can move the
   boxes; the text stays hand-drawn (no zoom, no copy).
3. **Leave it one box.** No work now; the editor shows the game as one
   node.

## Steps for option 1

As built (2026-12-29), squared came first and the map stays the play view's
until the last step, since every other part needs it under them:

1. squared (PR 332): in a stack, a table layer's empty space passes its
   touches to the layer under it, so the HUD lies over the map and the map
   keeps its taps; `Table::set_mirrored` for the left-handed HUD; Label
   styles `danger` and `warning`.
2. The status and the clock as play.json's own nodes (`hud.status`,
   `hud.clock`): Labels in a panel, their text set only when it changes,
   red for a pool at a third or less and for AP debt; a tap opens the
   conditions or the calendar, as before. The play view draws neither
   while their nodes are there, and mirrors their tables when left-handed.
3. The drawer tabs (`hud.social_tab`, `hud.character_tab`, at the screen's
   edges), the minimap (`hud.minimap`, bottom centre between the keys) and
   the wielded and armour cards (`hud.cards`, under the status): done. Every
   node hides while a drawer is open, as the play view's own controls do.
4. The pad (`hud.pad`, bottom left) and the five swipe keys (`hud.key1` to
   `hud.key3` in their own small table bottom right, `hud.settings_key` and
   `hud.action_key` either side of the minimap): done. Each node holds a
   squared Joystick or SwipeKey that the play view sets up as it did its
   own, so the steps, the repeat, the labels and the swipes are as before.
   The cards now share the right-hand column with the status and the keys:
   they grow down to the keys and scroll there instead of covering key 2,
   as they did in step 3. squared PR 334 lets a table inside a HUD table
   pass taps through its empty space too. The look pane and the attack
   window now open in `hud.over`, the top layer, so they lie over the HUD
   nodes as they did over the view's own parts (the attack window over key
   1, the look pane over the cards and the right-hand tab); the look pane
   opens under the status wherever play.json puts it.
5. The log line (`hud.log`, top left): done. A squared SelectableText
   that the play view fills with the newest lines that fit, as tall as the
   newest line needs; a tap opens the log. The target banner now sits under
   the clock wherever play.json puts it. The attack window and the look pane
   moved to `hud.over` in step 4. The map stays the `play` node: it is
   already its own node, and what it still draws itself (the target
   banner, toasts, the walking notice, the drawers) are messages and
   screens over the map, not parts to place.

The plan as first written:

Each is its own PR, with the player's screen tests, the allocation test
(turn allocations), and a phone check, and PlayView keeps drawing a part
until its node replaces it, so no step loses a feature (Jesse, 2026-12-26:
"it shouldn't lose features every time one is added").

1. `MapView`: the map's drawing and its gestures (tap, drag, pinch) out
   of PlayView into its own custom node.
2. The status and the clock as Labels in play.json, bound by name.
3. The drawer tabs, the minimap and the HUD cards.
4. The swipe keys and the pad.
5. The attack window and the log line.

## Costs against sqgame's priorities (speed, RAM, extensibility, ergonomics)

- Speed and RAM: a few dozen widgets in place of one, and text built when
  a value changes instead of each frame; the allocation test guards it.
- Extensibility and ergonomics: the HUD can be rearranged per cartridge or
  per phone without code, in the same editor as every other screen.

## Answered

- Which way for the HUD (2026-12-28): option 1, "go with choice one 1. Nodes."
