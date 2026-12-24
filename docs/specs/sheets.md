# The inventory and the character sheets

Version 1. Status: accepted 2026-12-24 (Jesse, "Accept"), including the
parts marked "ours", for the inventory, equipment and character sheet
sprint (after Sprint 5).
Plan: [../plans/inventory-and-sheets.md](../plans/inventory-and-sheets.md);
research:
[../research/inventory-and-equipment.md](../research/inventory-and-equipment.md);
the engine side: [items.md](items.md) version 2. Builds on
[hud.md](hud.md) (drawers, section 2) and Sprint 4's interface list
([../plans/interface-suggestions.md](../plans/interface-suggestions.md):
the wielded card I10, the armour card and pane I11, card actions I8).
Parts marked "ours" are our proposals.

## 0. Jesse's words

- HUD sketch (2026-12-18): a character sheet (stats, conditions, skills,
  traits) from the right edge, a social sheet (relationships, factions,
  quests) from the left, "Tapping the status shows Full current
  conditions sheet", inventory on swipe key 3.
- 2026-12-24: "As to the interface, yes we need to schedule them, some
  will require engine work. Pockets and switching equipment around and
  wielding weapons in one two or primary and offhand. cdda does a good
  job, but i think we can do better." "Some will have to wait till the
  appropriate sprint." His CDDA screenshots: the item info page with its
  action menu, and the inventory screen.
- Standing: "use squareds widgets instead of rolling our own. If squared
  lacks the widget or the game shows that the widget is inadequate we
  change it in squared." "no text in the game may be unreadable." "i
  always wanted numbers." Values are integers.

## 1. What opens where

| From | Opens |
| --- | --- |
| right edge tab, or `character` | the character sheet, last tab shown |
| swipe key 3's tap, or `inventory` | the character sheet's Inventory tab |
| a tap on the status panel | the character sheet's Conditions tab (the "full conditions sheet": one screen, two ways in; ours) |
| a tap on the wielded card | the Hands view (section 4) |
| a tap on the armour card | the Body tab, as Sprint 4's armour pane |
| a tap on a pile on the map, then its Transfer button | the transfer pane (section 5) |
| left edge tab | the social sheet: Log, Map, Quests as Sprint 4 (relationships and factions in Sprint 9) |

The character sheet's tabs, in order (ours): **Inventory, Body,
Conditions, Stats, Skills, Traits**. Proficiencies get a tab when practice
comes (the martial practice sprint). Every tab scrolls; nothing is cut
off.

## 2. The inventory tab

**Header** of numbers, as CDDA's (his screenshot), in two rows that wrap
on a narrow screen: weight carried of the limit (kg, one decimal shown,
grams kept), volume used of the room (litres), the longest item that fits
anywhere, holsters used of those worn, the AP of the next turn's
encumbrance cost when over the limit.

**The tree** (squared `Tree`), never merged across pockets:

```text
Hands
  Right (primary)   steel pipe              one hand
  Left              flashlight (on)         one hand
Worn
  cargo trousers
    left pocket     2 of 3 slots · 0.4/0.6 L · 0.5/2.0 kg
      phone
    right pocket    empty · 0/0.6 L
  belt
    sheath          combat knife            reach 20
  backpack          9 items · 14.2/30 L · 11/25 kg · longest 70 cm
    main compartment
      ...
```

- Each container row shows its fill as numbers: items, volume used of
  the room, weight of the limit, the longest item it takes. A pocket row
  shows its name and its reach AP.
- Folds stay as the player left them, saved with the game (ours).
- A tap on an item row opens its card (section 6); a hold on any row
  opens its actions as a squared `Sheet` at the screen's foot (the
  actions of section 6, quicker than opening the card).
- A **filter** field and a **List** view (flat, by category, each line
  saying where the item is) are a toggle at the top; the list never
  merges items from different places (CDDA complaint).
- Items in the dark or unknown show as their known name (Sprint 9's
  knowledge, later); for now, the record's name.

## 3. Move to and Find room

- Every item card has **Move to**: a squared list of every hand and
  pocket that takes the item, best fit first (items.md, section 4), each
  line with its name, what room it has left and the AP of the move. A tap
  moves it.
- A pocket's card has **Rules**: priority (a number field), allow and
  block lists (item categories as chips), and "Only by hand" (`manual`).
- Pickups go by best fit and the message names the pocket (Jesse,
  2026-12-24, "Best fit").

## 4. Hands

The wielded card (Sprint 4's I10) grows to show each hand: what it holds,
the grip (one hand, both hands, two-handed in one) and the off-hand
penalty in numbers when there is one. A tap opens the Hands view: each
hand as a row with its item and buttons **Swap hands**, **Both hands**,
**One hand**, **Regrip**, **Put away**, each with its AP. **Loadouts**
sit under the hands: each saved set as a card with **Switch** (its total
AP on the button), **Save current as...**, rename and delete. A loadout
can be bound to a swipe key in Settings.

## 5. The transfer pane

Two lists side by side (portrait: one above the other; ours): the
player character's tree on one side, and the ground of a chosen cell
(the nine around), a container or a vehicle's cargo on the other. A tap
on an item moves it across by best fit (or opens Move to on a hold),
with its AP; a count field for stacks. CDDA's advanced inventory, sized
for a finger.

## 6. Item cards

Every item, on the map's look pane, in the inventory and in the transfer
pane, is a squared `Card`: its picture, name, condition (SDC of its full,
as numbers), what it is made of, mass, volume, length, its roles in plain
lines (what it hits for and its AP, what it covers and its DR and ER, its
pockets and their fill), and its description. Its buttons are the item's
action list (items.md, section 10): each with its AP, the ones that can't
be done now greyed with the reason on a tap. No row of letters (his CDDA
screenshot's bottom row; the touch research warns against it).

## 7. The body tab

The body plan drawn as its parts (ours: a simple figure from the plan's
parts, boxes in a body-shaped layout read from the plan, so a dog or a
drone draws too). Each part shows, in numbers: its HP and PDC share,
encumbrance, what it holds (a hand), and the layers worn on it. A tap on
a part lists its layers with each item's SDC, DR and ER (Sprint 4's
armour pane, per part); a tap on a layer shows the item's card.

## 8. The conditions tab

Each part's HP and PDC as numbers, current of full, with its injuries and
bleeding; then every condition on the being with its stacks, what it does
in plain words and numbers, and how long it lasts (turns, or "until
treated"). The pools (Stamina, Focus, Energy, mana where the universe has
it) at the top, as the status panel shows them.

## 9. Stats, skills and traits tabs

- **Stats:** each attribute's score, its modifier, and what it gives
  (carry weight, AP per turn, jump height, ...), all numbers.
- **Skills:** the current list (skills.md), each with its level and its
  rust (days unused); Sprint 9's mined list replaces it when it comes.
- **Traits:** the personality traits a universe shows (behaviour.md) and
  qualities like ambidextrous (items.md, section 6).

## 10. squared changes

squared's widgets cover most of this: `TabbedPane`, `Tree`, `Card` with
actions, `Sheet`, `List`, `ScrollPane`. Where they fall short (our first
look, to be confirmed when building):

- **S1. Tree rows with a trailing detail.** `TreeItem` holds a row's words
  and icon only; the fill numbers and reach AP need a right-aligned
  detail text that wraps under the words when the row is narrow.
- **S2. A body figure.** No squared widget lays boxes out in a figure; a
  small layout (parts placed by the plan's hints) or a `Table` may do.
  Built in sqgame first; moved to squared if another app needs it.
- **S3. Two-pane split.** A layout that shows two panes side by side in
  landscape and stacked in portrait, if squared has none.

## 11. Tests

- Every tab at the smallest zoom: no text clipped (the T0 audit test).
- The tree shows each pocket's fill and never merges two pockets' items.
- Move to lists only pockets the item fits, best first, with AP.
- A loadout's Switch button shows the same AP as the activity spends.
- The body tab draws a humanoid, a quadruped and a drone.
- The status panel's tap opens the Conditions tab.

## 12. Versions

This is sheets 1. A new tab or a change to what a tab must show raises
the version.
