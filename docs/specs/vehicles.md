# Vehicles, vessels and crossing grids

Version 1. Status: accepted 2026-12-23 (Jesse, "Accept vehicles"), including
the parts marked ours. Sprint 3. Design notes 9, 20, 3;
[map-model.md](map-model.md), sections 2 and 3. Parts marked "ours" are
our proposals, including every number below.

Things you ride or crew, built from parts: their grid, parts, motion,
turning and crashes, and the Sprint 2 parts that waited for entities:
moving between grids, hull breaches, air leaking out, and local space.

## 1. A vehicle is a vessel grid

The map model says a vessel is "a ship, station or vehicle interior" and
that a vehicle on a planet is placed in its parent the same way a ship is
in a star system (map-model.md, sections 2 and 3). So every vehicle, from
a cart to a starship, is (ours):

- an **object entity** with a `Vehicle` component (heading, velocity,
  controls, the totals of its parts), and
- its own **vessel grid** of 1 m cells with z-levels, placed in its
  parent grid at a position and a facing.

Its parts are items installed in its cells, a stack per cell in CDDA's
order (frame first, then the rest; note 9). Each cell's terrain and
furniture come from its stack (ours): a frame with a floor gives a floor,
a hull part a wall on that side, a seat a seat, so movement, sight and
damage read a vessel's cells like any others. Riders stand or sit on the
vessel grid ([entity-model.md](entity-model.md), section 2).

Note 9 calls a vehicle "an object with a part grid" and the map model
calls it a grid of its own. We read these as one thing: the part grid is
the vessel grid (our reading).

## 2. Parts

An item's `vehicle_part` role ([items.md](items.md), section 2): a role
and its stats, all integers (ours for the list):

| Role | Stats |
| --- | --- |
| `frame` | none; every cell has one first |
| `floor` | the cell is walkable |
| `hull` | which sides of the cell it closes (N, E, S, W, up, down) |
| `door`, `hatch` | as hull, but opens; a hatch is up or down |
| `window` | as hull, but see-through |
| `wheel`, `track`, `thruster` | `max_velocity` (tiles per turn), `grip` |
| `engine` | `power_w`, `fuel_type`, `fuel_per_turn` (millilitres or charge) |
| `tank`, `battery` | `fuel_type`, `capacity` |
| `seat` | riders it holds |
| `controls` | `skill` (driving or piloting) and its specialization |
| `armour_plate` | adds its DR and SDC to the cell's side |
| `mount`, `station` | what can be fitted (a weapon) and who crews it |

The vehicle's totals (mass, power, the lowest `max_velocity` of its
movers, fuel) are the sums and minimums of its working parts (note 9's
test: stats are the sum of their parts). A broken part stops counting.

A vehicle record (kind `vehicle`) gives a prototype: its cells and each
cell's part stack, plus `handling`, `handling_falls` and `snap_turn`
(section 4). A vehicle made in play saves its cells like any grid (ours,
as CDDA saves stock vehicles in another form from their prototypes).

## 3. Motion

Whole-number momentum and eight headings (Jesse, 2026-12-22):

- **Velocity** is whole tiles per turn, forward positive, reverse
  negative, never past the movers' `max_velocity`.
- **Throttle** (the `drive` verb, [verbs.md](verbs.md)): +1 adds the
  vehicle's acceleration, `max(1, power_w / mass_kg / 50)` tiles per turn
  (ours); -1 brakes by twice that.
- **Coasting:** with no throttle a ground or water vehicle loses 1 a turn
  to drag; in space it keeps its velocity (ours).
- **Moving:** each turn the vehicle moves its velocity in tiles along its
  heading, one tile at a time, asking the parent grid and the entities
  on it at each tile (note 9: never through a tile without asking).

## 4. Turning

Jesse (2026-12-22): turns are 45-degree steps, never a 90-degree snap,
with "Limit plus risk".

- **Limit:** the most steps a vehicle can turn in one turn is
  `handling - velocity / handling_falls`, at least 0 (ours for the
  formula). A vehicle whose data sets `snap_turn` (some spacecraft and
  aircraft, Jesse's "maybe") keeps its `handling` at every speed.
- **Harder than the limit:** a control check
  ([resolution.md](resolution.md), section 8): driving or piloting, by the
  controls' skill, against difficulty `10 + 3 * steps_over + velocity / 5`
  (ours). Outcome 1 or more: the turn happens. 0: it doesn't (wasted
  effort). Negative: a **skid**: the vehicle slides half its velocity
  along its old heading, its heading moves one step further than the turn
  tried (it spins out), and its velocity halves (ours). No chance is
  involved (Jesse, "No dice").

## 5. Crashes

Moving into a tile that is blocked (terrain, furniture or another
entity) is a collision (ours for the numbers): both the vehicle's front
part on that side and the thing hit take bash damage `mass_kg *
velocity / 100` with PV `velocity / 10` ([damage.md](damage.md)). If the
thing hit doesn't break, the vehicle stops; if it breaks, the vehicle
goes on with velocity lowered by the thing's SDC / 10. Riders take a
tenth of the vehicle's damage as bash, unless a seat says it holds them
(a belt).

## 6. Placing and crossing between grids

- **Placing** (map-model.md, section 3): a vessel's cell `(x, y)` lands on
  a parent cell by its heading. For headings 0, 2, 4 and 6 it is a
  quarter turn. For the odd headings it is a 45-degree shear: each row of
  the vehicle shifts one cell sideways from the row ahead of it, so the
  vehicle covers a parallelogram and every vessel cell lands on its own
  parent cell (ours; CDDA's rounding at 45 degrees can put two parts on
  one tile).
- **Space positions:** in a space grid, whose cells are coarse, a vessel
  also keeps an offset inside its cell in millimetres, a 64-bit integer
  per axis (ours), so two ships in the same coarse cell know how far
  apart they are.
- **Crossing** ([entity-model.md](entity-model.md), section 7): from a
  vessel cell whose side is open (an open door or hatch, or a broken
  hull) a step outward lands on the parent cell beside it by the placing,
  or in local space when the parent is a space grid. Stepping back in
  works the same way. The engine makes the link; no author places a
  trigger (map-model.md, ours).

## 7. Local space

Jesse (2026-12-23, "Local space"): a 1 m grid of open space with
z-levels around a vessel or station when the player character is near.

- **Made** when the player character's vessel or station is in space, or
  the player character steps out of one (ours). Its default cell is
  vacuum.
- **Holds** every vessel within 1 km of the player character's, placed by
  their offsets (section 6), so two ships near each other share one
  local space (ours for the distance).
- **Grows** by chunks as things move outward, and is **folded away** when
  the player character leaves it, keeping what lasts (a wreck, a drifting
  body) as stored chunks or lasting differences (map-model.md).

## 8. Air

Ours, for Sprint 3:

- A vessel's open cells form **compartments**: cells joined by open
  sides, split by closed doors and hull. Each compartment keeps its air
  as millilitres at standard pressure, and its pressure as per-mille of
  standard: the air over the compartment's open volume.
- **A breach to vacuum** (local space, a space grid, or a world whose
  default cell is vacuum) vents the compartment: it loses 2,000,000 ml a
  turn for each open breach cell. Opening a door joins two compartments
  and their air evens out at once.
- **Venting** puts a decompression field on the breach cells. Loose items
  and tiny or small creatures within 3 cells of a venting breach are
  pulled one cell toward it each turn, and out through it.
- **Pressure bands:** 800 or more is normal; 300 to 799 is thin (a
  Hypoxia condition that costs 1 Focus and 1 Stamina a turn); under 300
  is vacuum (a Vacuum condition: 1 HP a turn, lethal, without a sealed
  suit).
- A breach onto a world with air (a truck on the planet) doesn't vent.

## 9. Tests

- A vehicle's stats equal the sums of its parts; removing a wheel lowers
  them by its share; a broken engine stops counting.
- A vehicle turns one 45-degree step at a time, never more than its
  limit without a check; at speed the limit falls; a failed check skids,
  and the same failure from the same state always skids the same way.
- A snap-turn craft keeps its limit at every speed.
- Coasting on the ground slows by 1 a turn; in space it doesn't.
- A vehicle hits a wall: both take damage by mass and velocity, and a
  wall that holds stops it.
- At every heading, every vessel cell lands on its own parent cell.
- Boarding and leaving keep the rider on exactly one grid.
- A broken hull cell on a ship in space vents its compartment; a closed
  door keeps the next compartment's air; a creature walks out through the
  breach onto local space and back in.
- Two ships 500 m apart share one local space; 2 km apart, they don't.

## 10. Versions

This is vehicles 1. The `Vehicle` component and the compartments' air
are saved with their own versions.
