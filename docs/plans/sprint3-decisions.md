# Sprint 3: decisions we made

Jesse asked Sprint 3 to be built overnight on 2026-12-23 with the words
"If needed make decisions". These are the gaps the nine specs left, and
what we chose. **Every line here is ours, not Jesse's**; each is for his
review and can be changed in play. Numbers are tuned in play, as the specs
say.

## Bodies, attributes and skills

1. The attributes spec's test line "HP constant 3 gives 30" is a slip from
   an older formula. The test checks human HP base 20 giving 30 instead.
2. Universe skills are numbered 1000 plus their record number, so core
   skills keep fixed numbers. A `skill` record for a core skill may only
   change its text and whether it is shown.
3. Engine conditions (bleeding, stunned, prone and the rest) are a list in
   code for now; condition records come later.
4. The condition term on checks: -1 when Injured, down to -5; -2 when
   tired, -5 when exhausted.

## Entities and saving

5. An entity saves as one byte stream by world id (`Store::write` and
   `Store::read`, tested). Wiring that into the save's entity entries is
   left for the sprint that saves a whole game.
6. Hostility is a faction number on each being: different factions are
   hostile. It stands in for Sprint 9's ties.

## Combat and damage

7. A counter cannot itself be countered.
8. Cover: furniture in the last cell before the target gives +2 to the
   defence; "take cover" is a step that breaks line of sight.
9. Awareness: a being is aware of an attack it can see, feel or hear; a
   warning sensor doubles hearing range.
10. Terrain without a thickness value only marks a hit; it never stops a
    shot.
11. Energy damage burns (its injury table is the burn table).
12. The test that no damage is lost covers shots that pass through; other
    cases are covered by the pointwell tests.

## Verbs and items

13. **Changed by Jesse, 2026-12-23:** "No carry over points. only debit.
    otherwise, i forsee issues." Unspent points are lost at the end of a
    turn; only an activity's debt carries. (We had let leftover points
    carry, up to one budget.) A consequence to settle: a 71-point walking
    step fits once in a 100-point turn, so a walker covers 1 m a turn, not
    the 1.4 m that attributes.md's walking speed gives. The verbs spec's
    test now says 10 steps in 10 turns. Ways to close the gap later: a
    walking step of 50 points or less, or a move that covers 1.4 m.
14. First aid to stop bleeding is a trivial check; with bare hands it is
    at -4. First aid is refused when there is nothing to treat.
15. Inspect tells a mechanic more at driving or piloting level 3, and a
    medic more at first aid level 2.

## Vehicles, breaches and local space

16. Hull parts make the whole vessel cell a wall; per-side walls wait for
    the map model. Each part names the terrain or furniture it gives a
    cell.
17. Open cells on a space grid can be walked (a spacewalk costs 100 points
    a step).
18. Turning in place never collides; only moving does.
19. Braking stops at 0. Reversing waits for a later sprint.
20. Vacuum does 1 HP a turn and leaves no injury mark.
21. Local space holds only ships in the same space cell.

## Minds

22. Fear rises with HP lost while hostiles are about.
23. Odds are the threat difference, minus 2 for each extra hostile.
24. An idle being wanders a step, picked by chance (chance as an
    aggregator, as resolution.md allows).
25. The flee offer's base score (300) and bravery weight (600) are data in
    `offer/core.json`, to tune in play.
26. A test fight ends at a death, an incapacitation, or both sides losing
    track of each other for 5 turns.
27. Decision traces (the last 8 per agent) are a debugging record outside
    the Mind's budgets of 1 KB and 8 KB. They cost up to 56 KiB an agent,
    so `Game::tracing` turns them off; play can keep them for the agent
    inspector only.

## Measured (fight_test, release build, the cloud machine)

100 agents, 100 creatures and 1,000 objects on a 144 by 144 floor:

- the store's tables: 409 KiB; resident memory grew 2.6 MiB with the floor
- largest Mind: 204 bytes, named or background
- what one agent saw this turn: up to 5 KiB
- one agent's last 8 traces: up to 56 KiB (off with `Game::tracing`)
- largest creature: 470 bytes; agents in all: 1.5 MiB with traces
- a turn of all 200 beings: about 30 ms
