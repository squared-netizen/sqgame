# 14. Sight, light and sound

Status: accepted 2026-12-22 (group acceptance, see README). Review entry 14 in the plan's Sprint 1.

What each agent and creature can see and hear: field of view, light
levels, line of fire, and noise that travels.

## 1. Jesse's vision

A thief mode, "think Thief or Hitman" (2026-12-20): stealth needs light,
sight and sound modelled well. Fog of war on the map (world notes).

## 2. What exists

**CDDA:** recursive shadowcasting per octant (`shadowcasting`, 829 lines,
free of the game); a light map (`lightmap.cpp`, 1,932 lines) reading the
map, vehicles, weather and creatures; sounds (about 3,200 lines) with
volume and description, heard by distance.

**GridWorld:** cell-by-cell line of sight; floors block the level below
except at stairs; a diagonal squeeze between two walls blocks; `reveal`
marks tiles seen.

**Thief** (general knowledge): a light gem showing how visible you are,
and surfaces with different footstep noise; the reference for stealth
feedback.

Jesse, 2026-12-22: perception is a derived attribute whose modifier comes
from IQ and whose current value falls as the agent's focus falls (system
29).

**Stealth is an invariant core system** (Jesse, 2026-12-22): "stealth is
an invariant, every universe will have it." One fixed resolution function
decides success or failure: an opposed check of the sneaking agent's
stealth skill against each observer's perception and awareness, with
light and noise from this system as parameters. Activities supply the
sides (skulking against guarding: "security guards doing a guard
activity would be the agents opponent for the sealth activity"). Context
decides what a noticed sneak leads to: in a fast-food restaurant NPCs
note it as weird behaviour; in a corporate high-rise an agent may call
security.

**Awareness is two states** (Jesse, 2026-12-22: "A state", then "Yes,
both"), held by every creature:

- **Alertness:** how watchful an agent is right now, an integer set by its
  activity (a guard on duty high, someone eating lunch low) and raised by
  noise or anything odd. It feeds the stealth check.
- **Awareness of a creature:** one value per pair, in integer steps:
  unaware; knows it's around (it changed cover with a successful stealth
  check, so the agent knows something is skulking about but not where);
  knows where (behind cover, out of direct observation, but known to be
  there); can see it. Only "can see it" allows a direct attack; "knows
  where" allows indirect ones such as grenades; "knows it's around"
  allows neither.

Seeing and knowing are separate: hidden behind cover is not unknown.

## 3. Responsibilities

Field of view per viewer (shadowcasting across z-levels), light from
sources and daylight, visibility of an entity from light, cover and
movement, line of fire, noise events with volume that fall off with
distance and walls, hearing.

It must never decide what an agent believes (23 does, from what this
system says it saw and heard).

## 4. Data

Light per cell (in the cell's light byte, 3), light sources, viewer
profiles (sight range and night vision from the body's senses, scaled by
current Perception, 29), noise events (point, volume, kind). All integers:
light levels, ranges in tiles, volumes in steps.

## 5. Inputs and outputs

Gives `visible(viewer)`, `can_see(a, b)`, `light(point)`,
`visibility(entity)` (the light gem), `emit(noise)`, `heard(listener)`.

## 6. Equivalence classes and transitions

Tile to a viewer: unseen, remembered, visible. Entity visibility: hidden,
glimpsed, seen. Light bands: dark, dim, lit, bright.

## 7. Boundaries

3 tiles and light byte, 6 daylight and weather, 23 memories of what was
seen, 10 line of fire, 18 shows the light gem.

## 8. How the editor controls it

The debug console shows any viewer's field of view, the light map and
recent noises.

## 9. Tests that prove it

Shadowcasting symmetric on table maps; floors block the level below except
at stairs; a lit intruder is seen at a longer range than a dark one by the
rule; noise through a wall is quieter by its rule.

## 10. Proposal

CDDA's shadowcasting, a light map written for sqgame's cells, sound
events, and a visibility value for stealth; the stealth resolution
function as an opposed check (stealth skill against perception and
awareness), with the observer's reaction decided by the place and the
observer's activity (21).

## 11. Open questions

1. Settled 2026-12-22: awareness is two states every creature has,
   alertness and awareness of each other creature.

## 12. End goal and extension options

Needed as above. Extension: smell (CDDA has scent) if a universe wants it.

## Sources

- Earlier research in this repo (`docs/research/sqgame.md` 1.8).
- GridWorld README in this repo.
