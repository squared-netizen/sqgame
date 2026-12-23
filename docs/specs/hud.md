# HUD layout, gestures and bindings

Version 1. Status: accepted 2026-12-23 (Jesse, "Accept HUD"), including
the parts marked ours. Design notes 18, 16, 29,
13; Jesse's HUD sketch ([../research/hud-sketch/README.md](../research/hud-sketch/README.md));
[verbs.md](verbs.md). Parts marked "ours" are our proposals. Research:
[../research/sprint4-console-touch.md](../research/sprint4-console-touch.md).

How the player plays with one hand: the panels over the map, the swipe
keys, the touch pad, tapping the map, and how each gesture binds to a
verb. Everything here is data a universe or campaign carries and the
player rebinds in Settings.

## 0. Jesse's words

- "these are from a scratch drawing of the expected hud layout. i want it
  to be almost fully programmable." (2026-12-18)
- Under the keys: "3 · 9 = 27 possible bindings"; "The Clever Keys can be
  rebound in Settings"; "Tapping the log shows Full screen log"; "Tapping
  the mini map shows Full screen map"; "Tapping the status shows Full
  current conditions sheet"; "By default tapping any tile on the screen
  acts as tapping 'X' and navigating to that tile."; "Settings and Action
  menu work as advertised. However, they are also Clever keys"; "The
  drawers tags actually over the entire screen, each show a tabbed pane."
- "3 cleverkeys with a total 27 buttons and 2 side drawer just isnt enough
  for every style of play." (2026-12-22), hence modes, "Interface only".
- "no bumping. I disliked that mechanic in cdda." "All actions are
  deliberate with the exception of movement." (2026-12-23, verbs.md)

## 1. The layout

Landscape, the player character at the centre of the map (the sketch).
Panels are squared layout nodes anchored to corners and edges over the
map canvas; sizes are in squared's layout units (the shorter side of the
screen is 720 units at 100% zoom).

| Place | Panel | Tap | Default size (ours) |
| --- | --- | --- | --- |
| top left | Log, the last 3 lines | full-screen log | 300 × 120 |
| top centre | Compass | the full map, north up | 96 × 48 |
| top right | Status: HP, Stamina, Focus, Energy as bars; the light gem | the full conditions sheet | 300 × 120 |
| left edge | Social drawer tab | slides the social sheet over the whole screen (relationships, factions, quests) | 40 × 160 |
| right edge | Character drawer tab | slides the character sheet over the whole screen (stats, conditions, skills, traits) | 40 × 160 |
| bottom left | Touch pad | section 4 | 220 × 220 |
| bottom centre | Settings key, then the minimap between it and the Action pane key (Jesse, 2026-12-23: "the mini map in the center bottem inbetween the settings and menu bottoms") | Settings and the Action pane are swipe keys too (section 3); the minimap opens the full map | 96 each; minimap 160 × 120 |
| bottom right | Three swipe keys in a triangle | section 3 | 128 each |

- Every key and pad is at least 96 units across (ours: on Jesse's phone
  about 9 mm, above Apple's 44 point guideline).
- **Left-handed:** a setting mirrors the layout left to right (ours, from
  Shattered Pixel Dungeon's flip).
- Panels never cover the centre third of the map, where the player
  character stands (ours, from CDDA players' complaints about shortcut
  bars over the map).
- The layout is a squared layout file in the universe, replaceable by a
  campaign and by the player's Settings (note 18).

## 2. Drawers and sheets

Each drawer is a tabbed pane over the whole screen (the sketch). Tabs in
Sprint 4 (ours): character drawer: Stats, Conditions, Skills, Inventory;
social drawer: Log, Map, Quests (empty until the agent sprints). Back or
a swipe toward the edge closes it.

## 3. Swipe keys

Keys that work like CleverKeys: a tap or a swipe in one of eight
directions, so nine actions a key (the sketch: 27 on three keys).

- **A swipe** is a touch that moves at least 28% of the key's width from
  where it went down (ours, CleverKeys' default); less is a tap.
- **Direction:** sixteen sectors of 22.5° folded into eight of 45°, as
  CleverKeys and Unexpected Keyboard do, computed with integers (the
  slope compared against 414/1000 and 2414/1000, tan 22.5° and 67.5°; no
  floating point).
- **An unbound direction** takes the nearest bound one within one sector
  either side (ours; Unexpected Keyboard looks three sectors away, which
  is too forgiving for a game).
- **Hold for 400 ms** (Android's long press) without moving: the key shows
  its nine labels around it, and lifting chooses none (ours, a help view).
- **Feedback:** the chosen direction's label lights as the finger moves,
  with a short vibration when a swipe is recognized (ours; Apple's
  guideline, since the thumb hides the key).
- **Only tap and eight swipes** (ours). CleverKeys and Unexpected Keyboard
  also know a round trip and circles, which would give twelve; we keep
  nine because Jesse's count is 27.

**Settings and the Action pane** are swipe keys too (the sketch): a tap
opens Settings or the Action pane, and their eight swipes are bindable,
16 more bindings, 43 in all. Jesse, 2026-12-23: "yes 43. One button type
to rule them all." So every button on the HUD is this one swipe key type,
the same gestures and the same rules; panels (log, status, compass, the
minimap) are tapped, not swiped (our reading).

## 4. The touch pad

- **Eight directions** at 45° each, the same sector rule as the keys
  (ours; CDDA's Android port favours straight directions with 53° sectors,
  which makes diagonals hard to hit on purpose).
- **Dead zone:** 12% of the pad's width from its centre (ours).
- **A tap at the centre** waits one turn (CDDA's and Shattered Pixel
  Dungeon's tap); **hold at the centre** to rest until something happens.
- **A press in a direction** walks one step; **holding** walks on, one
  step each time the model is ready again, after a first wait of 300 ms
  (ours, CDDA's), and stops for every interruption in
  [player-app.md](player-app.md), section 5.
- **Walk or run:** a swipe key binding toggles it; the pad shows which.
- Up and down stairs: a step onto a stairwell moves the player character
  up or down (verbs.md: "A move or bump onto a stairwell should move the
  one up or down a stairwell").

## 5. Tapping the map

- **Tap a cell: inspect it, tap again to walk** (Jesse, 2026-12-23:
  "Inspect, tap again to walk"; his sketch: "tapping any tile on the
  screen acts as tapping 'X' and navigating to that tile"). The first tap
  opens the **inspect pane** for that cell (below) and shows the route
  there with an X on the end cell. A second tap on the same cell walks
  along the route (A*, note 13, through cells the player character has
  seen or remembers), as an activity that the interruptions in
  player-app.md stop, and closes the pane. A tap on another cell inspects
  that one instead; any tap while walking stops the walk (ours).
- **The inspect pane** (Jesse, 2026-12-23: "not just the log i want the
  the pane that shows up in cdda. With the list of "things" and the
  description for each. we could even add light weight art assets to the
  pane."): CDDA's look pane. It lists every thing in the cell that the
  player character can see or remembers, in order: beings, items,
  furniture, fields, terrain. Each line has the thing's small picture and
  name; tapping a line shows its description, and what the inspect verb
  adds (a mechanic learns a part's condition, verbs.md). The pane sits on
  the side of the screen away from the cell, never over the centre third
  (ours).
- **Its pictures** (ours, from his "light weight art assets"): each line
  shows the record's `art` if it has one, a small picture of at most 128
  by 128 pixels in the tileset ([tileset.md](tileset.md)), else its map
  sprite drawn larger, else its glyph. So art is optional and the pane
  works with none.
- **Inspect is free:** looking costs no points and passes no time (ours,
  as CDDA's look). The pane reads names and descriptions from the loaded
  records on the UI thread, which only read them; the snapshot gives the
  record ids ([bubble-view.md](bubble-view.md)).
- **Being and items: never an attack or a pick-up.** Movement is the only
  act that is not deliberate (Jesse, verbs.md), so a second tap on a being
  walks to the nearest cell beside it and stops; on an item, walks onto it
  and stops (ours).
- **Drag:** moves the view after the finger travels half a cell (Shattered
  Pixel Dungeon); the view springs back to the player character at the
  next act (ours).
- **Pinch:** zoom, in whole steps of the cell size (50%, 75%, 100%, 150%,
  200%; ours), so pixel art stays sharp. squared's own UI pinch is turned
  off over the map (`pinch_zoom( false )`).

## 6. Bindings

A **binding set** is a record (kind `binding_set`) per mode:

```json
{
  "kind": "binding_set", "id": "explore",
  "keys": {
    "1": { "tap": "interact", "n": "attack", "e": "use", "s": "activate" },
    "2": { "tap": "wait", "n": "inspect", "e": "look", "s": "rest" },
    "3": { "tap": "inventory", "n": "wield", "e": "wear", "s": "reload" }
  },
  "settings_key": { "n": "save" },
  "action_key": { "n": "mode_next", "s": "mode_previous" },
  "keyboard": { "x": "inspect", "X": "look", "w": "wield", "i": "inventory" }
}
```

- A binding names a verb from the verb table, with parameters where the
  verb takes them (ours: `{ "verb": "move", "run": 1 }`).
- **Targets:** a verb that needs a target enters "choosing a target": the
  valid targets light up (the verb's own checks decide which), the nearest
  is chosen, a tap on another chooses it, and the same key's tap confirms
  (ours). Back cancels, with no points spent.
- **Blocked verbs** show greyed, and the reason from the verb's check
  (verbs.md: refused acts cost nothing) shows in the log on a tap (note
  18).
- The sketch's defaults: key 1 interact, attack, use, activate; key 3
  inventory; key 2 user defined or predefined (the sketch's faint "2 user
  defined / predefined (?)", read as ours).
- **Keyboard:** every binding set also maps keys, CDDA's letters where they
  fit (`x` inspect, `X` look around corners: Jesse, 2026-12-23).

## 7. Modes

- Modes change bindings and panels only ("Interface only"): the same act
  gives the same result in any mode (note 18).
- Sprint 4 ships one mode, `explore` (ours); the switch (the Action pane's
  swipes) is built and tested with a second, `fight` (ours, the
  fight verbs on the keys' taps). Social, tactical, survival and thief come
  with their systems.

## 8. Tests

- Every binding names a real verb; every mode's set fits five keys of
  nine (43 bindings: the two menu keys' taps open their menus).
- The minimap sits between the Settings and Action pane keys in the
  default and the mirrored layouts.
- Gesture recognition: taps and each of the eight swipes at sector
  centres, edges and inside the dead zone give the right result, in
  integers.
- A mode switch changes bindings and keeps a target being chosen.
- One tap on a cell opens its inspect pane, listing every visible or
  remembered thing in the cell with its picture and description, and
  walks nowhere; a second tap on the
  same cell walks; a tap elsewhere inspects that cell instead.
- A tap on a hostile never attacks; a tap on an item never picks it up.
- A blocked verb shows its reason and costs no points.
- The mirrored layout keeps every panel on screen.
- On the phone, the manual list (note 18): the whole Sprint 4 game with one
  hand.

## 9. End goal and extension options

- **Needed:** the sketch's HUD as data, played with one hand, rebindable.
- **Extension:** a portrait layout (CDDA players ask for one); the round
  trip and circle gestures if 27 bindings are not enough; campaigns'
  own layouts (a thief campaign with the light gem large); a radial
  menu for the Action pane; controller and keyboard-only play.

## 10. Versions

Version 1. A change to the binding set's or layout's shape raises it.
