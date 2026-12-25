# Plan: inventory, equipment and the character sheets

Status: building, 2026-12-25 (Jesse: "More game in the engine"). The
engine part (V1 to V10) is built; gap decisions in
[inventory-decisions.md](inventory-decisions.md). Placed right after
Sprint 5, all questions answered (section 6), both specs accepted:
[../specs/items.md](../specs/items.md) version 2 and
[../specs/sheets.md](../specs/sheets.md) version 1. The code waits for the
sprint and Jesse's go-ahead.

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

- 2026-12-24 19:53, answering where the sprint goes: "I like your
  suggestions." Then, on hands: "I meant some items need to be wielded in
  two hands, but could be moved to an offhand while the agents opens a
  door. So an agent cought on the same turn by a trap has the appropriate
  state. and likewise an agent can wield a flashlight in one hand and a
  short pipe in another. Stuff like that. Also punch and kicks can be
  combined left + right. So the flashlight or smart phone in an agents
  offhand can be damaged when appropriate." And: "A rifle could generally
  require two hands but be used with only the primary But what they can
  threaten a hit drops. their effective range drops. atuff like that."
- 2026-12-24 19:54, on a summary of that answer: "its an ok summary, but
  the way items work will need to be tuned as we get to the appropriate
  sprint." So everything below about how items behave (grips, penalties,
  reach times, what breaks) is a starting design to build and play, then
  tune in the sprint, not fixed rules.
  We read "I like your suggestions" as yes to the place we picked (right
  after Sprint 5) and to section 4's other placements; it came as the
  answer to that one question, so questions 2 to 5 stay open.

### How we read them (ours, to check)

- "wielding weapons in one two or primary and offhand": settled by his
  19:53 answer: grips change during play (a two-handed item shifted to
  the off hand to open a door), each hand can hold its own thing (a
  flashlight and a short pipe), and a two-handed weapon can be used in
  the primary alone, worse (task V4).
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
  drone one and a four-armed alien four. Each being has a primary hand
  (data, right by default; ours). Any item can be held (a bag, a torch, a
  box in both arms); losing an arm drops what it held. Grips:
  - **one hand**, in the primary or the off hand: each hand its own thing
    (his example: a flashlight in one, a short pipe in the other);
  - **two hands**: a two-handed item, or a one-handed item held in both
    for a better grip;
  - **two-handed item in one hand** (his rifle): allowed, at a cost. The
    item's data says how much its threat and range drop when held in one
    hand (ours: a `one_hand` block in the `wield` role with integer
    penalties, placeholders until play).
  - **The grip is real state, changed by acts** (his door example): to
    open a door with a rifle in both hands, the being first shifts the
    rifle to one hand (an act with its own AP), opens the door, and shifts
    back. Between the acts the rifle is held one-handed, so a trap sprung
    in that moment, or an attack, meets that state: fewer hands to react,
    the rifle at its one-hand penalty (ours: the shift happens on its own
    when an act needs a free hand, its AP added to the act's, and the
    regrip is a separate act the being makes after, or that the player can
    skip).
  Penalties and bonuses are integers, placeholders until play tunes them.
- **V5. Attacks per hand.** The attack list (Sprint 4's E1) reads every
  hand: each held weapon's attacks, fists and kicks from either side, a
  shield's block. Left and right blows can follow each other (his words:
  "punch and kicks can be combined left + right"); the martial practice
  sprint's combos build on this. How an off-hand weapon compares with the
  same weapon in the primary, his answer to question 2: an off-hand
  weapon works worse (accuracy and AP, placeholders) unless the being
  has the proficiency for it or an **ambidextrous** trait (a new trait
  in the short fixed list); light weapons lose less in the off hand;
  weapons and gear made for the off hand (a parrying dagger, a buckler, a
  tactical light) cut the penalty. Fists and kicks are the same on both
  sides. Item data gets an `off_hand` block in the `wield` role (ours:
  integer penalty cuts).
- **V5b. What is held can be hit.** A held item takes hits as worn armour
  does, by the part holding it (his words: "the flashlight or smart phone
  in an agents offhand can be damaged when appropriate"): a blow or a fall
  on that arm can damage it, a sensitive item (a phone) breaks past its
  DR (damage.md), and a parry or block with it damages it too (ours for
  when: a hit on the holding arm checks the held item first, by its
  share of the part, as coverage does).
- **V6. Wearing, better.** Sided items (`sided`) and change side, using
  the body plan's paired parts; putting on and taking off as activities
  whose time comes from the item (a riot suit takes several turns, a cap a
  moment), cancellable like CDDA's; putting something on under an outer
  layer takes the outer off and back on as one activity, its total time
  shown first (his answer to question 3; cancelled halfway, what is off
  stays off, ours); pocket contents add encumbrance by
  volume, as in CDDA.
- **V7. Loadouts.** Named sets of what each hand holds and where it goes
  when put away ("rifle ready", "knife and torch"). Switching runs one
  activity of all the moves, its total time shown first; bindable to a
  swipe key. In this sprint (his answer to question 4).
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
  costs the sum of its moves, old saves lose no item; a rifle shifted to
  one hand to open a door is still one-handed when a trap fires before the
  regrip; a phone in the off hand breaks when that arm takes a hard hit.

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

1. **Where the sprint goes.** Answered 2026-12-24 19:53: "I like your
   suggestions": right after Sprint 5, before the martial practice
   sprint.
2. **An off-hand weapon.** Answered 2026-12-24 19:56: "worse unless
   proficiency or ambidextrous trait. Light weapons function a little
   better in the offhand. And weapons and gear designed to work in the
   offhand reduce penalties to the action." Asked whether "a little
   better" means a smaller off-hand penalty than heavier weapons get or
   better than in the primary hand, he picked "Smaller penalty" (19:56).
3. **Putting on under an outer layer.** Answered 2026-12-24 19:57:
   "Game handles it": the game takes the outer layer off, puts the new
   item on and the outer back on, as one activity with its total time
   shown first.
4. **Loadouts.** Answered 2026-12-24 19:58: "This sprint" (V7).
5. **Where pickups go.** Answered 2026-12-24 19:59: "Best fit".

All five answered. The two specs of section 5 are drafted (items.md
version 2, sheets.md version 1). items.md version 2 accepted 2026-12-24
20:02 ("Accept"); sheets.md version 1 accepted 20:03 ("Accept").
