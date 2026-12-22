# Focus, stamina and combat reactions (2026-12-22)

Jesse's answer when asked whether the player sees hit chances before an
attack (options: a band, exact percentages, hidden). Filed word for word.

```text
Focus is spend to study and practice and learn technical skills while stamina is used to practice and learn physical skills. Both have threasholds. Stamina maybe be depleted in a single fight and recover but repeated depletion causes conditions like fatigue. Time management and mental fog or physical exhaustion. Metabolic requirements for food, etc. all cap a living beings potential. providing a balance. 


As to the combat chances the player knows their skill level. Ranged attacks in cdda give percentages, but melee doesnt. Maybe something like that. Although i was thinking for combat having a threat range system like Palladium. An attack threatens a hit, but if the being has action points left and they know about the attack they can attempt a counter. Roll with the damage, dodge the attack entire. counter attack and eat the damage. what do you think?
```

## Where it went

- **Focus and stamina** (part 1) is folded into note 29 as his decision.
- **Combat reactions** (part 2) is held out of the design notes while he
  is asked what "action points" means: turns are fixed and acts cost
  turns, so no per-turn budget of action points exists yet.

## His answer on action points (2026-12-22)

Asked what "action points" means, since turns are fixed and acts cost
turns (options: a per-turn budget, leftover turn time, a separate
reaction pool). Filed word for word:

```text
A per turn budget that renews at the beginning of the beings next turn. CDDA and fallout have something similar. its a common mechanic. So the pc takes a turn and so does everyone else. 

I like the stance idea, as well as attack defense maneuvers. More are aquired as  as skills and proficiency increases. The player can chose defaults.nbut i like the idea of a player being able to chose each action reaction per turn. For finer tuned combat sim games.
```

Folded into notes 10 and 6. Asked whether Speed sets the budget, he
picked "From Speed" (the option's label).

## Combat costs, the activity meter and turn order (2026-12-22)

Asked whether "the pc takes a turn and so does everyone else" meant one
queue ordered by Speed or phases (the PC, then everyone else). Filed word
for word:

```text
Yes, combat ability is tied to focus and stamina. Ranged attacks use focus and melee attacks use stamina. 

But a general activity meter tracks aggregate fatigue. A Noodle stand guy may not be able to fight off and on for hours. deplete stamina, and or focus recover but a spec ops guy can. Or a scholar recovering focus repeatedly, while dropping after the second stamina depletion

queue.
```

Folded into notes 6, 10 and 29.

## Depletion tolerance (2026-12-22)

Asked what sets how many depletions a being can take: training,
attributes (Endurance for Stamina, Will for Focus), or both. Filed word
for word:

```text
Well the spec ops guy will likely keep up with both. Its the deference between a scholar with a Bachelors and a physician with a professional degree. 


The tolerance comes from both and rusts with skills. Its also dependent on the beings current place in its lifespace development
```

Read "deference" as difference and "lifespace" as lifespan (life stage).
He corrects the earlier example: the spec ops soldier keeps up with both
pools, not only Stamina. Folded into note 29: attributes set a base,
training raises it, rust lowers it, and life stage changes it. How life
stage is modelled is not in the notes yet.

## Research: reactions without a prompt on every hit

**Palladium (Rifts and others).** Each character has attacks per melee
round. On the defender's side, a parry or dodge is declared after the
attack roll and must equal or beat it, so a tie goes to the defender. Per
Palladium's own forum FAQ, an Automatic Parry (from hand-to-hand training)
"doesn't actually cost any attacks to use", while "each dodge roll still
counts as one attack" (in Rifts, deducted from the next round). Rolling
with a punch halves damage on a success. Off one's own initiative, spare
attacks can only be spent on defences. One write-up of the rules
(World Anvil, Rifts NPC-style) adds that a counter takes initiative
right after the triggering action, then initiative returns to normal.
Players' main complaint across the forums is bookkeeping: tracking spent
attacks and declaring a defence against every strike slows play.

**CDDA.** Defence is automatic: the game rolls dodge and block for the
player without asking. A forum write-up of the code (2014, so possibly
dated) says "You can dodge only once per turn, unless something allows
more", with further dodges penalised; dodge chance comes from Dexterity,
dodge skill and encumbrance against the attacker's skill. Martial arts
unlock blocks by skill level. Nothing prompts the player mid-turn.

**XCOM 2.** Reactions are chosen ahead of time: Overwatch costs the unit's
action and "ends the unit's turn"; it then fires automatically when an
enemy moves into range, at a 0.7 multiplier to hit (0.6 against dashing
enemies), usually once, and lapses at the start of the next turn.

**What it suggests for sqgame.** All three avoid a prompt per hit:
Palladium by making the common defence automatic and free, CDDA by
rolling defences for the player, XCOM by setting the reaction in advance.
A sqgame version that fits his idea and the swipe-key budget: each being
keeps a reaction allowance per turn, spent only when it knows of the
attack (awareness at least "knows where"), and a preset stance (dodge,
roll with it, counter) chosen in advance and changed in a drawer, so the
engine reacts without asking. Defender wins ties, as in Palladium. All
values integers; the outcome bands decide how well the reaction works.

Sources: [Palladium forum, Melee Combat FAQ](https://www.palladiumbooks.com/forums/viewtopic.php?p=1610031);
[Combat Rules in Rifts Earth NPC-Style (World Anvil)](https://www.worldanvil.com/w/rifts-earth-npc-style-nonplayer/a/combat-rules-article);
[CDDA forum: how martial arts, melee and dodge work code-wise](https://discourse.cataclysmdda.org/t/martial-arts-and-melee-dodge-too-how-do-they-actually-work-code-wise/7930);
[Overwatch (XCOM 2), XCOM wiki](https://xcom.fandom.com/wiki/Overwatch_(XCOM_2)).
