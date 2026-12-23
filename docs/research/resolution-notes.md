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
- Open: two equal fighters tie on every exchange, and a tie means nothing
  happens. Asked next.
