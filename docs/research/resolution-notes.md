# Jesse's notes on chance and resolution (2026-12-23)

Asked which dice every check and attack should roll (one d20, 3d6 or
2d10), while accepting the skills spec. His answer, word for word:

```text
oh. i almost forgot. Attribute modifiers act as skill bases and raw talent. So the skills act accordingly.

No dice. Dice are for tabletop games. 

No i want to use as little chance as we can get away with. For example an opposed check isnt about chance, a more skilled opponent who isnt disadvantaged and doesnt make any mistakes will likely always win a contest. I believe the "luck" comes with circumstances. There is some small chance in long ranged attacks, but think the details there should be small. A marksman knows what they are about and what they can and cant hit. But an opponents reaction, such as taking cover could make the shot more difficult or impossible. 

I am not entirely set on how this will work. but i know its doable. The situations possible in this game and the detail of simulation means that there is more then enough complexity to account for. We can use chance as an aggregator tool. Like determining what wound a being suffers from, but i think everything should just be functions and tests. The being gets a high enlugh dose of a bacteria they get sick, based the their actual attributes and current condition.
```

## Where it went

- `docs/specs/resolution.md`: checks and attacks are functions of the
  actors' values and circumstances; chance only picks among decided
  outcomes (hit location, which wound) and adds a small spread past a
  weapon's effective range.
- `docs/specs/skills.md`: a check adds the skill's attribute modifier as
  its base.
- `docs/specs/items.md` and `attributes.md`: weapon damage is a fixed
  amount, not dice; the human fist does 4.

## How it sits with earlier answers

- "Ranged maybe % like CDDA, melee not" (2026-12-22): now a chance shows
  only for long shots, where his small chance lives; within effective
  range the shooter sees hit or miss.
- Palladium's threat and reaction (2026-12-22) keeps its shape (dodge,
  roll with it, counter), with totals instead of d20 rolls.
- Outcomes as signed bands of three keep working: the margin between
  totals is the outcome.
- Two equal fighters tied on every exchange. Asked what breaks a tie
  (a tiny swing between near-equals, circumstances alone, or the attacker
  wins ties), he answered, word for word:

  ```text
  tiny swing. But things like going first will likely result in a win anyway. Same as circumstance. A being that blocks a strike more powerful then they thought when they should have dodged, or one who should have saved AP for a counter but did not determines the outcome. Somethings like crafting are better abstracted. The skill matters most, almoat completely. Butnas someone who has done a LOT of adhoc electrical repair i know that those skill has alot to dp with luck. Repairing a data cord becomes much more difficult if the break is by the plug for example.
  ```

  Folded into resolution.md section 2: a -1 to +1 swing only when
  totals are within 2.
- For crafting (system 11, later): skill decides "almoat completely", yet
  ad hoc repair "has alot to dp with luck". We read his example (a break
  by the plug) as luck living in the circumstances: where the fault lies
  is chosen by chance as an aggregator, and that sets the repair's
  difficulty, which the skill then meets as a function. To confirm when
  the crafting spec is written.

## Reactions, tiers and cover (2026-12-23)

His notes on the resolution spec, word for word:

```text
if a being is unaware of an attack they cannot react. unless they have psychic powers. or a warning sensor. Athough maybe it could work. I was thibking beings with ap left can always attempt to roll with. 

HP tiers is where randomness shines.

No dodging bullets but a trained (or fast) being can duck in cover or hit the deck. At which point your not dodging the bullets or beams but the shooter. Ok course this would require a clear line of sight or cover to hide behind. And it would have a speed and dex requirement. so someone loaded down with stuff is doomed.

reaction limit is determined by remaining ap.
```

Folded into resolution.md: no reaction count, only action points;
taking cover against ranged attacks; warning sensors and (later)
psychic powers let an unaware being react. Being asked one at a time:
whether roll with it works when unaware ("maybe it could work"):
"no with exceptions. like special training"; and "HP tiers" (asked whether the injury or the hit's tier): "The
injury". Earlier asked: whether "HP tiers" means the hit tiers or the injury a hit leaves.
