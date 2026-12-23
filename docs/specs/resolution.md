# Resolution functions: checks, attacks and reactions

Version 1. Status: accepted 2026-12-23 (Jesse, "Accept resolution"), with
his "No dice" and the answers that followed, and the parts marked ours.
Sprint 3. Design notes 10, 29, 14,
9; `docs/research/focus-stamina-combat-notes.md`. Parts marked "ours"
are our proposals, including every number below.

Jesse (2026-12-22): "if all ranged attacks work the same way, even if
they require different skills and circumstances, then the attack action
need only call the attack function and feed it the relavent parameters."
This spec fixes those functions for Sprint 3: the generic check, melee
and ranged attacks, reactions, and the vehicle control check. Damage
after a hit is [damage.md](damage.md). A universe supplies parameters,
never the functions (note 29).

## 1. Functions, not dice

Jesse (2026-12-23; `docs/research/resolution-notes.md`): "No dice. Dice
are for tabletop games." and "i want to use as little chance as we can
get away with. For example an opposed check isnt about chance, a more
skilled opponent who isnt disadvantaged and doesnt make any mistakes will
likely always win a contest. I believe the "luck" comes with
circumstances." So every check below is a function of the actors' real
values and the circumstances, with no roll in it.

Chance is kept only where Jesse put it (2026-12-23):

- **As an aggregator:** choosing among outcomes that the function has
  already decided, such as which body part a hit lands on or which wound
  it leaves ("Like determining what wound a being suffers from").
- **At long range:** "There is some small chance in long ranged attacks,
  but think the details there should be small" (section 5).

One random stream serves those, a 64-bit PCG generator (ours), seeded
when a game starts and saved with the clock; background groups have
their own (note 6). Tests fix the seed (our reading of the plan's "on
fixed seeds"); the game promises no replay (Jesse, 2026-12-20).

## 2. The check

- **A total** is the actor's terms added up: a skill level
  ([skills.md](skills.md), section 3), the attribute modifier that is the
  skill's base ([attributes.md](attributes.md), section 1; Jesse:
  "Attribute modifiers act as skill bases and raw talent"), pool
  modifiers, conditions and the situation, every one an integer.
- **Against a difficulty:** outcome = total - difficulty. Difficulties
  (ours): -3 trivial, 0 easy, 3 ordinary, 6 hard, 9 very hard, 12 heroic.
  An untrained person with a 0 modifier meets "easy" with outcome 0, so
  ordinary tasks need some talent or training.
- **Opposed:** outcome = one side's total - the other's. A tie is 0:
  nothing happens, Jesse's wasted effort, so the defender holds.
- The same terms always give the same outcome. What changes a result is
  the circumstances: fatigue lowering a pool's modifier, an injury, cover,
  a position, a maneuver.

The outcome is a signed integer with its band of three
([skills.md](skills.md), section 7).

**Near-equals** (Jesse, 2026-12-23, "tiny swing"): when two opposed
totals are within 2 of each other, a swing from -1 to +1, all equally
likely, is added to the outcome, so equal fighters don't deadlock. A
clear edge (3 or more) is never touched. Jesse added that the real
decider is still circumstance: "going first will likely result in a win
anyway", and a being that blocks "a strike more powerful then they
thought when they should have dodged, or one who should have saved AP for
a counter but did not determines the outcome". So reactions and action
points are where fights are won, not the swing.

## 3. The generic check

`check(actor, skill, specialization, attribute, difficulty, terms) ->
outcome`. Any skill, a universe's own included, can be checked this way
(Jesse, "both ways"). If the skill conceals failure, the caller gets the
outcome and the shown result says only what happened (Jesse's
interrogation). His sickness example is a check of this kind with a dose
against a threshold: "The being gets a high enlugh dose of a bacteria
they get sick, based the their actual attributes and current condition."

## 4. Melee attack

`melee_attack(attacker, weapon, target, maneuver, part) -> result`

**Attack total** (Jesse's attack value, note 10): `mod(Dex)` + melee
level (the weapon's specialization) + `stamina_mod` + conditions + the
weapon's `accuracy` + the maneuver's term + the situation (ours: +2 from
above or behind, -2 prone).

**Defence total**, by the defender's reaction (section 6; ours for the
terms):

| Reaction | Defence total | Cost | What it does |
| --- | --- | --- | --- |
| dodge | dodge level + `mod(Spd)` + conditions | 25 action points | an outcome of 0 or less is no hit |
| roll with it | dodge level + `mod(Dex)` + conditions | 10 | an outcome of 0 or less still hits, at half damage, as a graze |
| counter | `mod(Dex)` - 3 | the defender's attack cost | the attack resolves as usual, then the defender attacks back at once |
| none, aware | `mod(Dex)` - 3 | 0 | |
| unaware | -6 | 0 | can't react, unless section 7's exceptions apply |
| helpless (asleep, restrained) | -10 | 0 | |

Dodge avoids the hit entirely, roll with it always lets it land but
softer (Jesse's "roll with the damage"), and counter doesn't defend at all
but answers it ("counter attack and eat the damage").
A defender can react only if it knows of the attack (section 7) and has
the action points (Jesse).

**Hit tier from the outcome's band** (note 10's tiers; ours for the
effects):

| Band | Tier | Effect |
| --- | --- | --- |
| 0 or less | miss | |
| 1 | graze | half damage |
| 2 | hit | full damage |
| 3 | good hit | damage and a half |
| 4 or more | critical | double damage, and it goes straight to HP (Jesse's pointwells) |

Damage is the weapon's fixed amount ([items.md](items.md)), not a roll
(ours, from "No dice"), scaled by the tier.

**Where it lands:** chosen among the target's body parts by their
`size` shares ([entity-model.md](entity-model.md), section 4), unless the
attack is called. This is chance as an aggregator, as Jesse allows.

**Which injury it leaves** is chance too (Jesse, 2026-12-23: "HP tiers is
where randomness shines", and asked whether he meant the injury or the
hit's tier, "The injury"). The attack function sets the tier and the
damage; chance then picks the injury among those that tier and damage
allow ([damage.md](damage.md), section 6).

**Costs:** the weapon's action points and 5 Stamina (Jesse: melee spends
Stamina).

## 5. Ranged attack

`ranged_attack(shooter, weapon, ammo, target_point, shots, aim) -> results`

**Attack total:** `mod(Dex)` + marksmanship level (the weapon's
specialization) + `focus_mod` + conditions + the weapon's `accuracy` +
aim - recoil.

**Difficulty** (ours): 0, plus 1 per full `range_increment` of the
weapon to the target, plus cover (half +2, three-quarters +5, full: no
direct shot, note 10), plus size (tiny +4, small +2, medium 0, large -2,
huge -4, gargantuan -6), plus 2 if the target moved this turn. Jesse: "an
opponents reaction, such as taking cover could make the shot more
difficult or impossible."

**Within the weapon's effective range** (its first three
`range_increment`s, ours) the shot is a pure function: outcome = total -
difficulty. "A marksman knows what they are about and what they can and
cant hit" (Jesse), so the HUD shows the shooter whether it hits and how
well, not a percentage.

**Past the effective range** a small spread is added (Jesse's "some small
chance"): a whole number from -k to +k, all equally likely, where k is the
number of increments past effective range (ours). The HUD shows that
shot's chance in per-mille, exact from the spread, as CDDA shows a
chance; this is where Jesse's earlier "ranged may show a chance" now
applies.

**No dodging bullets and beams, but taking cover** (Jesse, 2026-12-23):
"a trained (or fast) being can duck in cover or hit the deck. At which
point your not dodging the bullets or beams but the shooter. Ok course
this would require a clear line of sight or cover to hide behind. And it
would have a speed and dex requirement. so someone loaded down with stuff
is doomed." So a defender that knows of the shooter may react by taking
cover (ours for the numbers):

- it needs cover it can reach with one step, or to drop prone where that
  breaks the shooter's line of sight;
- its `mod(Spd)` + `mod(Dex)` + dodge level, less its encumbrance
  penalty ([items.md](items.md), section 5), must be at least 0, so a
  loaded-down being can't;
- it costs 50 action points, and the defender ends in that cell or
  prone;
- the shot is then resolved against the new cover, or doesn't happen if
  the line of sight is gone.

Thrown things and slow projectiles (arrows) may also be dodged as in
section 4.

**Aim:** each 25 action points spent aiming adds 1, up to the weapon's
`aim_max` (ours).

**Recoil** (CDDA's way, ours for the numbers): each shot adds the
weapon's `recoil` to the shooter's recoil; recoil halves at the start of
the shooter's turn; each shot of a burst is resolved with the recoil so
far.

**A miss flies on** along the line of fire (note 14) to the weapon's
range, and is resolved against the next thing in the line at difficulty
+ 5 (ours).

Hit tiers as in section 4. Ballistic damage goes straight to HP (Jesse).
**Costs:** the weapon's action points per shot and 5 Focus per attack
(Jesse: ranged spends Focus).

## 6. Stance, reactions and maneuvers

- **Stance:** each actor has a default reaction (dodge, roll with it,
  counter or none). There is no count of reactions per turn: "reaction
  limit is determined by remaining ap" (Jesse, 2026-12-23). The player sets the defaults; in a finer combat mode the player
  chooses each reaction as it comes (Jesse, 2026-12-22, "For finer tuned
  combat sim games"). The engine asks the actor's controller, the HUD
  for the player, whenever a reaction is possible, and the stance answers
  when nobody else does (ours).
- **Maneuvers** (Jesse: "More are aquired as skills and proficiency
  increases"). Sprint 3's set (ours), each a term and a cost:

  | Maneuver | Needs | Term | Effect |
  | --- | --- | --- | --- |
  | called attack | none | -4, -6 at a vital part | picks the part; a vital part goes straight to HP (Jesse's "called attack to the neck") |
  | feint | melee 2 | none | the target's next reaction this turn has -4 |
  | disarm | melee 4 | -2 | band 2 or more drops the target's weapon |
  | trip | melee 3 | -2 | band 2 or more knocks the target prone |
  | aimed shot | marksmanship 1 | as aim | spends aim first |
  | burst | the weapon's `burst` | recoil per shot | several shots |

  A maneuver may also name a proficiency it needs ([skills.md](skills.md),
  section 8).

## 7. Knowing of an attack

Note 14's awareness, from the defender's side (ours for Sprint 3's
rules): **can see** if the attacker is in the defender's field of view;
**knows where** if not seen but heard this turn or the last; otherwise
**knows it's around** or **unaware**. A reaction needs at least "knows
where" (note 10). Jesse (2026-12-23): "if a being is unaware of an attack
they cannot react. unless they have psychic powers. or a warning sensor."
So a cybernetic warning sensor (an implant, Energy pool) gives its wearer
"knows where" of attacks inside its range, and psychic powers will do the
same when they come (ours for the sensor's shape). Asked whether an
unaware being can still roll with it, he answered "no with exceptions.
like special training": a proficiency ([skills.md](skills.md), section 8)
can let its holder roll with a hit it didn't see coming (ours: Sprint 3
has one, "combat reflexes", under dodge). The attacker's own targeting follows note 10: "can see"
allows a direct attack, "knows where" only an indirect one (a grenade).
Stealth's own check comes with the stealth review, later.

## 8. Vehicle control

`control_check(driver, vehicle, steps, velocity) -> outcome`: driving or
piloting, by the vehicle's kind. See [vehicles.md](vehicles.md), section
4, for when it is called and what its outcome does.

## 9. Tests

- The same attacker, target and circumstances give the same outcome
  every time, in a melee and in a ranged attack within effective range.
- A more skilled attacker against an equal defender with no disadvantage
  wins every exchange; tiring it until its pool modifier drops turns that
  around (Jesse's "luck comes with circumstances").
- Over 100,000 seeded long-range shots at each shown chance, the measured
  hit rate is within 1 per cent of the shown chance.
- Melee never shows a chance; a ranged shot within effective range shows
  hit or miss, not a chance.
- A tie in an opposed check is outcome 0 and nothing happens, unless
  the swing moves it; two exactly equal fighters end a long fight, and
  over many seeded fights each wins about half.
- A total 3 or more ahead wins every exchange; the swing never touches
  it.
- A defender with no action points, or unaware of the attack, can't
  react; one that dodges with outcome 0 or less is not hit.
- Roll with it halves damage; counter takes the hit and answers it.
- Two actors with the same sheet, the player character and an NPC, get
  the same totals for the same attack.
- A critical melee hit reaches HP with PDC full; a ballistic graze does
  too.
- Recoil halves each turn; a five-shot burst resolves with rising recoil.

## 10. Versions

This is resolution 1. The functions' names and parameters are engine
API; a change that alters results for the same terms raises the version
and is noted in the plan.
