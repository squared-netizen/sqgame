# Jesse's interface suggestions, 2026-12-24

Status: task list, waiting on Jesse's answers to the questions in
section 4. No code until they are answered (his words: "I'll answer your
next question after these have been worked into a sprint as tasks and
ive been presented with any clarifying questions").

Sources: his message of 2026-12-24 (quoted in section 1), and what it
changes in [../specs/hud.md](../specs/hud.md),
[../specs/verbs.md](../specs/verbs.md),
[../specs/resolution.md](../specs/resolution.md) (section 6),
[../specs/attributes.md](../specs/attributes.md) (action points) and
[../specs/skills.md](../specs/skills.md) (proficiencies).

## 1. His words

- "The combat actions should be hidden behind he attack option. Fire,
  power-attack, leepkick, etc. should be hidden behine the attack button.
  What the options the user is presented with depends on what the pc has
  equiped, what stance they are in etc."
- "attack, inspect, fire provide a targeting square but no good means of
  moving it around. I think it should repurpose the movepad. once an
  attack, fire, inspect action is taken then the pad then moves the
  targeting square around. Peek should work in a similar manner. if the pc
  changes their mind and wants to move instead the button should toggle.
  taking on back to a move pad."
- "Attacks and stances can be rearranged and hidden (so a long game with a
  lot of opens doesnt clutter the interface) and during a training
  activity the agent can combine and recombine combat maneuvers, like
  neovim ex keys into combos. they can go until their ap limit. This is
  also determined by whether the agent is trained in an attack. for
  example a kick attack is trained. and an untrained unarmed proficiency
  can result in a hand wound or injury (power attack a steel plate for with
  no gloves). Untained attacks cannot become combos, but a being can do
  one after another upto their limit. An average person can throw attempt
  3 or 4 punches per turn, but without training they cannot add karate
  punch or elbow, uppercut, jab."
- "Ap should be displayed, maybe under the clock. which should go to a
  calander not the map."
- "HP, stamina, etc should be in numbers. Takes less room. And the values
  should show both ph, pdc. and when armors equiped sdc and dr. Wielded
  items (like weapons) should put a little window like the inspect window
  on the screen. Its ok if the insoect window covers it, becuase its
  temporary."
- "Asnfor the attack options i was thinking they cover the button that
  initiated them. So interaction options."
- "Maybe when the inspect windownis up in and points at a tile with
  interaction options those options can be present under the tile /
  objects description. I see that things like atairs are presented on the
  inspect screen as buttons, we can usr sqFiles cards instead with the
  same effect as in swFiles and settings. One can press the small bottons
  as shortcuts (these need to be made 25% larger) or just tap the card,
  say stairs and optiona appear. Run up sairs, sneak up stairs, etc. A
  door, peek under door, inspect features (another inspiration action but
  one with an ap cost)."

## 1b. His answers, 2026-12-24 17:30

- "the messages and the console need work. I cant scroll on the console,
  and the messages are truncated. This is a hard no for me. no text in the
  game may be unreadable." So task T0 comes first.
- "All values like costs are temporary places holders. even an untrained
  combatant can throw more then 1 punch a sec." Question 2 is dropped; E2
  lowers the fist's placeholder cost.
- "Yes, i dont know where the bars came from but i always wanted
  numbers." I6 stands. (The bars were ours, in hud.md's table.)
- "We dont want to cover the wait button as that is a tactical choice. We
  cover the interact slidekey with a small attack window that allows us to
  attack, react when attacked, etc. its ok if it covers a bit to the left,
  as their is some open space there that doesnt cover anything. The other
  buttons will be more difficult but i expect the interact button to need
  the most care. the social actions will likely be large dialogs that
  cover the center screen." So the pad's centre stays wait, and I2's
  options open in a small attack window over the interact key (key 1),
  spilling left into the open space. Whether that window also confirms an
  aimed target is the new question 1.

## 1c. More answers, 2026-12-24 17:32 to 17:43

- Confirming a target: "Tap the attack" (after a plainer re-ask): aim
  with the pad, then tapping an attack in the attack window throws it at
  the aimed cell at once.
- DR: "Maybe we add a small card like the wielded items but for armor and
  it should all of them. That way it doesnt clutter the stats pane." Then
  "the sdc and er should also be there", and "tapping on it should show
  all the layers and their stats and tapping on a layer should give the
  detailed flags and stuff like cdda." So I6 keeps HP, PDC, Stamina,
  Focus and Energy, and a new I11 holds the armour.
- Kick: "Anyone can attempt a plain untrained kick, but the power just
  isnt there. 6 instead of 8 and it costs more." then "plus the wound
  chance". Read: more AP than a trained kick (asked; not yet answered).
- Training: "I meant them as in CDDA. The agent can learn and train new
  skills and proficiencies. So a new name? Practice tagged by proficiency
  group?" So the docs call it **practice**, tagged by proficiency group,
  apart from Sprint 10's training of minds. His data-mining sprint (skills
  and proficiencies mined from the Occupational Outlook Handbook and other
  games) goes into the plan through the Sprint 5 plan's task.

## 2. Where each part goes (ours; the order is his to change)

- **Interface (tasks I1 to I10): Sprint 4**, as its remaining step, "a
  usable interface" (his focus on 2026-12-24: "getting the engine stable,
  and the interface useable"). Repos: sqgame, squared (the card's small
  buttons, task I8).
- **Engine, small (tasks E1 to E3): Sprint 4 too**, because the attack
  menu needs them: what attacks a being has from its equipment and stance,
  and what an unarmed blow costs.
- **Engine, larger (tasks M1 to M6): a new sprint, "Martial training and
  combos"**, with a spec written and accepted first, as every sprint has.
  It needs trained maneuvers as records, a training activity, combos, and
  injury from untrained blows. We place it after Sprint 5 (sqIDE runs the
  game, already being planned) and before Sprint 6; he may move it.

## 3. The tasks

### First: no unreadable text (Sprint 4)

- **T0. Every text readable.** Done 2026-12-24 (squared 289, sqgame's
  readable-text PR): a drag scrolls the console back (squared's
  `CellView::set_on_scroll`), the foot row says how many newer rows are
  below, and a command run returns to the newest; messages and the
  target banner wrap onto as many lines as they need (no "..." anywhere);
  the log panel shows only whole lines, the newest that fit, the full log
  a tap away; the New game, Load and Cartridges lists are squared Cards in
  a scroll, every row reachable and wrapped. Still to do: a test that
  walks every text widget at the smallest zoom and fails on clipped text.

### Interface (Sprint 4)

- **I1. One attack button.** Done 2026-12-24: fire, power attack, aim and
  stance left key 1's swipes; Attack opens the window (I2). Fire, power attack, leap kick and every other
  combat act move behind a single Attack key binding. Pressing it opens
  the attack options (I2). The other keys' swipes that held combat acts
  (`fire`, `power_attack`, `aim`, `stance` in `modes.json`) are freed.
- **I2. The attack window over the interact key.** Done 2026-12-24 for
  attacks: a button an attack with its AP (a blocked one plain, with
  why), a Close button back to the pad (it read "Move" until Jesse's play
  of 2026-12-24: "there is no way to close the attack context menu"); a
  long line is drawn smaller to fit, and a long press shows all of it
  (squared's Button shrink and tooltip); reactions come with M1. A small window opens
  over key 1 (interact), and may spill left into the open space beside
  it; it never covers the pad, so wait stays one tap away. It holds the
  attacks (from E1) and, when the player character is attacked, the
  reactions (dodge, roll with it, counter; resolution.md, section 6). The
  other keys get their own windows later; social acts become large dialogs
  over the centre of the screen.
- **I3. Rearrange and hide attacks and stances.** Done 2026-12-24: the
  stances are lines in the attack window too (the one now marked);
  Arrange lists every line with Up, Down and Hide or Show, and the order
  and hidden lines are saved with the game (entities/attack_view.txt). A list in the attack
  options (and in Settings) where the player orders the options and hides
  some, saved with the character (ours: per character, since each has
  different attacks).
- **I4. Targeting on the move pad.** Done 2026-12-24 for attacks: a red
  target square starts on the nearest foe in reach (else the cell faced);
  the pad moves it, the centre still waits, a tap on the map puts it
  there; "Tap the attack" throws at it, and the window stays for the next
  blow. Attack, fire, inspect and peek turn
  the touch pad into a target mover: each press moves the target square
  one cell, holding repeats. Confirming and going back to moving are
  question 1.
- **I5. Peek the same way.** Done 2026-12-24: Look opens the window
  ("Peek: press a way on the pad"); a press peeks that way (25 AP), the
  window stays; Inspect opens it too, and the pad moves the looked-at
  cell with the look pane following. Peek takes a direction from the pad, then
  shows what the player character would see from there (verbs.md: 25 AP).
- **I6. Numbers, not bars.** Done 2026-12-24: two columns, current/full,
  a pool at a third or less in red; the panel grows as its numbers need. The status panel shows HP and PDC, Stamina,
  Focus and Energy as numbers, current over maximum; with armour worn,
  its SDC and DR too (which DR is question 3). Replaces hud.md's bars.
- **I7. Action points under the clock.** Done 2026-12-24: "AP 70 of
  100" under the date (debt in red), and the tap opens a Calendar pane
  (today, its part of the day, its week of seven days counted from day 1,
  since the universe has no months yet). The top centre panel shows the
  date, the time and the action points left this turn under it. Tapping
  it opens a calendar, not the map (the minimap still opens the map). The
  calendar's contents (ours, Sprint 4): the month of the game's date, the
  day marked; events come with the agent sprints.
- **I8. Inspect cards with actions (squared).** Done 2026-12-24 (squared
  `Card::set_actions`): each card carries its buttons, drawn as squared's
  default button and at least the touch size high (48 units; the 25%
  larger he asked for, from about 38): a being's Attack (opens the attack
  window on it) and Inspect features; an item's Pick up; a cell's Open,
  Close, Peek (beside it), Go up and Run up (stairs; walking onto them
  climbs), Go down, Run down, Go here; and Inspect features on every
  card. Sneak waits for the stealth review (no sneaking yet). A tap on
  the card itself still shows its description. The look pane's cards
  carry the thing's interaction options: small buttons on the card are
  shortcuts (25% larger than squared's small buttons now), and tapping
  the card shows every option under its description, as sqFiles' and
  Settings' cards do. Stairs: go up, run up, sneak up. A door: open,
  close, peek under the door, inspect its features. squared's `Card` has
  no buttons yet, so this is a squared change first.
- **I9. Inspect features: a second inspect with a cost.** Done
  2026-12-24: the inspect verb with param 1 costs 100 AP; its description
  shows as a message. "inspect
  features (another inspection action but one with an ap cost)": a close
  look that costs AP and tells more (ours: 100 AP, the inspect verb's
  skill knowledge, verbs.md). The free look stays free.
- **I11. Armour card.** Done 2026-12-24: the card lists each piece worn
  with its SDC, DR and ER above zero; a tap opens the Armour pane, a card
  a piece; a tap on a piece shows every DR and ER, what it covers, its
  coverage, encumbrance and description, and a second tap folds it. A small card like I10 for the armour worn: every
  DR and ER value and the armour's SDC. A tap lists every layer with its
  stats; a tap on a layer shows its full details and flags, as CDDA's
  armour screen does.
- **I10. Wielded item window.** Done 2026-12-24: a squared Card under the
  status (the look pane opens over it): name, picture, what it hits for
  and its AP, rounds loaded, its SDC. A small panel like the look pane shows the
  wielded item(s): name, picture, loaded rounds or condition (ours). The
  look pane may cover it while open.

### Engine, small (Sprint 4)

- **E1. A being's attack list.** Done 2026-12-24 (`attack_options` in
  actions.cppm; a maneuver may name a natural attack, so a kick works
  with a pipe in hand). From its natural weapons (species), the
  wielded item, its stance and the maneuvers it knows: each attack with
  its AP cost, and greyed with the reason when it can't be done (no ammo,
  out of reach). The HUD's attack options (I2) read it.
- **E2. Unarmed costs.** Placeholders, all of them (his words), but "even
  an untrained combatant can throw more then 1 punch a sec": the fist's
  placeholder drops from 100 AP to 30 (three a turn for an average person;
  ours), the kick from 120 to 45, the bite from 90 to 30.
- **E3. Untrained blows one after another.** Any being may repeat an
  untrained attack until its AP runs out; only trained ones join combos
  (M3). This is already how AP works once E2 lowers the cost.

### Engine, larger (new sprint: martial training and combos)

- **M1. Maneuvers as records** (kind `maneuver`): karate punch, elbow,
  uppercut, jab, leap kick, kick and the existing called attack, feint,
  disarm, trip (resolution.md, section 6); each with the proficiency it
  needs, AP cost, term and effect.
- **M2. Trained or untrained.** A maneuver the being lacks the
  proficiency for can't be used ("without training they cannot add karate
  punch or elbow"); a plain punch or kick is always there. An untrained
  kick does 6 damage instead of 8, costs more AP, and can wound the kicker
  (his answer; placeholders).
- **M3. Combos.** A sequence of trained maneuvers, up to the being's AP,
  built and rebuilt in **practice** (his name: CDDA's kind of training,
  tagged by proficiency group) "like neovim ex keys" (our reading: a short
  typed or chosen string of maneuvers, saved and named, then used as one
  attack). Practice takes game time and raises the proficiencies.
- **M4. Injury from untrained blows.** An untrained unarmed blow at a
  hard target can hurt the attacker ("power attack a steel plate with no
  gloves"): our first rule, the target's DR above the blow's PV wounds
  the striking part, and gloves or the proficiency prevent it.
- **M5. The attack options learn combos.** Combos show in the attack
  options with the maneuvers (I2), rearranged and hidden the same way
  (I3).
- **M6. Tests.** A trained being's combo spends AP in order and stops at
  the limit; an untrained one can't use a trained maneuver; a bare fist on
  steel wounds the hand, a gloved one doesn't.

## 4. Questions for Jesse, one at a time

1. **Confirming a target** (asked 17:19; he ruled out the pad's centre,
   "a tactical choice"). Asked again 17:35: does picking an attack in the
   attack window strike the cell the target square is on? Options: yes,
   aim with the pad and then tap the attack (our pick); a tap on the
   target cell confirms; or the interact key's tap confirms.
   Answered: "Tap the attack".
2. Dropped: costs are placeholders (his answer).
3. Answered: an armour card (I11).
4. Answered: anyone can kick; untrained is weaker, costs more, can wound.
5. Answered: "practice", as CDDA's training, tagged by proficiency group.
6. **Which "stairs as buttons"?** The look pane shows each thing as a card
   already; we read his note as the stairs' actions being separate buttons
   elsewhere (the swipe keys). A screenshot or a word on where he saw them
   settles it.

## 5. Clashes with earlier decisions

- hud.md (accepted 2026-12-23) shows the status as bars; I6 replaces them
  with numbers (his newer words win).
- hud.md, section 6: the same key's tap confirms a target; I4 needs
  another way (question 1).
- verbs.md and the species file: a fist at 100 AP gives one punch a turn;
  costs are placeholders and E2 lowers them (his answer).
- hud.md's top centre panel is the compass, and a tap opens the full map;
  I7 makes it the clock with AP, and the tap opens a calendar.

## 6. From Jesse's play, 2026-12-24 (evening)

His words: "There need to be a quit to title button in the in game
settings. plus when one goes to settings in the game it should go first to
the apps settings." "The pad is far too sensitive. It jerks and is hard to
navigate with, and likewise its almost impossible to wait. increase the
dead zone by a lot." "there is no way to close the attack context menu.
Also the text should resize and become smaller or it should allow me to
long press to see the full text. Either or should be fine."

- Settings opened from play shows Quit to title first; the game's section
  comes before squared's (squared PR 294: `Settings::set_actions`,
  `set_app_first`).
- The pad's dead zone is 0.45 of its travel (was squared's 0.1), and a
  direction holds a quarter slice past its edge (squared 294).
- The attack window: Close, and shrinking text with a long-press tooltip.
- The clock shows seconds (a turn is one second); a closed door says "the
  door is closed: open it first".
- Action costs, his answer: "Use CDDA as an example. Putting on a full riot
  suit should be more an activity then an action, taking several turns.
  But picking up an item should take reasonable time based on its size,
  weight, and maybe flags like slippery, extremely small, etc. So picking up
  a pipe should take less than turn." Next on the list (E4).
- "The log stopped after the allocation fix" (the messages at the top
  left): not reproduced; player_test now checks the panel shows the newest
  line after an attack and after a long fight.
