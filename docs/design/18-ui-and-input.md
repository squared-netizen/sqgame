# 18. UI and input

Status: accepted 2026-12-22 (group acceptance, see README). Review entry 18 in the plan's Sprint 1.

The HUD and sheets on the phone, one-handed touch, swipe keys and keyboard
commands, all programmable as data a universe or campaign carries.

## 1. Jesse's vision

His HUD sketch (2026-12-18, `docs/research/hud-sketch/`): panels pinned
to corners and edges over the map (log, status, touch pad, three swipe
keys, compass, Settings, minimap, Action Pane); edge tabs opening the
social and character sheets; tap a panel for its full view; tap a tile to
walk there; swipe keys like CleverKeys (a tap and eight swipes per key);
"almost fully programmable". Touch with one hand through squared's input
(one key, one act).

**The input budget** (Jesse, 2026-12-22): "3 cleverkeys with a total 27
buttons and 2 side drawer just isnt enough for every style of play." Three
swipe keys of nine gestures each (a tap and eight swipes) give 27 bound
actions, plus two side drawers. That is why the bubble has modes (28):
each mode (social, tactical, survival, thief) is a binding set and panel
layout for those 27 buttons and two drawers, so every style of play gets
the verbs it needs within the same budget. Modes are "Interface only"
(Jesse, 2026-12-22): switching one changes bindings and panels, never a
bonus, a state or how a verb resolves. Tactical mode can give orders to a
squad, XCOM style, but squadmates keep their own minds and act on the
orders themselves (his pick "Orders", 2026-12-22; note 21).

## 2. What exists

**CDDA** (about 45,900 lines of UI): menus everywhere, keyboard first;
players on phones rely on community layouts and complain about menu depth
(general knowledge). **CleverKeys** (Jesse's reference): a keyboard where
each key has swipes in eight directions. **squared's GUI** (sqIDE notes):
layering with alignment, the layout the HUD sketch needs.

## 3. Responsibilities

The HUD as a data layout (panels, anchors, swipe keys and bindings to
verbs, 29), sheets (character, social, inventory, crafting, design), the
log, blocked-reason messages from verb checks, the light gem (14), the
dialogue box with options and typed text with completion (26), and the
bubble mode (28) choosing which verbs the 27 buttons and two drawers
hold.

It must never act on the model except by submitting acts (21).

## 4. Data

HUD layout (panels, anchors, sizes), bindings (key or swipe to verb with
parameters) as one set per bubble mode, each fitting 27 buttons and two
drawers, sheet layouts; all universe or campaign data, overridable in
Settings.

## 5. Inputs and outputs

Reads the model's published state; submits acts; reads verb checks to grey
out or explain.

## 6. Equivalence classes and transitions

Screen state: map, panel full view, sheet open, menu, dialogue. Input
state: idle, swiping, choosing a target.

## 7. Boundaries

17 draws the map under it; 21 takes acts; 29 supplies verbs and reasons;
26 the dialogue box.

## 8. How the editor controls it

The HUD and sheets are made in sqIDE's GUI editor as data; Settings lets
players rebind.

## 9. Tests that prove it

Every binding points at a real verb; each blocked verb shows its reason;
every mode's binding set fits three swipe keys (27 buttons) and two
drawers, and a mode switch changes bindings without losing input state;
the same act gives the same result whatever mode is showing;
the whole first game is playable with one hand on the phone (a manual
test list in Sprint 4).

## 10. Proposal

Jesse's sketch as the default layout, everything in it data, swipe keys
bound to verbs.

## 11. Open questions

None for Jesse; his sketch settles the layout.

## 12. End goal and extension options

Needed as above. Extension: campaigns change the HUD for their style (a
thief campaign with the light gem large).

## Sources

- Jesse's HUD sketch in this repo (`docs/research/hud-sketch/README.md`).
