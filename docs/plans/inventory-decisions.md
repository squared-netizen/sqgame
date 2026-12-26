# Inventory, equipment and sheets build: gap decisions

Decisions made while building the inventory, equipment and character
sheet sprint from its accepted specs ([../specs/items.md](../specs/items.md)
version 2, [../specs/sheets.md](../specs/sheets.md) version 1, the plan
[inventory-and-sheets.md](inventory-and-sheets.md)), where a spec left a
choice open or the code showed a better way. Numbered from 101, leaving
85 to 100 to Sprint 5's list, still being written beside this one. Each
is ours unless a quote says otherwise; any of them changes on Jesse's
word. Jesse, 2026-12-24: "the way items work will need to be tuned as we
get to the appropriate sprint", so every number is a placeholder.

## Engine

101. **Hands are part indices; the grip is one more byte.** An item in a
     hand is at `Location{wielded, being, slot: the hand's part}`; held in
     both, the `Item` component's new `second` byte names the other hand
     (255: none). Moving out of the hands clears it. The grip follows:
     one hand, both hands, or two-handed in one (a two-handed item with no
     second hand).
102. **Anything spawned "wielded" lands in a real hand.** A slot that is no
     hand of the holder (version 1 always wrote 0, the torso) means the
     primary, else a free hand; a two-handed item takes a second free hand
     too. Sites, the `give` command and the tests all go through it.
103. **The entity store is version 2**, read alongside version 1. New
     sections: `grip` (the second hand), `pocket_rules`, `hands` (primary
     override, ambidextrous, loadouts) and `plan` (a planned activity's
     moves). Version 1 stores load as they are; the one-place rule then
     settles them (104).
104. **The one-place rule runs on every load and every new site**
     (`settle_loose`): an item a being carries loose goes to the best
     pocket, else a free hand, else the ground at its cell, biggest first;
     a held item at a slot that is no hand moves into one. Loading a save
     reports each move as a line (`Session::load_notes`), as items.md
     section 12 asks; there was no load log, so the player's log shows
     them. Run again on a settled game it moves nothing.
105. **Best fit sorts by priority, reach, room left, pocket number, then
     the container's world id**, so the same state always picks the same
     pocket even between two identical bags. Hands come after every
     pocket.
106. **What a holster takes**: `item_kinds` (record ids) and `categories`
     are limits, not rules; a holster, a plate pocket and a magazine well
     hold one thing each. Magazines take rounds only by reloading, never
     by Move to. An item record gets an optional `category` (data), else
     one from its roles: ammo, gun, weapon, clothing, container, other.
     Pocket rules' allow and block lists match a record id or a category.
107. **Reach by type**: holster 20, a pocket 50, a container pocket of 10
     litres or more (a pack's main compartment) 100, unless the record
     sets `reach_ap`. The hands' encumbrance adds the sum of the
     encumbrance on every hand.
108. **The shift's 10 AP can run into debt**, as a step's can: a door costs
     100, the whole turn, so with a rifle in both hands opening it costs
     110 and the last 10 come off the next turn. The hands-full surcharge
     on a pick up (Sprint 4's +15) isn't charged when the shift is what
     frees the hand.
109. **The shift keeps the primary.** A two-handed item shifted to one hand
     stays in whichever of its two hands works as the primary, so it can
     still be used (two-handed in one is primary only).
110. **Opening and closing don't need a free hand otherwise.** A hand that
     holds a one-handed thing still pushes a door; only a two-handed item
     in both hands is shifted (items.md section 6 names that case).
111. **Put away never goes to another hand.** `unwield` takes the best
     pocket (rules apply) and is refused "nowhere to put it" when none
     fits. Take off and unload go best pocket, else a free hand, else the
     ground at the feet.
112. **Wearing from your own feet.** A layer taken off with nowhere to put
     it (the hands full) lies at the wearer's feet, and putting on can take
     an item from there, so a cancelled layering activity can be finished
     and nothing is stranded.
113. **Putting on under a layer is always a plan**: every worn item of a
     higher layer that shares a part comes off outermost first, the new
     item goes on, and they go back innermost first; it runs at once when
     the turn's points cover it, else as an activity. Its moves happen as
     their points are spent, so cancelling leaves what is done done. The
     same machinery runs take off and a loadout's switch.
114. **Don and doff times**: the record's `don_ap` and `doff_ap` when it
     sets them; otherwise Sprint 4's cost from size, mass and layer (what
     Jesse has played), not the spec's 25 a part plus 10 a kilogram. The
     test riot suit sets 600 and 300.
115. **Grip terms**: a one-handed item held in both gets +1 accuracy; a
     two-handed item in one hand loses its `one_hand` terms (defaults:
     accuracy 2, 20 AP; a rifle in the test data also loses 15 tiles of
     range increment). The off hand: accuracy -2 and AP +20%, or -1 and
     +10% for a `light` item, cut by the item's `off_hand` block, none for
     the new off-hand proficiency or an ambidextrous being. Natural
     attacks (fists, kicks) are the same on both sides.
116. **Ambidextrous is a species field and a being's flag** (in its Hands
     state), not a personality trait, as items.md section 6 says.
117. **Attacks name their hand.** A maneuver carries `hand`: that hand's
     weapon, or its own blow when it holds nothing; -1 is the primary's
     weapon as before. The attack's AP and reach follow the hand's grip
     terms; a fired gun loses accuracy and range increment the same way.
118. **Held items take hits by a 300 per-mille share** of the arm, before
     worn armour, by the point-for-point rule: a fist (PV 0) never gets
     past a phone's glass (DR 1), a cut does. A lost hand drops what it
     held after every hit. There is no block or parry reaction yet, and no
     fall damage, so neither damages held items yet; they come with the
     martial practice sprint and with falling.
119. **Agents regrip first.** A mind whose two-handed item sits in one hand
     regrips before anything else when a hand is free and it has the
     points. The player regrips on the Hands view (or skips it).
120. **A loadout saves what each hand holds and the grip**; its `put_away`
     list starts empty, so items the switch takes out of the hands go by
     best fit. Switching is refused "nowhere to put it" when something in
     hand fits nowhere (the spec's shape is kept for when the player sets
     homes). Switching runs the plan of 113.
121. **The action list and the views live in `sqgame.equipment`**:
     `item_actions`, `move_to_spots`, the loadouts, pocket rules,
     `inventory_rows`, `inventory_totals` and `body_state`. The plan's V9
     ("in the view snapshot") is met by these plain values, which the
     player's model turns into its info text; the binary view snapshot is
     for the map and stays as it is.
122. **A part's HP and PDC on the sheets are its share of the pools by its
     size**: damage.md keeps HP and PDC per creature, not per part, so the
     body tab shows each part's share, its injuries and its state.
123. **The body figure's places come from the plan**: the root in the
     middle, parts that walk below, parts that think or see above, left
     and right by the part's name. Any plan draws: a dog, a drone, the new
     four-armed test frame.

## Test data

124. **New test items** in the colony universe: cargo trousers (four
     pockets), a tool belt (a knife sheath, a pistol holster, a pouch), a
     backpack, an undershirt, a riot suit, a sided wristwatch, a phone
     (sensitive), a tactical flashlight and a parrying dagger (made for
     the off hand), a short pipe, a can of beans. The small bag is now
     worn strapped (coverage 0) so it can go back on. Body plans pair
     their limbs and name the primary hand; a four-armed loader frame and
     species test four hands.
125. **The test compound's player character starts with pockets**: cargo
     trousers and the tool belt worn, a flashlight and a phone stowed by
     best fit, beside the jacket, the bag and the pipe; the shirt, watch,
     backpack, riot suit, can, dagger and short pipe lie by the first aid
     kit.

## The sheets in the player

126. **The character drawer's six tabs**, as sheets.md section 1 orders
     them: Inventory, Body, Conditions, Stats, Skills, Traits. The status
     panel opens Conditions, the wielded card opens the Hands view, swipe
     key 3 and `inventory` open the tree. New screen names for the model
     and tests: `hands`, `ground`, `body`, `conditions`, `stats`,
     `skills`, `traits`.
127. **The Inventory tab's four views** are buttons under its numbers:
     Tree, List (items only, a filter field, each line saying where the
     item is), Hands, Ground. The view shown reads in brackets ("[Tree]"),
     so it does not rest on colour alone.
128. **A tree row's numbers go on its second line**: squared's Tree got a
     detail line (squared PR 299, `set_detail_lines`) instead of a
     right-aligned column, so the fill and reach never cut a pocket's
     name on a phone.
129. **A tap on a leaf opens its card; a tap on a branch folds it; a hold
     on any row opens its card** (a pocket: its rules). squared's Tree
     folds a branch on a tap, and a container is both an item and a
     branch, so the hold is the way to its card.
130. **Folds are kept while the app runs, not in the save** (the spec said
     saved, ours). A fold is a view setting, and the save format stays as
     it is; to save them is a small change later if wanted.
131. **An item card is a squared Sheet** at the screen's foot: its facts
     as copyable text, then one button an action with its AP, then Move
     to and Close. An action that can't be done now is greyed and its
     button reads why ("Wield · no free hand"), so the reason needs no
     tap.
132. **Move to lists every spot as a button** with its AP and the room
     left there, best fit first; a tap moves the item. Spots it can't go
     to are not listed (the engine's best fit already leaves them out).
133. **A pocket's Rules sheet** has three fields (priority, the kinds it
     takes, the kinds it never takes, commas between) and Save or "Save,
     by hand only". Chips for the kinds wait until the categories list is
     mined (Sprint 9's data task); the fields start empty, not with the
     pocket's rule as it stands.
134. **The Hands view** is a card a hand (its item, grip and any
     off-hand terms in numbers) and the item's hand buttons under it,
     each with its AP; then each loadout as a card with Switch (its AP),
     Rename and Delete, and "Save what I hold as a loadout", which asks a
     name. A loadout's name may have spaces. Binding a loadout to a swipe
     key waits for the key settings' next change.
135. **The Ground view stands in for the two-pane transfer pane for
     now**: a 3 by 3 pad picks the cell (Here is the player character's
     own), and each thing lying there is a card that opens its item card
     (Pick up and the rest are its actions). The side-by-side split
     (sheets.md, S3) and the map pile's Transfer button come with the
     look pane's next change.
136. **The armour card still opens Sprint 4's armour pane**, which shows
     every piece and each piece's details as Jesse asked on Dec 24; the
     Body tab reaches the same layers part by part, and a layer's button
     opens its item's card.
137. **The Body tab is a grid of cards** placed by the plan's row and
     column (decision 123): each with HP and PDC of full, encumbrance,
     what the hand holds, broken or severed, and injuries. A tap lists
     its layers and injuries.
138. **Conditions** shows the pools, each part's HP and PDC with its
     injuries, then every condition with its stacks, what it does and how
     long it lasts; **Stats** each score, modifier and potential, then the
     derived numbers; **Skills** each with its level and days unused;
     **Traits** the personality traits, ambidextrous and the off-hand and
     combat reflexes proficiencies.
139. **What loading fixed in an older save is the log's first lines**
     (decision 104's notes), so a player sees where the pipe that was
     "wielded" in no hand went.
