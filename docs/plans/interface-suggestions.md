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

### Interface (Sprint 4)

- **I1. One attack button.** Fire, power attack, leap kick and every other
  combat act move behind a single Attack key binding. Pressing it opens
  the attack options (I2). The other keys' swipes that held combat acts
  (`fire`, `power_attack`, `aim`, `stance` in `modes.json`) are freed.
- **I2. Attack options cover their key.** The options open over the key
  that was pressed ("they cover the button that initiated them"), drawn
  as the key's swipe labels are when held (hud.md, section 3), one swipe
  or tap per option. Which options show comes from E1. More than nine
  options page with a swipe (ours).
- **I3. Rearrange and hide attacks and stances.** A list in the attack
  options (and in Settings) where the player orders the options and hides
  some, saved with the character (ours: per character, since each has
  different attacks).
- **I4. Targeting on the move pad.** Attack, fire, inspect and peek turn
  the touch pad into a target mover: each press moves the target square
  one cell, holding repeats. Confirming and going back to moving are
  question 1.
- **I5. Peek the same way.** Peek takes a direction from the pad, then
  shows what the player character would see from there (verbs.md: 25 AP).
- **I6. Numbers, not bars.** The status panel shows HP and PDC, Stamina,
  Focus and Energy as numbers, current over maximum; with armour worn,
  its SDC and DR too (which DR is question 3). Replaces hud.md's bars.
- **I7. Action points under the clock.** The top centre panel shows the
  date, the time and the action points left this turn under it. Tapping
  it opens a calendar, not the map (the minimap still opens the map). The
  calendar's contents (ours, Sprint 4): the month of the game's date, the
  day marked; events come with the agent sprints.
- **I8. Inspect cards with actions (squared).** The look pane's cards
  carry the thing's interaction options: small buttons on the card are
  shortcuts (25% larger than squared's small buttons now), and tapping
  the card shows every option under its description, as sqFiles' and
  Settings' cards do. Stairs: go up, run up, sneak up. A door: open,
  close, peek under the door, inspect its features. squared's `Card` has
  no buttons yet, so this is a squared change first.
- **I9. Inspect features: a second inspect with a cost.** "inspect
  features (another inspection action but one with an ap cost)": a close
  look that costs AP and tells more (ours: 100 AP, the inspect verb's
  skill knowledge, verbs.md). The free look stays free.
- **I10. Wielded item window.** A small panel like the look pane shows the
  wielded item(s): name, picture, loaded rounds or condition (ours). The
  look pane may cover it while open.

### Engine, small (Sprint 4)

- **E1. A being's attack list.** From its natural weapons (species), the
  wielded item, its stance and the maneuvers it knows: each attack with
  its AP cost, and greyed with the reason when it can't be done (no ammo,
  out of reach). The HUD's attack options (I2) read it.
- **E2. Unarmed costs.** An average person attempts 3 or 4 punches a turn
  (his words); today a fist costs 100 AP of an average 100 (one punch a
  turn). Question 2.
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
  punch or elbow"); a plain punch or kick is always there. Whether a plain
  kick needs training is question 4.
- **M3. Combos.** A sequence of trained maneuvers, up to the being's AP,
  built and rebuilt in a training activity "like neovim ex keys"
  (our reading: a short typed or chosen string of maneuvers, saved and
  named, then used as one attack). The training activity takes game time
  and practises the proficiencies.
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

1. **Confirming a target.** Today the same key's tap confirms (hud.md,
   section 6). He says the button toggles back to moving, so something
   else must confirm. Options: the pad's centre confirms (our pick:
   the thumb is already on the pad, and in moving its centre is "wait");
   the target cell's tap on the map confirms; or a Confirm button
   appears over the key.
2. **What a punch costs.** "3 or 4 punches per turn" for an average person
   means 25 to 33 AP a punch (100 AP a turn, attributes.md); today it is
   100. Is a kick then about double (his kick is "double a punch" in
   damage, 2026-12-23), and do weapons scale the same way?
3. **Which DR to show** with armour worn: DR is per damage type
   (damage.md), so several numbers. Options: the armour's lowest DR, or
   bash, cut and stab, or one row per worn armour.
4. **Is a plain kick trained?** "a kick attack is trained" can mean every
   kick needs training, or that a kick is an example of a trained attack
   (a karate kick) while a plain kick is not. The species file gives every
   human a kick today.
5. **"Training" means two things in the plan.** Sprint 10's training
   teaches minds' programs from saved scenarios; this one is a character's
   in-game activity that builds combos. Our reading: different things,
   both kept, and this one is named "practice" or "martial training" in
   the docs to keep them apart.
6. **Which "stairs as buttons"?** The look pane shows each thing as a card
   already; we read his note as the stairs' actions being separate buttons
   elsewhere (the swipe keys). A screenshot or a word on where he saw them
   settles it.

## 5. Clashes with earlier decisions

- hud.md (accepted 2026-12-23) shows the status as bars; I6 replaces them
  with numbers (his newer words win).
- hud.md, section 6: the same key's tap confirms a target; I4 needs
  another way (question 1).
- verbs.md and the species file: a fist at 100 AP gives one punch a turn,
  against "3 or 4 punches per turn" (question 2).
- hud.md's top centre panel is the compass, and a tap opens the full map;
  I7 makes it the clock with AP, and the tap opens a calendar.
