# Jesse's notes on pointwells (2026-12-22)

Jesse's design notes of 2026-12-22 on how much damage agents and objects
can take, kept word for word. They are not yet folded into the design
notes (10 combat, 7 entities, 29 vocabulary) and no specification has
started; questions on them were put to him one at a time. All answered
on 2026-12-22 and folded into notes 3, 7, 8, 10 and 29 and the plan.

## The notes

```text
Lets talk about pointwells. All agents will have two primary pointwells representing how much damage they can suffer before they die.
these are 
hitpoints
and
personal damage capacity 
objects get a structural damage capacity

HPnrepresent how much lethal damage a creature can sustain. hpndamage is searious, any hp damage gives an Injured condition. Injured conditions are serious status effect that require a higher level of skill, like paramedic or doctor or special medicine yo treat. recovery times are realistic, but gamified. Fornexample an injury that is a broken arm or hand persists until the agent can recover. the penalties from the injury and the pain persists until healed or treated. they are separate debuffs.

Personal Damage Capacity represents how much of a beating the agent can take. Damage is removed from PDC first, unless it has the lethal descriptor and or conditions warrent it. If the agent suffers enough damage, in excess to its wound threshold, it suffers a wound debuff in addition to damage dealt. These can be treated with basic intelligence or first aid. they can become dangerous, like a bite from a wild animal or zombie can get infected etc. but they recover fairly quickly. Once all PDC is gone however, damage is deducted from hp. This represent that even a physical beating with less than lethal weapons, like fists and boots, can result in serious injury if a enough of them are dealt. 

Structural damage capacity is for non living in animate objects. 

SDC has a DR or damage resistance. this represents mechanically the difference between a peiece of wood and a piece of steel. A punch or kick from a normal human isnt going to dent steel regardless of mortal mass or strength. This is ignoring equipment of course. Atracks have a Penetration Value. These scores are simply integers. A PV value subtracts a DR value. Point for point. So say mild steel as a DR 2 and an attack has PV 1. The DR for the calculation is DR 1. Or divide the damage dealt by 10 (round down). If the PV 3 then the DR is -1, and damage goes through the object, dealing 50/50 damage to object and thing on other side. -2 is 10/90 object thing on other side. -3 is 1/99. this is the cap. higher PV is carried with the attack. so a PV of 5 against a DR 1 is DR -3 on the target and PV 0 for the next. counting 1, 0, -1, -2,-3. But a PV of 6 is PV 1 on whatever is on the otherside. Note that some objects like computers are likely non operational if an object passes through them, even if they take say 1 damage. Which may normallybdo nothing, but in this case breaks the object. Maybe a sensitive flag? not sure.
on the other end an object that has DR 3 and is the target of a PV 1 attack sees damage divided by 100 (DR 2). if damage rounded down is 0 then no real damage is dealt though the objects condition could be "marked". 

Tell me your thoughts
```

## Being asked of him (2026-12-22)

1. Settled: "Point for point" (his words). Effective DR = DR - PV, never
   below -3; whatever PV is left once the cap is reached carries on to
   the next thing: leftover PV = PV - DR - 3. So PV 5 against DR 1 hits
   at DR -3 and carries PV 1; PV 6 carries PV 2.
2. Settled: "Every living thing" (his words). Creatures (animals,
   zombies) and agents alike have hit points and personal damage
   capacity; only non-living objects use structural damage capacity.
3. Settled: "From Endurance" (his words). The wound threshold is a
   derived attribute, one integer per creature, computed from Endurance
   the way Perception's modifier comes from IQ. A creature-type modifier
   (so a bear shrugs off what wounds a person) was suggested to him but
   not confirmed; it stays a suggestion.
4. Asked what "and or conditions warrent it" covers for lethal damage
   (either one sends damage to HP, or both are needed), he answered,
   word for word:

   ```text
   armor is treated as the living creature having a SDC score and dr, with natural armor just granting the DR value.

    I was thinking ballistic damage and maybe some melee attacks, like a crit or vital stike or called attack to the neck, etc. deal the damage direct to hp, but ongoing damage is subtracted from pdc. so bleed would come from PDC even if its internal. And any hp damage results in an injury, these conditions stack and every instance grants another.
   ```

   Read as: either one sends damage straight to HP. Ballistic damage
   always does; some melee attacks do too (a critical, a vital strike, a
   called attack to the neck). Ongoing damage, such as bleeding, even
   internal bleeding, is always taken from PDC. Every instance of HP
   damage adds another Injured condition, and they stack.
5. Answered by the same message: worn armour gives the living creature
   an SDC pool and a DR; natural armour (hide, chitin) gives only the DR.
   Asked what bleeding does once PDC is gone (spill into HP as one
   injury, spill in with an injury per tick, or the creature goes
   down), he answered "One injury": the bleed keeps draining HP, but it
   counts as a single ongoing Injured condition until it is treated.
6. Settled: "Add it" (his words). Objects can carry a sensitive flag; a
   sensitive object (a computer, an eye, a fuel line) stops working on
   any pass-through or on any damage that gets past its DR, even 1 point.
7. Asked whether DR is one number per object or armour, one per damage
   type (as CDDA has bash, cut, stab, bullet, heat), or one number plus
   exceptions, he answered, word for word:

   ```text
   Per damage type with ER energy resistance applying to non physical damage events
   ```

   So DR is kept per damage type, and a separate ER (energy resistance)
   applies to non-physical damage events. Asked whether ER is one value
   or split per energy type too, he answered "Both split": DR has a
   value per physical damage type (bash, cut, stab, ballistic and so on)
   and ER a value per energy type (heat, cold, electric, radiation and so
   on), so an insulated suit can stop electricity without stopping a
   laser.

## Worked rule, as the notes now read

Effective DR = DR - PV, at least -3.

| Effective DR | Damage to the object | Passes through |
|---|---|---|
| 2 or more | damage / 10^DR, rounded down (0 marks the object) | none |
| 1 | damage / 10, rounded down | none |
| 0 | full damage | none |
| -1 | 50% | 50% |
| -2 | 10% | 90% |
| -3 (cap) | 1% | 99%, and PV - DR - 3 carries on |

Examples from his notes: mild steel DR 2 against PV 1 is DR 1 (damage /
10); DR 3 against PV 1 is DR 2 (damage / 100); PV 3 against DR 2 is DR -1
(a 50/50 split).

## Research: Palladium and other layered damage systems

**Palladium's Megaversal system** (Rifts, Heroes Unlimited) is the
nearest match to his terms. A living character has S.D.C. and hit points;
"Unless specifically stated in the attack description, your HPs are not
reduced until after your SDC is eliminated" (a Rifts fan reference), the
same order as his PDC before HP. S.D.C. comes back fast (rest, first aid),
hit points slowly (rest, a medic): his split between quick wounds and
long injuries. Objects have structural S.D.C. Armour has an Armour Rating:
a strike roll at or above it bypasses the armour, below it the armour's
S.D.C. takes the damage. Mega-Damage (M.D.C.) is the scale for vehicles
and power armour, officially 1 M.D. = 100 S.D.C. (general knowledge).

What players say about it:

- **S.D.C. and hit points blur together.** A house-rules write-up on
  Palladium's forum says the two "work effectively the same" because hit
  point damage carries no extra penalty, and adds blood loss and pain to
  fix it. Jesse's Injured condition, with its own injury and pain debuffs
  and a doctor-level skill to treat, already answers this.
- **Armour Rating doesn't stop much.** With high strike bonuses, players
  report beating A.R. "on a 2+"; several house rules count only the
  natural roll or subtract A.R. from damage instead. Jesse's DR and PV,
  where penetration is a property of the attack rather than of the strike
  roll, avoid that.
- **The 100 to 1 jump is too steep.** One point of mega-damage can kill
  an above-average human, and some players use 1 to 10 instead. Jesse's
  scale is exactly 1 to 10 per DR point, so a step of two is Palladium's
  100 to 1 with every step in between.

**Logarithmic damage elsewhere.** A GURPS house rule turns damage and DR
into logarithms (each ten times the damage adds a fixed amount of
penetration) so a mouse, a person, a tank and a starship share one scale
without huge numbers. Jesse's DR does the same with integers: each DR
point is ten times the protection. That suits the first slice, where
people, vehicles, the station and ships meet in one star system.

**Subtractive armour** (GURPS, Mythras): a protection value is subtracted
from damage. It stops weak blows well but needs ever larger numbers
across scales; Jesse's PV-against-DR keeps subtraction for penetration and
uses division for damage, so both stay small integers.

**CDDA:** protection per damage type is the armour's thickness times its
material's resistance for that type, with a coverage roll per piece and
pieces applied outermost first. It has damage types (bash, cut, stab,
bullet, heat and others); Jesse's notes don't yet say whether DR is one
number or one per damage type.

**Over-penetration:** GURPS writers treat blow-through as a cap on
damage to the first target. Jesse's pass-through split (50/50, 10/90,
1/99) does the same and also sends the rest on to what is behind.

Points the research raises for later (not yet asked):

- One DR per object, or one per damage type (CDDA has several)?
  Answered: per damage type, with ER for non-physical damage (question 7).
- A single DR step is a factor of ten; materials between wood and steel
  may want finer steps, or the same step with more S.D.C. Answered "Keep
  10x" (2026-12-22): each DR point stays a tenfold step, and materials in
  between differ by their SDC pool and thickness, not by DR (a brick wall
  has wood's DR but far more SDC).

Sources: [Rifts damage systems (World Anvil)](https://www.worldanvil.com/w/rifts-earth-npc-style-nonplayer/a/damage-systems-article),
[Palladium forum: S.D.C. vs hit points](https://palladiumbooks.com/forums/viewtopic.php?p=3062623),
[Palladium forum: A.R. house rules](https://palladium-megaverse.com/forums/viewtopic.php?p=2980085),
[The M.D.C. ratio (azer.co.uk)](https://azer.co.uk/Rifts/MDCratio.html),
[Logarithmic damage for GURPS](https://sites.google.com/site/anthonysgurps/logarithmic-damage),
[Damage models](https://rov.neocities.org/roleplaying/damage_models),
[Penetration and blow-through (Gaming Ballistic)](https://gamingballistic.com/2013/02/21/penetration-blow-through-and-overly/),
[CDDA: armor balance and design](https://docs.cataclysmdda.org/ARMOR_BALANCE_AND_DESIGN.html).

## Later answer (2026-12-22)

Asked whether body parts keep their own hit points (CDDA style) or only
carry injuries and wounds, with one pair of pools per creature. His
answer, word for word: "Per creature"

Asked what HP and PDC derive from, offered: HP from Endurance and body
size with PDC from Endurance and Strength; both from Endurance alone; or
set per creature type. His answer, word for word, picking the first:
"Endurance, size, Str"
