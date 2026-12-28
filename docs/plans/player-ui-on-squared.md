# The player's UI on squared's widgets (plan)

Written 2026-12-23, after Jesse's first real play of the debug build.

## Why

Jesse, 2026-12-23, after playing:

- "need a zoom level. the game was hars to see."
- "tabs and x button need to be along the bottom."
- "Message labels still suck. Cant see the entire message, or copy paste."
- "I cant see the damn terminal becuase the text doesnt zoom like other
  squared widgets. So we should roll our own in app console out of squared
  tui."
- "As to the game ui, use squareds widgets instead of rolling our own. If
  squared lacks the widget or the game shows that the widget is inadequate
  we change it in squared. Since this game is also a test of squared."

Sprint 4 drew the whole HUD in one hand-made widget (decision 34): its own
panels, buttons, labels, tabs and text. That is why the text doesn't zoom,
the labels overlap and cut off, nothing can be copied, and every frame
builds strings (the allocations in his log). This plan replaces it with
squared's widgets, keeping only what is truly the game's own.

## What stays the game's own

- **The map**: tiles, beings, highlights, the tweens. No general widget
  draws a game map. It moves into its own widget (`MapView`), drawn with
  squared's Painter and the Stage's zoom, and keeps nothing else.
- **The minimap**: a small picture of what the player has seen, same
  widget kind as the map.

## What becomes squared's

| HUD part (hud.md) | Today | On squared |
|---|---|---|
| Message line | hand-drawn text, cut off | `SelectableText` in a `Panel`: wraps, never cut, hold to select, Copy |
| Log drawer, character drawer | hand-drawn tabs at the top, an `x` | `Drawer` holding a `TabbedPane` (its tabs are along the bottom already); the drawer's own tag and tap-beside close it |
| Drawer pages (log, stats, skills, inventory) | hand-drawn rows | `SelectableText` (the log), `Table`/`List` (stats, skills, inventory) |
| Inspect pane | hand-drawn rows | `Card` per thing, in a `ScrollPane` |
| HP, stamina, focus bars | hand-drawn | `ProgressBar` with a `Label` |
| Date and turn | hand-drawn | `Label` |
| Settings, pause, title, cartridges | already squared screens | unchanged |
| Directional pad | hand-drawn, its own touch code | squared `Joystick`, changed (below) |
| Swipe keys (three keys, Settings, Action pane) | hand-drawn, nine labels that overlap | a new squared widget, `SwipeKey` (below) |
| The console | squared's Console, drawn at a fixed size | a tui `Screen` shown by a new squared widget, `ScreenView` (below) |

Each squared widget already follows the Stage's zoom (pinch and the
settings), the look (Motif dark), and selection rules.

## What squared lacks, and the changes there

These are squared pull requests, each with its own tests, merged before the
game uses them.

1. **`Joystick` as a pad.** Today it reports a rate while held. The game
   needs, as Jesse put it, "a button and a pad": a tap is one step, a press
   or slide in a direction steps at once, held it repeats, and it snaps to
   eight directions. Add to `Joystick`: a tap callback, an optional
   snapping to N directions with a step callback when the direction
   changes, and a repeat interval. The rate mode stays the default.
2. **`SwipeKey`** ("One button type to rule them all", hud.md): a button
   with a centre label and up to eight edge labels; a tap or a swipe in a
   direction chooses one; held, it shows all nine labels large. Its labels
   are laid out from the skin's fonts so they never overlap: the centre
   label shrinks or wraps before it meets an edge label, and edge labels
   are short (the binding's short name). Belongs in `sq.gui`, beside
   `Button`.
3. **`ScreenView`**: a widget that shows a character-cell screen
   (`sq.term` cells, which a tui `Screen` holds) with the skin's
   monospace font at the Stage's zoom, a cursor, and selection and Copy
   like every squared text. sqterm's `TerminalView` does this already in
   sqterm; the general part moves into squared so sqterm and sqgame share
   it.
5. **Orientation at run time**: the Stage asks the platform for an
   orientation (landscape, portrait, any), so an app locked to landscape
   can allow portrait while a text field has the keyboard.
4. **`Drawer` close button at the foot** (only if the tag and tap-beside
   prove not enough on the phone): an optional close button in the
   drawer's bottom edge, for one-thumb reach.

## The console on tui

The in-app console becomes a small tui program drawn into a `Screen`:
scrollback above, the input line at the foot, the same commands (squared's
built-ins and sqgame's), shown through `ScreenView` so its text zooms with
everything else and can be selected and copied. `sqmake console` (the
bridge) keeps working: the bridge already mirrors every line.

## Portrait

Jesse, 2026-12-23: "lock to landscape but maybe when typing text input
provide the option of portrait." The manifest locks the activity to
landscape, either way up. Turning to portrait while a text field has the
keyboard needs squared to set the activity's orientation at run time
(Android's `setRequestedOrientation`), which it can't yet: a fifth squared
change, below.

## Allocations

Jesse's log shows 17,000 to 20,000 allocations every 120 frames while
standing still, and up to 500,000 while walking. Most are the hand-made
HUD building strings each frame and the info snapshot being parsed again.
With squared's widgets, text is set when the model's snapshot changes,
not every frame. The aim: no allocation in a frame where nothing changed,
and a test (`player_test`) that counts them with squared's frame
allocation counter, idle and walking.

Dec 26, from his log of Dec 25: frames where a turn passes still
allocated, about 1,360 over 60 turns, and waiting or resting passes a
turn every frame. On the host the cost was the view snapshot read into
new vectors, the slide and stand maps, the log rows copied into a new
list, and squared's text wrapping into new storage on every paint and
measure. Now `read_view_into` fills the kept view, the play view swaps
two views, and squared's Label, SelectableText, Card and LinearLayout keep
their storage (squared PR 307). `player_test` checks: 0 in 60 idle frames,
the same drawn whole each frame (as with the console open), under 60 in
60 turns (44), under 12 in 120 walking frames (3). One-time costs remain
when a window opens or the play screen comes back from Settings, since it
is built again.

Settings went missing on his phone ("settings: no custom type of that
name") when the app started again in the same process: the library's
statics kept the old Settings, made for a Stage that was gone. The player
now makes Settings at each start, and squared's Stage takes 64 added
screens and custom types instead of 16. `player_test` starts the app a
second time and opens Settings.

Dec 28, from his log of Dec 27: play on the phone still allocated about
210 times a frame. The phone draws with the dev tileset and the test had
none: each cell drawn built its target name ("terrain:<full id>") in a
new string, and the tileset's lookups copied it again. With a small
tileset in `player_test`, 60 idle frames made 13,680 allocations. The
target is now built in kept storage and the tileset looks it up by
`string_view`; the same frames make none.

## Order of work

1. squared: `Joystick` as a pad, `SwipeKey` (squared PR 276), then
   `ScreenView`.
2. sqgame: the pad, the keys and the log on them, cells of 48 (decision
   59, done); the drawers on a TabbedPane with Close at the foot
   (decision 61, done); the look pane as Cards with each thing's
   tile (decision 62, done; squared PR 281 added the picture); then `MapView`
   and the rest of the HUD from
   squared's widgets: messages,
   drawers with bottom tabs, inspect cards, bars; bigger default zoom
   (cells of 48 logical units, pinch from 24 to 96).
3. sqgame: the console on tui through squared's `CellView` (the plan's
   `ScreenView`; decision 63, done).
4. sqgame: the allocation test, and frame, load and save times in the log
   for the measurements (done: `time:` lines; the model publishes its
   own in the info's `#time` section and the play view writes them to
   the dev log, so the in-app console, which listens on the view's
   thread, shows them too. A save made while the app goes to the
   background shows on the dev log port only if a view follows).
5. Jesse plays it on the phone and measures.

## Answered

- Portrait (Jesse, 2026-12-23): "lock to landscape but maybe when typing
  text input provide the option of portrait."
