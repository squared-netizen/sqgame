# Resolution functions: checks, attacks and reactions

Version 1. Status: draft for Jesse (Sprint 3). Design notes 10, 29, 14,
9; `docs/research/focus-stamina-combat-notes.md`. Parts marked "ours"
are our proposals, including the dice and every number below.

Jesse (2026-12-22): "if all ranged attacks work the same way, even if
they require different skills and circumstances, then the attack action
need only call the attack function and feed it the relavent parameters."
This spec fixes those functions for Sprint 3: the generic check, melee
and ranged attacks, reactions, and the vehicle control check. Damage
after a hit is [damage.md](damage.md). A universe supplies parameters,
never the functions (note 29).

## 1. Randomness

- One random stream for the bubble, a 64-bit PCG generator (ours),
  seeded when a game starts and saved with the clock. Background groups
  have streams of their own, so they never share one with the bubble
  (note 6).
- Tests fix the seed, which is what the plan's "on fixed seeds" means
  here (our reading). The game makes no further promise to replay:
  Jesse, 2026-12-20, "I am not going to go to great lengths to make the
  game reproduceable."

## 2. The roll

- **Die (ours): one d20,** 1 to 20, all equally likely; Palladium, Jesse's
  combat reference, rolls a d20 to strike, parry and dodge. No natural 1
  or 20 rule (ours, so a shown chance is exact).
- **A total** is the roll plus the actor's terms: a skill level
  ([skills.md](skills.md), section 3), an attribute modifier
  ([attributes.md](attributes.md), section 1), pool modifiers, conditions
  and the situation, every one an integer.
- **Against a difficulty:** outcome = total - difficulty. Difficulties
  (ours): 5 trivial, 10 easy, 15 ordinary, 20 hard, 25 very hard, 30
  heroic.
- **Opposed:** outcome = one side's total - the other's. A tie is 0,
  nothing happens, so the defender wins ties as in Palladium, and it reads
  as Jesse's wasted effort.

The outcome is a signed integer with its band of three
([skills.md](skills.md), section 7).

## 3. The generic check

`check(actor, skill, specialization, attribute, difficulty, terms) ->
outcome`. Any skill, a universe's own included, can be checked this way
(Jesse, "both ways"). If the skill conceals failure, the caller gets the
outcome and the shown result says only what happened (Jesse's
interrogation).

## 4. Melee attack

`melee_attack(attacker, weapon, target, maneuver, part) -> result`

**Attack total** (Jesse's attack value, note 10): d20 + `mod(Dex)` +
melee level (the weapon's specialization) + `stamina_mod` + conditions
+ the weapon's `accuracy` + the maneuver's term + the situation (ours:
+2 from above or behind, -2 prone).

**Defence total**, by the defender's reaction (section 6):

| Reaction | Defence total | Cost | What it does |
| --- | --- | --- | --- |
| dodge | d20 + dodge level + `mod(Spd)` + conditions | 25 action points | an outcome of 0 or less is no hit |
| roll with it | d20 + dodge level + `mod(Dex)` + conditions | 10 | an outcome of 0 or less still hits, at half damage, as a graze |
| counter | 10 + `mod(Dex)` (no roll) | the defender's attack cost | the attack resolves as usual, then the defender attacks back at once |
| none | 10 + `mod(Dex)` (no roll) | 0 | |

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
| 3 | good hit | damage + one more weapon die |
| 4 or more | critical | double damage, and it goes straight to HP (Jesse's pointwells) |

**Where it lands:** a roll on the target's body parts by their `size`
shares ([entity-model.md](entity-model.md), section 4), unless the
attack is called.

**Costs:** the weapon's action points and 5 Stamina (Jesse: melee spends
Stamina).

## 5. Ranged attack

`ranged_attack(shooter, weapon, ammo, target_point, shots, aim) -> results`

**Attack total:** d20 + `mod(Dex)` + marksmanship level (the weapon's
specialization) + `focus_mod` + conditions + the weapon's `accuracy` +
aim - recoil.

**Difficulty** (ours): 10, plus 1 per full `range_increment` of the
weapon to the target, plus cover (half +2, three-quarters +5, full: no
direct shot, note 10), plus size (tiny +4, small +2, medium 0, large -2,
huge -4, gargantuan -6), plus 2 if the target moved this turn.

**No dodge against bullets and beams** (ours): a ranged attack from a
firearm or energy weapon is rolled against the difficulty, so its chance
can be shown exactly. Thrown things and slow projectiles (arrows) may be
dodged as in section 4.

**Shown chance** (Jesse: ranged may show a chance like CDDA, melee does
not): per-mille, `(20 - (difficulty - terms)) * 50`, kept to 0 to 1000 (a hit needs an outcome of 1 or more).
It is computed from the same terms as the roll, so it matches the
measured rate (note 10's test).

**Aim:** each 25 action points spent aiming adds 1, up to the weapon's
`aim_max` (ours).

**Recoil** (CDDA's way, ours for the numbers): each shot adds the
weapon's `recoil` to the shooter's recoil; recoil halves at the start of
the shooter's turn; a burst rolls each shot with the recoil so far.

**A miss flies on** along the line of fire (note 14) to the weapon's
range, and can hit the next thing in the line with a new roll at
difficulty + 5 (ours).

Hit tiers as in section 4. Ballistic damage goes straight to HP (Jesse).
**Costs:** the weapon's action points per shot and 5 Focus per attack
(Jesse: ranged spends Focus).

## 6. Stance, reactions and maneuvers

- **Stance:** each actor has a default reaction (dodge, roll with it,
  counter or none) and a reaction limit per turn (ours: 1 + dodge level /
  3). The player sets the defaults; in a finer combat mode the player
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
where" (note 10). The attacker's own targeting follows note 10: "can see"
allows a direct attack, "knows where" only an indirect one (a grenade).
Stealth's own check comes with the stealth review, later.

## 8. Vehicle control

`control_check(driver, vehicle, steps, velocity) -> outcome`: driving or
piloting, by the vehicle's kind. See [vehicles.md](vehicles.md), section
4, for when it is called and what its outcome does.

## 9. Tests

- Over 100,000 seeded ranged attacks at each shown chance from 50 to 950,
  the measured hit rate is within 1 per cent of the shown chance.
- Melee never produces a shown chance.
- A tie in an opposed roll is outcome 0 and nothing happens.
- A defender with no action points, or unaware of the attack, can't
  react; one that dodges with outcome 0 or less is not hit.
- Roll with it halves damage; counter takes the hit and answers it.
- Two actors with the same sheet, the player character and an NPC, get
  the same totals for the same attack.
- A critical melee hit reaches HP with PDC full; a ballistic graze does
  too.
- Recoil halves each turn; a five-shot burst rolls with rising recoil.

## 10. Versions

This is resolution 1. The functions' names and parameters are engine
API; a change that alters results for the same terms raises the version
and is noted in the plan.
