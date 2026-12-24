# Death and succession: research

For the draft spec [../specs/death.md](../specs/death.md). Written
2026-12-24, after Jesse's first long play ended with his character dead
and the game silently stopped.

## Jesse's words

- Asked what death should do (death screen with the save kept, permanent
  death, or playing on as a successor): "Display game stats, world data.
  give the player a change to export their play stats. Play on as a
  successor." (2026-12-24). Read "change" as "chance".
- Earlier, on switching the player character: "Only as successor or with
  powers. The exception may be tactical mode where the pc is part of an
  xcom like term mechanic." (2026-12-22, design note 21, question 2)
- "Game play IS the simulation": the player character is never
  auto-simulated (2026-12-21).
- Memory belongs to the player character; a successor starts with its
  own ([bubble-view.md](../specs/bubble-view.md), section 2, ours).

## What other games do

**Mount & Blade II: Bannerlord.** With death on, a fallen clan leader's
property, fiefs and titles pass to an heir from the clan, and the player
plays on as that heir. Players marry and raise children so there is one.
Without an heir of age, the game is over.
([magicgameworld](https://www.magicgameworld.com/death-and-inheritance-mount-blade-ii-bannerlord/),
[gamerempire](https://gamerempire.net/mount-blade-2-bannerlord-what-happens-if-you-die/))

**Crusader Kings.** The ruler's death passes play to the heir picked by
the realm's succession law, the dynasty carrying on; no heir of the
dynasty ends the game. The player prepares heirs in advance, so death is
a turn of the story, not a loss.

**Dwarf Fortress, adventure mode.** A world outlives its adventurers: a
new one starts in the same world, a retired one can be taken up again
while alive, and what they did stays in the world's legends.
([dwarffortresswiki](https://www.dwarffortresswiki.org/index.php/Adventurer_mode))

**Cataclysm: DDA.** Death is permanent; the character's save goes, the
world can stay, and a memorial file records the life. Options let a player
keep saves.
([discourse](https://discourse.cataclysmdda.org/t/savegame-deletion-when-died/12489),
[options](https://docs.cataclysmdda.org/JSON/OPTIONS.html))

**Morgue files (DCSS, ToME, NetHack).** A text record of a run written at
death: stats, inventory, cause, where, turns, a timeline. Players read
them to learn, and share them; some games list every death in one file
(ToME's `grave.yard`: name, level, class, cause, place).
([r/roguelikedev FAQ Friday 21](https://reddit.birdcat.cafe/r/roguelikedev/comments/3ldi50/faq_friday_21_morgue_files/cv5kxfo/?context=3))

**RimWorld.** The story goes on while any colonist lives; when none does,
the game says so and offers to keep watching or end. Wanderers may join a
lost colony.

## What this means for sqgame

- The world and its save go on; a death is a turn in the story, as in
  Bannerlord and Dwarf Fortress (Jesse's "Play on as a successor").
- The successor is someone in the world with ties to the dead character,
  not a new person made from nothing, if anyone fits: the Cast and its
  dramas give us the ties (household, companions, faction).
- When no one fits, a new character in the same world (Dwarf Fortress) is
  the natural fallback; the alternative is the game ending (Bannerlord,
  Crusader Kings).
- The death screen is a morgue file shown: the life's stats and the
  world's state, exported as text to shared storage the way the crash log
  already is (decision 46's export path).
- What passes to the successor (items, property, relations, quests) is an
  inheritance rule, like a succession law; it has to be decided, and a
  universe could set it.
- The memory of the map stays with the dead (bubble-view.md); the
  successor learns the world again, or inherits some of it (a map item, a
  will). Open.
