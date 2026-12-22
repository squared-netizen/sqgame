# 10. Combat: melee, ranged, projectiles, explosions and damage

Status: accepted 2026-12-22 (group acceptance, see README). Review entry 10 in the plan's Sprint 1.

How a hit lands and what it does: to-hit, damage by type against body
parts, armour and materials, projectiles, explosions.

## 1. Jesse's vision

CDDA gameplay; a tactical mode "think xcom" in the bubble (2026-12-20);
weapons whose trade-offs (recoil, power, rate of fire, heat) come from
the design skill (2026-12-21).

## 2. What exists

**CDDA** (about 11,500 lines): ranged dispersion is a sum of randomised
parts (skills, dexterity, perception, encumbrance, gun and ammo
dispersion, part of the accumulated recoil); the miss distance sets the
hit tier (graze to headshot) and the body part; recoil accumulates per
shot and halves each turn; aiming spends time to cut it; scopes help only
above their own dispersion. A lead developer's guide had to explain why
players "always miss", which shows the cost of many hidden terms.
Melee uses skills, stats, weapon to-hit and techniques.

**XCOM** (general knowledge): shown hit chances, cover, overwatch; loved
for clarity, mocked for "95% and missed".

**Dwarf Fortress:** wounds by tissue layer (see note 7).

Jesse, 2026-12-22: "dexterity is the hand eye coordination attribute.
Although final attack values will be calculated from other modifiers like
current focus, any current status. effects, like buffs or debuffs."
Values are integers wherever they reasonably can be.

## 3. Responsibilities

**Threat and reaction** (Jesse, 2026-12-22;
`docs/research/focus-stamina-combat-notes.md`). An attack threatens a
hit. A defender that knows of the attack (awareness at least "knows
where", 14) and has action points left can react: roll with the damage,
dodge it entirely, or counter-attack and take the damage. Action points
are "A per turn budget that renews at the beginning of the beings next
turn" (his words, like CDDA's moves and Fallout's AP), spent on acting and
reacting. Ranged attacks spend Focus and melee attacks spend Stamina
(Jesse, 2026-12-22), so combat ability is tied to both pools (29). Reactions follow a stance and maneuvers: the player sets
default reactions, and more attack and defence maneuvers are gained as
skills and proficiencies rise; for finer combat-sim play the player can
instead choose each action and reaction per turn. The player knows their
own skill level; ranged attacks may show a chance as CDDA does, melee
not (his words; the one place a probability would show instead of a
band). An attack the defender does not know of cannot be reacted to.

To-hit for melee and ranged; damage types (cut, stab, bash, heat, cold,
electric, acid, and so on); armour layers and materials absorbing by type;
wounds to body parts through tissue layers (7); projectiles along lines
(14's line of fire); explosions with blast and shrapnel; recoil and heat
from weapon stats (30).

It must never apply damage anywhere but through the body part and
material model.

**Damage resolution** (Jesse's pointwells, 2026-12-22;
`docs/research/pointwells-notes.md`). Every attack has a penetration value
(PV) per damage type; every object and every armour has a DR per physical
damage type (bash, cut, stab, ballistic and so on) and an ER (energy
resistance) per energy type (heat, cold, electric, radiation and so on)
("Both split"). Effective DR = DR - PV, point for point, never below -3:

- 2 or more: damage divided by 10 per point, rounded down; a result of 0
  only marks the target.
- 1: damage / 10. 0: full damage.
- -1, -2, -3: the attack passes through, splitting damage 50/50, 10/90
  and 1/99 between the target and what is behind it; past the cap,
  PV - DR - 3 carries on ("Point for point").
- A sensitive object (a computer, an eye, a fuel line) breaks on any
  pass-through or any damage past its DR ("Add it").

Each DR point is a tenfold step ("Keep 10x"); materials in between
differ by SDC and thickness. On living targets, worn armour's SDC and DR
come first, then the creature's PDC and HP as note 7 says: ballistic
damage and some melee hits (critical, vital strike, called attack to the
neck) go straight to HP, ongoing damage comes off PDC.

## 4. Data

Damage instance (type, amount, PV, whether it goes straight to HP,
whether it is ongoing), armour (per layer: SDC, DR per physical type, ER
per energy type), object resistances (SDC, DR, ER, sensitive flag),
weapon stats (from item kinds or designs), and, for ranged attacks only, a
shown hit chance computed from the same terms that decide the roll (melee
shows none, open question 1).

## 5. Inputs and outputs

Takes attack acts (16); reads attacker and target sheets (29), equipment
(8), positions and lines (2, 14); writes wounds (7), item damage (8),
fields and tile damage (3), noise (14), history events (22).

## 6. Equivalence classes and transitions

Targeting depends on the attacker's awareness of the target (14; Jesse,
2026-12-22): "can see it" allows a direct attack; "knows where" (concealed
behind cover) allows indirect attacks such as grenades; "knows it's
around" and "unaware" allow neither.

Hit tiers: miss, graze, hit, good hit, critical. Damage outcome against
an object: blocked (marked), reduced, full, passed through (with the
split). Against a living target: PDC damage, wound (above the wound
threshold), injury (any HP damage), and the injury kinds per part:
bruised, cut, broken, severed. Combat mode in the bubble: none, alert,
tactical.

## 7. Boundaries

7 bodies, 8 items, 30 weapon stats, 14 lines and noise, 21 decisions,
28 abstract combat outside the bubble (a formula, as A-Life does).

## 8. How the editor controls it

Damage types and armour values are forms; the debug console shows the
breakdown of any attack.

## 9. Tests that prove it

The shown ranged hit chance matches the measured rate over many rolls;
melee shows no chance; armour
by material blocks the right types; heavier recoil widens dispersion as
the weapon's relations say; an explosion's damage falls with distance by
its rule; abstract combat outside the bubble and full combat inside agree
on average for the same forces.

Damage resolution on table cases: DR 2 against PV 1 divides by 10; DR 3
against PV 1 divides by 100 and a 0 result marks; PV 3 against DR 2
splits 50/50; PV 5 against DR 1 hits at -3 and carries PV 1; a sensitive
object breaks on a 1-point pass-through; a fist (low PV) never dents
steel; PDC empties before HP; a ballistic hit reaches HP with PDC full;
every HP hit adds one Injured condition; a bleed past empty PDC adds
exactly one.

Invariant resolution functions (Jesse, 2026-12-22): combat is the same
system in every universe, and "if all ranged attacks work the same way,
even if they require different skills and circumstances, then the attack
action need only call the attack function and feed it the relavent
parameters." So combat exposes a few engine functions (ranged attack,
melee attack, defence, damage against armour) whose parameters are the
attacker's values, the weapon, the target and the circumstances. A bow, a
rifle and a coil gun differ only in what they feed in. A universe may hide
combat, never replace these functions.

Attack value, as Jesse describes it: Dexterity's modifier, plus skill,
plus current Focus's modifier, plus status effects (buffs and debuffs),
plus the weapon's and the situation's terms, all integers. Hit chances
are integer per-mille values, and rolls are integer rolls against them.

## 10. Proposal

CDDA's damage model on DF-style layers, with a shown hit chance for ranged
attacks computed from the same terms as the roll, no shown chance for
melee (Jesse, open question 1), and weapon terms from the design skill's
relations.

## 11. Open questions

1. Settled 2026-12-22 by his answer (section 3): the player knows their
   skill level; ranged may show a chance like CDDA, melee does not.
2. Settled 2026-12-22 ("From Speed", the option he picked): Speed sets a
   being's action points per turn; fatigue and injury can lower them.

## 12. End goal and extension options

Needed as above. Extension: universes add damage types and techniques.

## Sources

- [CDDA forum: "Always miss your shots?"](https://discourse.cataclysmdda.org/t/always-miss-your-shots-feel-guns-suck-you-should-read-this/14277).
- XCOM and Dwarf Fortress points: general knowledge.
