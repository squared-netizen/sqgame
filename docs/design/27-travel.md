# 27. Travel and fast-forward

Status: accepted 2026-12-22 (group acceptance, see README). Review entry 27 in the plan's Sprint 1.

Long trips in any mode, chosen on the world map, run fast with the game
stopping when a choice is needed or something happens, and generating only
what the trip needs.

## 1. Jesse's vision

From his notes of 2026-12-18 (the plan's summary): travel on foot,
mounted, by land vehicle, boat, ship, aircraft, spacecraft, teleport or
portal; pick a square or a destination on the world map, or a named place
from a list or a search; a route finder for that mode takes the first
suitable route, straight where it can, or follows waypoints; the game
fast-forwards and stops when a choice is needed or an event fires;
unexplored land is crossed region by region, the player choosing each
next step; roads are followed until they branch; only the terrain the trip
needs is generated.

## 2. What exists

**CDDA:** auto-travel on the overmap (part of its pathfinding), stopping
when a monster comes into view; the generic A* at overmap scale.

**Strategy and RPG travel** (general knowledge): Mount and Blade's world
map travel with encounters; Fallout's world map with random encounters;
Aurora 4X's time advancing until an interrupt.

## 3. Responsibilities

Route finding at block and region scale per mode, waypoints, region by
region crossing of unexplored land, stop conditions (an event, a threat
seen, a choice, a need such as hunger), fast-forward through the
scheduler (6), and generating only the blocks along the route (4, 5). A
trip that does not cross the ground, such as an orbital shuttle from the
frontier fort to First Landing, generates nothing between its ends
(Jesse, 2026-12-22: "the path from there to First Landing is
irrelevant").

It must never generate the whole map, or skip an event that should stop
the trip.

## 4. Data

Travel order (mode, destination, waypoints, stop rules), route (blocks),
progress.

## 5. Inputs and outputs

Reads the world map and networks (4), the traveller's vehicle or mount
(9), fog; asks 6 to fast-forward and 28 to catch up places passed; stops
and hands back to the player.

## 6. Equivalence classes and transitions

Trip state: planning, travelling, stopped (event, choice, threat, need),
arrived, abandoned.

## 7. Boundaries

13 inside the bubble; 4 and 5 for what is generated; 6 for time; 28 for
catch-up; 31 dramas may place events on the route.

## 8. How the editor controls it

The debug console teleports, sets stop rules and shows a planned route.

## 9. Tests that prove it

Only blocks along the route are generated; each stop condition stops the
trip; a road is followed until it branches; the first suitable route is
taken without searching the whole world.

## 10. Proposal

As Jesse describes; a first-suitable route finder (greedy with A* over
networks), stop rules as data per campaign.

## 11. Open questions

None for Jesse; his notes settle it.

## 12. End goal and extension options

Needed as above. Extension: space travel between systems (20).

## Sources

- Jesse's world notes in this repo (`docs/research/world-design-notes.md`).
- CDDA auto-travel: general knowledge and the earlier research.
