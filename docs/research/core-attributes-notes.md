# Jesse's core attributes (2026-12-22)

> Jesse's message in the sqgame channel on 2026-12-22, kept here word for
> word. It answers which core attributes the engine fixes (review entry
> 29). He believed they were already in the docs; a search of this repo
> (the plan, every research note, GridWorld and the git history), the plan's
> Claude Doc and his earlier sessions found no earlier list, so this is
> where they are written down.

## The notes

```text
I thought i covered the core attributes in the docs?

iq
will 
affinity
strength
endurance 
dexterity 
beauty 
speed

any questions related to these just ask, like affinity is a characters "it" factor, it has qualitative values, like intimidating, charming, nondescript (for middle scores) low affinity is like slovenly, grubby, slouching posture, etc.
```

## What they decide

- **Eight core attributes, fixed in the engine:** IQ, Will, Affinity,
  Strength, Endurance, Dexterity, Beauty, Speed. They replace the options
  put to him (CDDA's four, six or seven).
- **Affinity is a character's "it" factor** and is shown as qualitative
  values, not only a number: high scores read as intimidating or charming,
  middle scores as nondescript, low scores as slovenly, grubby, slouching.
- **Beauty and Affinity are separate:** looks and presence are two
  attributes.
- **Speed is a core attribute,** where CDDA derives speed.
- **No Perception:** CDDA's fourth stat is not in the list, so sight,
  hearing and aim must come from elsewhere (an open question in note 29).

## Later the same day: perception, focus, dexterity and integers

His answer to where perception comes from (2026-12-22), word for word. He
added that the attributes may have been in his physical notebook, which is
why no earlier copy was found.

```text
That becuase they may be in my physical notebook. My bad. 

Preception is a derived attribute. Like focus and stamina.
Perception is dynamic, it changes as the agents focus decreases. Focus is the stamina of the mind. While the weight or score or modifier (to use a tabletop term)for perception bcomes from iq, thenfocus attribute is derived from will. 

dexterity is the hand eye coordination attribute. Although final attack values will be calculated from other modifiers like current focus, any current status. effects, like buffs or debuffs. 


Also i want all values that can reasonably be represented as such to be integers. this will allow use to avoid the inaccuracy and weirdness associated with floating point numbers. At least as much as possible.
```

### What it decides

- **Perception is derived, and dynamic.** Its base (its modifier, in
  tabletop terms) comes from IQ; its current value falls as the agent's
  focus falls.
- **Focus is the stamina of the mind,** a derived attribute from Will,
  spent and recovered like stamina.
- **Stamina is a derived attribute too** (its source is not stated here;
  the notes assume Endurance until Jesse says otherwise).
- **Dexterity is hand-eye coordination.** Final attack values add other
  modifiers: current focus and any status effects (buffs and debuffs).
- **Integers wherever they can reasonably be used,** to avoid the
  inaccuracy and oddities of floating point. This is a design constraint
  for every system and the data format.

## The attribute scale and formulas (2026-12-23)

Asked which scale core attributes use (3 to 18, 1 to 10 or 1 to 100), and
then to accept the attributes spec. His messages, word for word:

```text
0 to 30 for most creatures. above 30 being considered extraordinary.
```

```text
10 average
```

```text
0 being incapacitated
```

```text
i should have started at 1 since zero is a special case and it would have made the math a little cleaner
```

```text
inwas thinking a function like pathfinder. 
0 - 3 (-8) 
4 - 7 (-4)
8 - 9 (- 2)
10 - 12 (0)
14+ (+2) 
16 would be +4 etc.

For formula to derive attribute, its the creatures type as a base, say 12 hp for humans 24 pdc. Plus the appropriate attribute plus thr mod x2. 

Action points can be x10. 


ok for the rest. we will tune them in play. I want to note that say a punch from a grown adult male is like 4 points of damage. for reference. Also a average human should move at average human speeds. which we can calculate since the world space is measured in meters.  

Also add jump height and leap distance as derived attributes.
```

Asked where 13 falls in the table, he answered, word for word:

```text
the function i believe is (score -10)/w
```

```text
damn 2
```

Told that (score - 10) / 2 doesn't match his table, and asked which to
use, he answered "the rule". So the modifier is Pathfinder's.

Asked whether HP is base + score + modifier x 2 or base + (score +
modifier) x 2, he answered: "Base + score + mod × 2".

Folded into `docs/specs/attributes.md`.
