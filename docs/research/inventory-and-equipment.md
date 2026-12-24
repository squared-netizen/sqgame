# Research: inventory, pockets, wearing and wielding

Written 2026-12-24 for the inventory and character sheets plan
([../plans/inventory-and-sheets.md](../plans/inventory-and-sheets.md)).
Jesse asked (2026-12-24): "As to the interface, yes we need to schedule
them, some will require engine work. Pockets and switching equipment
around and wielding weapons in one two or primary and offhand. cdda does
a good job, but i think we can do better." and "Some will have to wait
till the appropriate sprint." He sent two CDDA screenshots: an item's
info page with its action menu, and the inventory screen.

Sources are marked: **read** means read on 2026-12-24 (link given);
**known** means general knowledge of the game, not checked today. Only
names and ideas are taken from other games; no text or data is copied
(the repo is MIT).

## 1. What Jesse's screenshots show (CDDA)

**Item info with actions** (army bayonet): the info page (origin,
materials, volume, weight, length, owner, category, description, minimum
requirements) beside a menu of actions, each with a letter: activate,
read, eat, wear, wield, throw, change side, take off, drop, unload,
reload, part reload, mend, disassemble, favorite, view recipe, hide
contents. Actions that can't be done now are greyed but still listed.
A row of the same letters runs along the bottom as touch keys.

**Inventory** (`i`): a header with totals as numbers (longest length
carried, weight carried of the limit, volume used of the room, free
volume, free holster volume, holsters used of those available, item
hotkeys assigned); then groups: "Weapon held", "Items worn", each
container with a fold triangle, its item count, what room remains (litres
and pounds) and the longest item it takes; side items marked (left);
lit and charged items in colour; a filter (`/`) and categories (`;`)
along the foot.

## 2. CDDA's pockets: what players and developers say

- **Pockets** came in 0.F (PR 39406, "Nested Containers", read:
  https://github.com/CleverRaven/Cataclysm-DDA/pull/39406). Each item has
  pockets with volume, weight and length limits, rigid or soft, sealed,
  watertight; holsters take one stack; each pocket has a `moves` cost, the
  time to take an item out at best (read:
  https://docs.cataclysmdda.org/JSON/ITEM.html), plus
  `extra_encumbrance`, `volume_encumber_modifier`, `ripoff` (contents
  torn away when escaping a grab), `activity_noise` (a full pocket rattles
  as you walk), `transparent` (seen from afar) and `open_container`
  (spills when worn or packed). Sided armour (`"sided": true`) is worn on
  one arm or leg and can change side.
- **What players liked** (read: the nested containers thread,
  https://discourse.cataclysmdda.org/t/psa-nested-containers-is-now-live-in-experimental/23529?page=4):
  realism ("immersive"), guns and magazines that fit as real ones do,
  clothing as storage that also declutters the list.
- **What players disliked** (read: same thread, and "Several container
  problems",
  https://discourse.cataclysmdda.org/t/several-container-problems/24203):
  - no control over where a picked-up item goes; it fills the first
    pocket that fits, even when a better one exists (a belt clip, a
    holster);
  - an empty holster takes unrelated pickups;
  - counts per container vanished ("bandolier (13/25)");
  - the category view lumps the same item from several pockets into one
    pile, so you can't see what is where;
  - finding half-empty containers means opening each one;
  - no "move to" from the list: you can't move an item between a
    garment's pockets;
  - the same item listed twice (as food and as a container);
  - risk of losing a key item (ammo) by dropping the garment it was in.
- **Their fixes:** a fold-open tree by garment and pocket with counts;
  "move to" from the list; asking where to put a bulk pickup (fill one
  pocket, then ask about the rest); the nested view as a setting. The
  developer's answers: pocket settings (priority, allowed and blocked
  items, known) cover most needs; per-pocket placement waited on
  infrastructure; avoid micromanagement.
- **Wielding (known):** CDDA has one wielded slot. A heavy or long item
  needs both hands by strength or the `ALWAYS_TWOHAND` flag; a broken arm
  forbids two-handed use. Anything can be wielded (a bag, a corpse).
  There is no off hand, no shield-and-weapon pair and no dual wielding
  outside martial arts that name it.
- **Time (known):** taking an item out costs the pocket's moves, more for
  each container it sits inside, more with encumbered hands; wielding
  from a holster is quick, from a backpack slow. Encumbrance rises with
  pocket contents' volume, and per layer per body part.

## 3. Other games

- **Caves of Qud** (read: https://wiki.cavesofqud.com/wiki/Equipment):
  equipment slots come from the body's parts. A human has head, face,
  back, body, two arms, two hands, feet, missile weapon slots and a thrown
  weapon slot; a mutant with four arms has four hands. Losing a limb drops
  what it held or wore. Any item can be held, but only weapons and
  shields do anything in a hand. Bucklers fit an arm or a hand. "Floating
  nearby" is a slot for things that hover. Lesson: slots generated from
  the body plan, so a dog, a drone and a four-armed alien all work with
  one rule. sqgame already has body plans with `manipulate` and `grip`
  parts ([../specs/entity-model.md](../specs/entity-model.md)).
- **Dwarf Fortress** (known): each grasping part holds one item; worn
  items have layers (under, over, armour, cover) and sizes, a layer
  permit (how much fits under it); items have a size per race. Lesson:
  per-part holding and a capacity under each layer, not only a layer name.
- **Project Zomboid** (known): a primary and a secondary hand; a
  two-handed weapon takes both; a bag held in a hand slows you; belt
  slots and holsters ("attachments") put items on the hotbar, drawn fast;
  every transfer is a timed action, longer for heavier items and from
  deeper containers; equipping is a short timed action that can be
  interrupted. Players like the hotbar and the timed transfers; they
  dislike the drag-and-drop between many open containers on a small
  screen.
- **Escape from Tarkov** (read:
  https://www.pcgamer.com/escape-from-tarkov-is-a-compelling-game-about-gear-and-how-we-store-it):
  a grid per container ("Tetris"); a rig's cells are quick to reach, a
  backpack's need you to stop and open it (known); slow, deliberate
  handling is part of the tension. Lesson: where an item is decides how
  fast you can use it, and the player sees that.
- **NEO Scavenger, Kenshi, Jagged Alliance 2** (known): hands as
  inventory slots that can hold a bag; grids per worn item (Kenshi);
  vests with small and large pockets (JA2). Grids suit a mouse; on a
  phone they mean fiddly drags.
- **Touch roguelikes** (read:
  https://drwjf.github.io/roc/notes/touch.html): keep the main screen for
  moving; put rare actions in context menus, not buttons; infer intent
  from the tile tapped; never copy a keyboard's dozens of commands as
  virtual keys. The CDDA Android bottom row of letters is exactly what
  this warns against.

## 4. What sqgame already has (2026-12-24)

- **Spec** ([../specs/items.md](../specs/items.md), accepted 2026-12-23):
  one item record with roles; pockets with CDDA's limits and types
  (container, magazine, magazine well, holster, armour plate), rigid or
  soft, no cycles, dropping a container drops its contents; wear layers
  (skin-tight, normal, outer, strapped), coverage, covers by part id,
  encumbrance per part; wielding by the body's `manipulate` parts, two
  hands for a two-handed item; carrying limits from Strength.
- **Design note 8** ([../design/08-items.md](../design/08-items.md)):
  "Item place: on a tile, in a pocket, worn, wielded."
- **Engine** (`cartridge/tree/sq_pkg/sqgame/`): `Location` has `carried`,
  `worn` and `wielded` with a `slot` byte meant for "the pocket, the worn
  layer or the hand", but every verb writes slot 0. `Game::wielded`
  returns one item. Verbs wield, unwield, wear, take off, pick up, drop,
  put and take exist with fixed costs (50, 25, 100, ...); the Sprint 4
  thread is changing costs to depend on size and weight (Jesse,
  2026-12-24: picking up a pipe "should take less than turn", a riot suit
  is "more an activity then an action"). A being can carry items loose,
  with no pocket, which design note 8 doesn't allow (a gap, not a
  decision).
- **Interface:** the character drawer has Stats, Conditions, Skills and
  Inventory tabs as plain text; the Inventory tab lists each held item
  with "in hand", "worn" or "carried". The wielded card and the armour
  card (with layers, Sprint 4 I10 and I11) and squared `Card` with action
  buttons (I8, squared 291) are done.
- **Body plans:** humanoid biped (two arms with manipulate and grip),
  quadruped (the head grips), drone (one arm). No part has a side field;
  left and right are in the part ids.

## 5. Where we can do better than CDDA

From the complaints in section 2 and the other games:

1. **The player chooses where things go**, and sees it: "Move to" from
   any item to any pocket that fits; pocket rules (allowed kinds,
   priority) so pickups go to the right place; the message names the
   pocket ("into the left trouser pocket").
2. **Every container shows its fill** as numbers (used of the room, by
   volume and weight, and its longest item), always.
3. **A tree, folded as you left it**: holder, worn item, pocket, items,
   with counts; never merged across pockets. A flat filtered list is a
   second view.
4. **Find room**: "where does this fit" lists every pocket that takes the
   item, best first, with what it costs to reach.
5. **Per-hand holding from the body plan**: each manipulating part holds
   one item; a one-handed weapon in either hand, a two-handed one in two,
   a one-handed one held in both (better grip), a primary hand and an off
   hand (a weapon and a shield, a knife and a torch, two weapons), a bag
   carried in a hand. A dog carries in its mouth; a four-armed alien has
   four hands.
6. **Reach time shown before you act**: every Move to, Wield and Draw
   button shows its AP, from the pocket's reach cost and how deep it sits.
7. **Loadouts**: named sets of what is in each hand and where the rest
   goes ("rifle ready", "melee"), swapped as one activity whose total
   cost is shown; bindable to a swipe key.
8. **One action menu for everything**, as CDDA's, but as card buttons with
   the impossible ones greyed with why, and no letter row.
9. **A body view**: the body plan drawn as parts, each with what is worn
   on it by layer and what it holds, its encumbrance and its injuries; the
   same screen for a dog or a drone.
10. **A two-pane transfer** (CDDA's advanced inventory, touch-sized):
    you on one side, the ground, a container or a vehicle's cargo on the
    other.
