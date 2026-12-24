# Plan: inventory, equipment and the character sheets

Status: draft, 2026-12-24. Waiting on Jesse's answers to section 6, one
question at a time. No code until he places the work and its specs are
accepted, as for every sprint.

Research: [../research/inventory-and-equipment.md](../research/inventory-and-equipment.md).

## 1. His words

- 2026-12-24, asked when the inventory and the physical condition sheets
  were scheduled (they weren't; only his 2026-12-18 HUD sketch has them):
  "As to the interface, yes we need to schedule them, some will require
  engine work. Pockets and switching equipment around and wielding
  weapons in one two or primary and offhand. cdda does a good job, but i
  think we can do better."
- Then: "Some will have to wait till the appropriate sprint."
- His two CDDA screenshots: the item info page with its action menu, and
  the inventory screen (described in the research, section 1).
- Earlier, the HUD sketch (2026-12-18,
  [../research/hud-sketch/](../research/hud-sketch/README.md)): a
  character sheet (stats, conditions, skills, traits) from the right
  edge, a social sheet (relationships, factions, quests) from the left, a
  full conditions sheet from a tap on the status panel, inventory on
  swipe key 3.
- On action time (2026-12-24, 11:34): "Putting on a full riot suit should
  be more an activity then an action, taking several turns. But picking
  up an item should take reasonable time based on its size, weight, and
  maybe flags like slippery, extremely small, etc." The Sprint 4 thread
  is building those costs now; this plan builds on them.

### How we read them (ours, to check)

- "wielding weapons in one two or primary and offhand": we read **one
  hand, two hands, or a primary hand and an off hand** (a weapon in each,
  or a weapon and a shield, torch or tool). Ambiguous: "one two" could
  also mean one or two weapons. Both readings land in the same engine
  work (task V4).
- "physical condition sheets": we read it as the hud's **full conditions
  sheet** (from the status panel) and the character sheet's Conditions
  tab, one screen reached two ways.
- "we can do better": he named no way. Section 5 of the research lists
  ten; tasks below carry them, each one he can cut.

## 2. What exists and what's missing

Exists (research, section 4): pockets with CDDA's limits, wear layers and
coverage, two-handed items, the verbs wield, unwield, wear, take off,
pick up, drop, put and take, the wielded card and the armour card, squared
Cards with action buttons, squared's `Tree`, and a character drawer with
plain text tabs.

Missing:

- **A gap with design note 8**, ours: note 8 says an item is "on a tile,
  in a pocket, worn, wielded", but the engine lets a being carry items
  loose with no pocket. Task V1 closes it (CDDA's rule: what you carry is
  in a hand, a pocket or worn).
- The engine never says which pocket or which hand: `Location::slot` is
  always 0, and a being wields one item.
- No sides (a watch on the left wrist), no change side.
- Fixed times for wearing and taking out; no reach cost from where an
  item sits.
- No inventory screen beyond a text list, no body view, no conditions
  sheet, no transfer between you and the ground.

## 3. The tasks

### Engine (specs first: items.md version 2, and the sheets in a new spec)

- **V1. Every item has one real place.** In a hand, in a pocket, worn, or
  on the ground (design note 8). Picking up with no pocket that fits puts
  the item in a free hand, or refuses. Old saves move loose items into
  pockets that fit, else onto the ground (the save migration).
- **V2. Pockets by number.** `Location::slot` is the pocket's index in its
  container. Put, take and pick up name the pocket or ask the engine for
  the best fit. Each pocket of each item keeps its own rules (CDDA's
  pocket settings): allowed and blocked item kinds or categories, a
  priority, and "never fill on its own". An empty holster takes only what
  it was made for.
- **V3. Reach time.** Taking an item out or putting it in costs the
  pocket's reach (a new integer field, `reach_ap`, from CDDA's `moves`)
  plus a cost for each container it sits inside, plus the hands'
  encumbrance; a holster or sheath draws fast. This sits on the Sprint 4
  costs by size, weight and flags. Every button that moves an item shows
  its AP before you press it.
- **V4. Hands from the body plan.** Each `manipulate` part holds one item;
  the slot is the part's index, so a two-armed human has two hands, a
  drone one and a four-armed alien four. Grips: **one hand**; **two
  hands** (a two-handed item, or a one-handed item held in both for a
  better grip); **primary and off hand**, each holding its own item.
  Each being has a primary hand (data, right by default; ours). Any item
  can be held (a bag, a torch, a box in both arms); losing an arm drops
  what it held. Penalties and bonuses are integers, placeholders until
  play tunes them.
- **V5. Attacks per hand.** The attack list (Sprint 4's E1) reads every
  hand: each weapon's attacks, the off hand's at the off hand rule
  (question 2), a shield's block. The martial practice sprint's combos
  build on this.
- **V6. Wearing, better.** Sided items (`sided`) and change side, using
  the body plan's paired parts; putting on and taking off as activities
  whose time comes from the item (a riot suit takes several turns, a cap a
  moment), cancellable like CDDA's; the rule for putting something on
  under an outer layer (question 3); pocket contents add encumbrance by
  volume, as in CDDA.
- **V7. Loadouts.** Named sets of what each hand holds and where it goes
  when put away ("rifle ready", "knife and torch"). Switching runs one
  activity of all the moves, its total time shown first; bindable to a
  swipe key (question 4).
- **V8. One action list per item.** One function gives every verb an item
  offers here and now (wield, wear, take off, change side, put away, move
  to, drop, reload, unload, throw, ...), each with its AP or the reason it
  can't be done. The cards, the inventory and later the agents' minds
  read it. Verbs whose systems don't exist yet (eat, read, disassemble)
  appear when their sprint builds them.
- **V9. The body's state for the sheets.** Per part: HP and PDC, injuries,
  bleeding, encumbrance, what is worn on it by layer and what it holds;
  in the view snapshot so the sheets don't reach into the model.
- **V10. Tests.** Pocket choice and rules (a holster refuses a can; a
  priority pocket fills first), reach time grows with depth, a
  two-handed rifle refuses a being with one working arm, a four-armed
  being holds four items, sided items change side, a loadout's switch
  costs the sum of its moves, old saves lose no item.

### Interface (squared widgets; squared changes where they fall short)

- **U1. The inventory sheet.** A header of numbers: weight of the limit,
  volume of the room, longest item, holsters used. Then a tree: hands,
  each worn item, each of its pockets, the items in each, with counts and
  every container's fill (used of the room, by volume and weight, and the
  longest it takes); folds kept as you left them; never merged across
  pockets. A flat list by category with a filter is a second view. Built
  on squared's `Tree`; if its rows can't carry the fill numbers or
  buttons, that is a squared change.
- **U2. Move to.** Any item's card has Move to: a list of every pocket and
  hand that takes it, best first, each with its AP. Pickups go where the
  pocket rules say, and the message names the pocket (question 5).
- **U3. Two-pane transfer.** You on one side, the ground, a container or a
  vehicle's cargo on the other (CDDA's advanced inventory, sized for
  touch), opened from the inventory or by tapping a pile.
- **U4. Hands.** The wielded card (Sprint 4's I10) shows each hand and the
  grip; a tap swaps grip or hands, with its AP.
- **U5. The body view.** The body plan drawn as its parts; each part shows
  its layers worn, what it holds, its encumbrance and its injuries; a tap
  on a part opens its layers (the armour pane from I11). The same screen
  works for a dog or a drone.
- **U6. The conditions sheet.** From a tap on the status panel and the
  character sheet's Conditions tab: each part's HP and PDC as numbers, its
  injuries and bleeding, then every condition and effect with what it
  does and how long it lasts.
- **U7. The character sheet.** Tabs Stats (attributes and what they give,
  as numbers), Skills (the current hard-coded list with levels and rust),
  Traits, Conditions (U6), Inventory (U1), Body (U5). Proficiencies get a
  tab when practice comes (martial practice sprint).
- **U8. Item cards everywhere.** Each item is a squared Card with its
  actions from V8 as buttons, greyed with why; no row of letters.

## 4. Where each part goes

Current order: Sprint 4 (being fixed in its own thread), 5 (sqIDE runs the
game), then 9, 10, 11 (agents, VM, dialogue), then 6, 7, 8 (editors). The
proposed martial practice sprint sits after Sprint 5.

- **Now, a new sprint: "Inventory, equipment and the character sheet"**,
  tasks V1 to V10 and U1 to U8. Nothing in the current sprints fits:
  Sprint 5 is sqIDE, 9 to 11 are minds, 6 to 8 are editors. Our pick for
  its place: **right after Sprint 5, before the martial practice sprint**,
  because combos and off-hand attacks need hands (V4, V5), and before
  Sprint 9, because agents trade, steal and miss supplies (Sprint 9's own
  test: "one agent finds supplies missing"), which needs real pockets.
  Question 1.
- **Nothing goes into Sprint 4.** Its thread is building the costs by
  size and weight that V3 sits on; adding this would collide with it.
- **Waits for later sprints** ("Some will have to wait"):
  - Social sheet, relationships and factions: **Sprint 9** (the
    relationship graph).
  - Quests: no sprint yet; they come with dramas and authored events
    (systems 31 and 12), which no sprint holds.
  - Skills tab from the mined skills list: **Sprint 9** (data mining).
    This sprint shows the current skills.
  - Proficiencies and practice: **the martial practice sprint**.
  - Eat, read, mend, disassemble, view recipe: with their systems
    (food, books, crafting), which no sprint holds yet.
  - Item forms and pocket editing in sqIDE: **Sprint 7**.
  - Item pictures drawn for the inventory: **Sprint 8**.

## 5. Specs to write before any code

1. `docs/specs/items.md` version 2: places (V1), pockets by number and
   their rules (V2), reach time (V3), hands and grips (V4, V5), sides and
   wearing activities (V6), loadouts (V7), the action list (V8), the save
   migration.
2. `docs/specs/sheets.md` (new): the inventory sheet, Move to, the
   transfer pane, hands, the body view, the conditions sheet and the
   character sheet's tabs (U1 to U8), and the squared changes they need.

## 6. Questions for Jesse, one at a time

1. **Where the sprint goes.** Options: right after Sprint 5, before the
   martial practice sprint (our pick: combos need hands, agents need
   pockets); after the martial practice sprint; or after Sprint 9.
2. **The off hand.** Options: an off-hand weapon attacks at more AP and a
   small penalty unless the being has a two-weapon proficiency (our pick,
   placeholders); the off hand holds shields, torches and tools but
   doesn't attack until the martial practice sprint; or both hands equal
   for everyone.
3. **Putting on under an outer layer.** Options: the game takes the outer
   layer off, puts the new item on and the outer back, as one activity
   with its total time shown (our pick); allowed directly, as in CDDA; or
   refused until you take the outer layer off yourself.
4. **Loadouts.** Options: in this sprint (our pick: switching equipment
   is in his words); later, after play shows the need.
5. **Where pickups go.** Options: by the pocket rules and the best fit,
   the message naming the pocket, asking only when nothing fits (our
   pick); or always ask.
