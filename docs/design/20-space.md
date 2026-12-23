# 20. Space: galaxy, jump points, survey, ship design, ship combat, colonies

Status: accepted 2026-12-22 (group acceptance, see README). Review entry 20 in the plan's Sprint 1.

The later space game's systems, on squares and in turns like everything
else, as more levels of the same world tree.

## 1. Jesse's vision

Space exploration in the style of Aurora 4X, but turn-based and in 2D;
no Endless Sky code (2026-12-17). Squares in space too (2026-12-17). Each
dimension has a galaxy, even an empty one (question 6). His first setting
is a far colony with a station and three planets (2026-12-18).

## 2. What exists

From the earlier research (`docs/research/editor-player.md` section 5):
**Aurora 4X** models survey, jump points, colonies, production and ship
design from components, with SpaceMaster mode for editing; time moves in
chosen increments until an interrupt. **Starfinder and Star Fleet Battles**
put ships on a grid with facing and turns in phases (engineering, helm,
gunnery).

## 3. Responsibilities

Galaxy and star system maps as single-level square maps (2, 4); jump
points; survey revealing bodies and resources; ships as vehicles (9)
designed with the design skill (30) and crewed at stations; ship combat on
a square grid in phases with facing; colonies as level records (28)
producing by process (11).

It must never break the tiles-and-turns constraint.

## 4. Data

Galaxy (systems, jump links), system (bodies, positions on its grid),
survey state, ship (vehicle with stations), colony (level record).

## 5. Inputs and outputs

Uses 2, 4, 9, 11, 28, 30 at larger scales; 27 for travel between systems.

## 6. Equivalence classes and transitions

Body: unknown, detected, surveyed, settled. Ship phase: engineering, helm,
gunnery. Colony: outpost, settlement, city (28's levels).

## 7. Boundaries

As above; nothing new beyond larger scales of existing systems.

## 8. How the editor controls it

Galaxies and systems as data; SpaceMaster-style editing through the debug
console (19).

## 9. Tests that prove it

Jump links are symmetric unless marked one-way; survey reveals only what
the sensor rules allow; a ship's phases run in order each turn.

**In the first slice** (Jesse, 2026-12-22): the colony's star system,
with travel between the planet, its moons and the station, so the map
system proves it can handle very different scales early. Jump points,
other systems, survey and colonies at scale stay later. Ships and the
station are their own 1 m grids placed in the system map (nested grids,
note 2).

## 10. Proposal

Updated 2026-12-23 (`docs/specs/map-model.md`): space grids have
z-levels (Jesse: "i want space to use z levels as well."), a hull breach
opens a ship to space as in CDDA, and near the player character a 1 m
"local space" grid is made around vessels and stations (Jesse, "Local
space"), while the coarse system grid is for travel.

Treat space as more levels and scales of the systems already designed,
not a separate engine; review it fully after the first game, as the plan's
Could says.

## 11. Open questions

None now; it waits for the first game.

## 12. End goal and extension options

The plan's Could list. Extension: universes add hull and component
families.

## Sources

- Earlier research in this repo (`docs/research/editor-player.md`
  sections 5.1 to 5.6).
