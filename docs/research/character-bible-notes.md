# The character bible and archetypes (2026-12-22)

Jesse's idea for the character bible, the book he half-remembered, how
other games make characters from parts, and our view. Feeds design note 31
(Cast and dramas), and notes 7 and 21 for the parts an agent is made of.

## His words

Asked what happens when a character from the bible joins a universe that
lacks their species or skills (refuse, adapt with a warning, or the
universe decides), he answered with what the bible is:

```text
My thought about the character bible is it contains character templates based on Archetypal characters. Palladium had a Rifts book that went into this well, i think it was the players guide, but i dont remember. It covered the basic forms of conflict, and character archetypes. An author can add or hide archetypes, or delete or change archetypes. Then the game, maybe the storyteller abstraction, uses these archetypes and some procedural magic to generate the "cast" for this drama. Elites are also generated from the character bible. The idea ia that the character bible contains the components of an agent. 
Note i used the word cast because it fit, not becuase all the characters of the drama are necessarily members of the cast.


While the Beastiary contains the components of a creature.

That way its not completely random or arbitrary when a cast member is made a certain way.


This is important to get right as our procedural generation framework will be determined in part from this so tell me your thoughts.
```

What it changes:

- **The bible holds archetypes**, character templates that are "the
  components of an agent", not finished characters. Note 31 had it as a
  player's collection of characters kept outside saves.
- **Authors edit it like skills**: add, hide, change or delete archetypes.
- **The storyteller generates from it**: a drama's characters and the
  elites are made from archetypes plus procedural generation, so a
  character is "not completely random or arbitrary".
- **The bestiary is the same for creatures**: "the components of a
  creature".
- **His word "cast" here** means a drama's characters, not the Cast (the
  elites, the PC and the regulars). A drama's parts are its **roles**,
  as note 31's plot templates already say ("roles to cast"), and Cast
  stays the tier (he picked "Roles", 2026-12-22).

One thing to check with him: his words of 2026-12-21, "players can share
as little as a single character entery from their character bible",
read as the bible holding characters. Now it holds archetypes. Both can
be true, so we ask below.

## The book

It is most likely the **Rifts Adventure Guide** (Palladium, 2002, by
Kevin Siembieda, Bill Coffin and Erick Wujcik), not the player's guide.
Palladium's own page lists "Archetypes for building characters and
creating adventures" and 47 archetypes. A review counts "about two dozen
Character archetypes" and "about twenty Dramatic archetypes (e.g. quest,
rescue)", and says the archetypes section covers five conflict types: man
against nature, man against man, man against society, man against himself
and man against fate. The rest is adventure building (outlining, the
five-act structure) and 101 adventure ideas. We have not read the book
itself, only the publisher's page and two reviews. Note 31's conflict
list already matches his five, plus technology.

## How others make characters from parts

- **RimWorld backstories.** Each pawn gets a childhood backstory and, if
  made as an adult, an adulthood one. A backstory adds or takes away skill
  points (House Servant: Mining +4), turns work types on or off, forces or
  forbids traits (a Glitterworld Empath can't be a Psychopath), limits
  body types, and is tagged with the factions that use it (tribal,
  pirate, offworld, imperial). There are 36 childhood and about 85
  adulthood backstories. Faction leaders always try a hand-made matched
  set first; others usually get a shuffled pair.
- **Crusader Kings III.** A character is personality traits, education
  from childhood through the teens (shaped by a guardian), then an adult
  lifestyle and focus that unlock perks and more traits. Life stages give
  the parts their order.
- **Caves of Qud.** Each sultan gets a name, a birth region and one
  domain (an archetypal theme such as ice, glass or stars), then about
  twelve random life events, each written from a grammar. Events don't
  cause each other; the shared domain and properties make them read as
  one life ("narrative threads that tie together the events of a sultan's
  life"). Its lesson is that a few strong shared themes make generated
  people feel authored.
- **Storylets (Emily Short).** A unit of content with prerequisites,
  content and effects on the world, "simple, atomic, robust, and
  recombinable". The same shape fits a drama's roles: a role has
  prerequisites, and anyone who meets them can fill it.

## Our view

1. **An archetype is a weighted template, not a character.** It names the
   parts of an agent with ranges and weights: attribute biases, trait
   ranges from the short fixed list, skill leanings, motives and fears,
   backstory tags by life stage (like RimWorld's childhood and adulthood),
   the factions and places it fits, and the conflicts and roles it suits.
   Every number is an integer.
2. **A character is an archetype applied to a species.** The bible gives
   the person, the bestiary gives the body (body plan, attribute ranges,
   life stages), and the place, faction and the generated decades since
   the founding give the history. So a Humanoid : Human mechanic and a
   different species' mechanic share an archetype but not a body.
3. **Dramas cast roles, reusing people first.** A plot template has roles
   (from Polti and the Rifts dramatic archetypes), each with
   prerequisites, as storylets do. The storyteller fills a role from
   agents who already exist and fit, the Cast first, and generates a new
   character from the role's archetype only when nobody fits. That keeps
   the world small and makes the same people recur, which Dwarf Fortress
   and Qud both show is what makes generated history feel like a story.
4. **A few strong themes per character**, as Qud's domains do, so
   generated lives hold together.
5. **Authors edit archetypes as data**, with add, hide, change and delete,
   as with skills, and a universe can ship its own.

## Questions for him, one at a time

1. Settled 2026-12-22. Asked whether the bible holds only archetypes or
   also the characters made from them, he picked "Both" (the option's
   label): archetypes, plus any finished character an author or player
   saves, so one character can still be shared.
2. Settled 2026-12-22. Asked where a drama's characters come from, he
   picked "Reuse first" (the option's label): an existing agent who fits
   the role, the Cast first, and a new character from the role's
   archetype only when nobody fits.

## Sources

- [Rifts Adventure Guide (Palladium Books)](https://palladiumbooks.com/shop/futuristic/rifts-rpg/rifts-core-books/rifts-adventure-guide/)
- [Scholar's Review 43: Rifts Adventure Guide (Scholarly Adventures)](https://www.scholarlyadventures.com/post/scholar-s-review-43-rifts-adventure-guide)
- [Rifts Adventure Guide (drosi.de)](https://drosi.de/info/rifts-adventure-guide-x50.html)
- [Backstories (RimWorld wiki)](https://rimworldwiki.com/wiki/Backstories)
- [Crusader Kings III lifestyle, skills, traits and education (Prima Games)](https://primagames.com/gaming/crusader-kings-3-lifestyle-focus-traits-skills)
- [Grinblat and Bucklew, Subverting Historical Cause and Effect (PCG Workshop 2017)](https://pcgworkshop.com/archive/grinblat2017subverting.pdf)
- [Storylets: You Want Them (Emily Short)](https://emshort.blog/2019/11/29/storylets-you-want-them/)
