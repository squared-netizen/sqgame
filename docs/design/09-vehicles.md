# 9. Vehicles and ships built from parts

Status: accepted 2026-12-22 (group acceptance, see README). Review entry 9 in the plan's Sprint 1.

Things you ride or crew: carts, cars, mechs, boats, aircraft, starships,
built from parts on a grid of their own, moving across the tile map.

## 1. Jesse's vision

Travel at every scale: mounted, land vehicle, boat, ship, aircraft,
spacecraft (2026-12-18). Ships built from components with crew at stations
(the plan's space Could). His drama example has a construction mech
factory (2026-12-20).

## 2. What exists

**CDDA** (about 29,400 lines; `doc/JSON/VEHICLES_JSON.md`, read
2026-12-22): a vehicle is a grid of positions, each holding a stack of
parts in a set order (frame, then mounts, then wheels, seats, tanks,
controls); prototypes spawn stock vehicles, saved afterwards in another
format; parts have variants; tools can be attached. Speed comes from
engine power against mass and wheel drag. Players love building vehicles
and complain about the code's weight and the physics' oddities at speed.

**Starfinder and Star Fleet Battles** (earlier research): ships on a grid,
turns in phases (engineering, helm, gunnery).

**BattleTech:** a tonnage budget shared by engine, armour, heat sinks and
weapons (see note 30).

## 3. Responsibilities

A vehicle as an object (7) with a part grid; parts as components (11);
movement across tiles with facing and speed; crew stations; fuel and
power; damage per part; boarding and riding. Ships use the same model;
their interiors are z-level tile maps (20).

It must never move a vehicle through a tile without asking the tile map
and the entities on it.

## 4. Data

```text
VehicleKind  frame family (30) for designs, or a prototype grid of parts
Vehicle      entity + part grid (position -> part stack) + heading (one of
             eight, 45 degrees apart) + velocity (whole tiles per turn)
Part         component (11) with role: frame, mount, wheel, engine, tank,
             seat, control, weapon, station, ...
```

## 5. Inputs and outputs

Gives: drive, steer, board, leave, fit and remove parts, and the vehicle's
stats from its parts. Writes: its own position and parts; asks 3 and 7 to
move through tiles.

## 6. Equivalence classes and transitions

Motion: parked, moving, skidding, crashed. Moving keeps its velocity from
turn to turn: engines and brakes change it a step at a time, and with no
input the vehicle coasts. Steering turns the heading one 45-degree step,
never a 90-degree snap (Jesse, 2026-12-22, open question 1); maybe
spacecraft and some aircraft can snap turn, set in their data. Handling
sets the most steps per turn, falling with velocity; turning harder takes
a Driving check, and failing it skids (his pick, "Limit plus risk"). Part
condition per part.
Control: uncrewed, driven, autopiloted.

## 7. Boundaries

11 and 30 build and design; 13 and 27 route; 10 for collisions and
weapons; 20 for ships and space phases.

## 8. How the editor controls it

Prototype grids edited like small maps; the debug console spawns and
repairs vehicles.

## 9. Tests that prove it

Stats equal the sum of their parts by the declared relations; a part
removed changes stats by its share; a moving vehicle stops at a wall
with damage by speed and mass; boarding and leaving keep the rider's
single place.

Vehicle piloting is one of the core systems every universe shares (Jesse,
2026-12-22): its resolution functions (control checks, manoeuvres,
collisions) are invariant, and a cart, a mech and a starship differ only
in the parameters they pass.

## 10. Proposal

CDDA's part grid and stacking order, with stats from the design skill's
relations (30) so vehicles can be designed in play.

## 11. Open questions

1. Settled 2026-12-22. Asked to pick tile by tile, whole-number momentum
   with eight headings, or CDDA-style sub-tile momentum, Jesse answered:
   "I dont know. I dont want turns to be 90 degree angles. 45 degree may
   be fine. but your whole number momentum sounds fine otherwise." So:
   whole-number momentum, eight headings, and a vehicle turns 45 degrees
   at a time. He was unsure, so this stays easy to revisit. A minute
   later he added, tentatively: "Well maybe space craft and some aircraft
   can snap turn." So 45-degree steps are the default, and a vehicle's
   data may allow sharper turns. Turn rate at speed, settled the same
   day, his pick "Limit plus risk" (the option's label): each vehicle's
   handling sets the most 45-degree steps it can turn in one turn, and
   that limit drops as velocity rises; the driver may turn harder than
   the limit with a Driving (or Piloting) check, and a failed check
   means a skid. A craft that can snap turn has a limit that doesn't
   drop.

## 12. End goal and extension options

Needed: part grids, driving, damage, crew stations. Extension: ships and
mechs as large families; space phases (20).

## Sources

- CDDA `doc/JSON/VEHICLES_JSON.md`, read 2026-12-22.
- Earlier research in this repo (`docs/research/editor-player.md` 5.6).
