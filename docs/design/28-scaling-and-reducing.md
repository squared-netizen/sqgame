# 28. Top-down world simulation: scaling and reducing

Status: accepted 2026-12-22 (group acceptance, see README). Review entry 28 in the plan's Sprint 1.
Also covers the reality bubble and world size; the world map itself is
entry 4.

How sqgame simulates a whole universe on a phone: in full detail only
where the player is, in aggregate everywhere else, and with rules for
moving between the two (scaling up and reducing down) and for catching a
place up when the player comes back.

## 1. Jesse's vision

> The cast [...] (not to be confused with up or down casting; i guess we
> could refer to it as scaling and reducing, becuase transformation
> functions just sounds too vague). (2026-12-20)

```text
reality bubble lowest level of sim
   modes: Social (slice of life), tactical (think xcom),
          survival (think C:DDA), thief (Think Thief or Hitman)
upcastes to -> faction / ecosystem scale
   modes: camp, faction, business, organization
upcasts to -> Empire scale
   modes: Nations, Worlds, Governments, Warfare
Universe scale
   ? meta game info? note sure
```
(his levels of 2026-12-20, condensed)

> A place is simulated only as finely as it matters: an office tower is a
> productivity modifier for its city until the player enters its region;
> then it gets staff, managers, schedules and a tycoon-style simulation
> the player can join, and its state is kept and brought up to date when
> they come back, years later. (the plan's summary of his notes of
> 2026-12-18)

> As thenpc drags the reality bubble around , mixed with the dramas, and
> the macro simulation creates the story, the setting and the narrative.
> (2026-12-21)

His question of 2026-12-20: one byte a tile would make a world about
400 GB; how does CDDA manage?

## 2. What exists

**CDDA:** the reality bubble is 11 by 11 submaps of 12 by 12 tiles
(132 by 132 tiles) on each of 21 z-levels; only it is simulated tile by
tile. The overmap is generated lazily, 180 by 180 overmap tiles at a time,
as the player approaches; submaps are generated on first visit and saved;
submaps that are all one terrain are stored compactly. When the player
returns, items, crops and fields catch up on the time that passed. Monster
groups on the overmap move coarsely. (From the earlier research,
`docs/research/sqgame.md` section 1.4, and the channel's answer of
2026-12-20.)

**Dwarf Fortress:** the world keeps living during play (succession,
conquest, armies and adventurers on the world map), reported to the
player as news and rumours; some groups teleport.

**S.T.A.L.K.E.R.:** characters within about 150 metres are online (full
detail); the rest are offline, with abstract combat decided by a formula
and travel on a global graph. The developers' admitted costs: simplified
needs, imitation team behaviour.

**X4, Mount and Blade, Kenshi** (general knowledge): out-of-sight battles
and trade resolved by formula; players notice when the formula and the
detailed fight disagree (a fleet that wins off-screen loses when watched).

**GridWorld:** a cell is 8 bytes; visited maps stay in memory frozen; only
the active map is simulated.

The numbers behind Jesse's question, at 8 bytes a tile and one level:

| Area | Tiles (1 m each) | Raw size |
| --- | --- | --- |
| The bubble, 132 × 132 × 21 levels | 365,904 | 2.9 MB |
| One square kilometre | 1,000,000 | 8 MB |
| An Earth-sized surface | 5.1 × 10^14 | 4 PB |

So nothing planet-sized can exist as tiles. Only visited places are
tiles; everything else is aggregate records and generation rules.

## 3. Responsibilities

- **Levels:** the four of Jesse's notes, each with its own representation
  and update rate:
  1. **Reality bubble:** tiles and entities at full detail, every turn.
  2. **Faction and ecosystem:** places, groups and facilities as records
     with counts and stocks (a camp's people, a business's output, a
     herd's size), updated every few hours of game time.
  3. **Empire:** worlds, nations and governments as aggregates (population,
     production, armies, relations), updated every few days.
  4. **Universe:** meta state (dimensions, rules in force, galaxy-scale
     facts), updated rarely.
- **Reducing** (down): making detail from an aggregate that matches it. A
  city's counted factories become real factories with staff when the
  player's region gets there, and their sum equals the count.
- **Scaling** (up): folding detail back into the aggregate when the player
  leaves, keeping what the player changed as a lasting difference.
- **Catch-up:** bringing a place up to date when it comes back into the
  bubble, by formula for steady processes (growth, decay, production) and
  by sampling for rare events. Fast-forward is the fallback, not the
  plan (Jesse, 2026-12-22: "fast forward but we use priorities and
  sophisticated caching to male sure we dont need to";
  `docs/research/simulation-priority-notes.md`).
- **Priority** (Jesse, 2026-12-22): regions and ecosystems where the PC
  spends game time get priority caching and priority simulation, so they
  stay up to date and dramas resolve there first. In his example the PC
  lives in a cave between a forest and a bog; normally only one would be
  reduced and the other scaled, to save compute, but both stay reduced and
  current because the PC spends so much time there. Accepted with group 5
  (2026-12-22): where Cast members live also raises priority (his
  example: First Landing, where most elites are, and the nearby fort,
  where most of the Cast are likely to live). "Nearby" is the PC's
  frame: the fort is on the frontier, hundreds of miles from First
  Landing, and the land between is mostly never created (4, 27).
- **The bubble:** its size and how it follows the player character, and
  the four modes inside it.
- **World size:** what is generated, what is stored, and the disk budget.

It must never: count a Cast member away (31); let an aggregate and its
detail disagree once both exist (the reduce rule must match the totals);
or simulate detail outside the bubble.

## 4. Data

```text
Level record   place or group id, level, parent, counts by template,
               stocks by material, facilities by process (11),
               last updated (turn), lasting differences
Reduce rule    data: from a record and its counts, which templates and
               placements make the detail (uses map generation, 5)
Scale rule     data: what detail folds into which counts and stocks
Catch-up rule  per process: a closed-form function of elapsed time, or an
               event rate for sampling, in integer arithmetic (rates as
               counts per period, Jesse's integer rule)
Stored chunk   a generated area of tiles, compressed (uniform chunks as
               one value, otherwise run-length), plus its differences
```

RAM: the bubble's cells are about 3 MB; its entities are the real cost
(system 7's budgets). Level records are small (a few hundred bytes each)
and paged by region.

Disk: generated chunks are stored on first visit, compressed, so the disk
grows with the area visited, not the world's size, under the 20 GB cap
the plan sets as a setting. An estimate to check in Sprint 2: at around
1 MB a square kilometre per surface level after compression, 20 GB holds
roughly 20,000 square kilometres visited.

## 5. Inputs and outputs

- Reads: world limits and resources (4), crafting capacity per process
  (11), agents' summaries (7, 21), dramas' proposals (31).
- Gives: `reduce(region)`, `scale(region)`, `catch_up(region, now)`,
  `bubble()` (the region set at full detail), and the level records the
  macro simulation and dramas read.
- Writes: level records; entities through system 7's detail switch; tiles
  through map generation (5) and the tile map (3).

## 6. Equivalence classes and transitions

- **A place's detail:** aggregate only, reduced (tiles and entities
  exist), frozen (reduced, out of the bubble, waiting), scaled back
  (aggregate with lasting differences). Transitions: the bubble arrives
  (reduce or unfreeze and catch up); the bubble leaves (freeze); long
  absence or memory pressure (scale back).
- **Levels:** bubble, faction, empire, universe. A record moves up a level
  only by scaling and down only by reducing.
- **Bubble modes:** social, tactical, survival, thief. Jesse
  (2026-12-22): "views, but things like turns remain constant." Modes are
  views of one simulation and, as he settled later that day, "Interface
  only": a mode changes which verbs the swipe keys and drawers hold and
  which panels show, and nothing else (no bonuses, states or verb
  behaviour). States come from activities (skulking, guarding). A turn is
  the same length in every mode; the number of turns an action takes a PC
  or NPC varies with the activity. Switched by the situation (a threat
  starts tactical) and by the player.

## 7. Boundaries

- **4 World map and 5 Map generation:** own the shape of the world and how
  tiles are made; this system decides when.
- **7 Entities:** performs the detail switch for each entity.
- **11 Crafting:** reports capacity; this system counts output.
- **27 Travel:** fast-forward runs catch-up along the route.
- **31 Cast and dramas:** run on the faction and empire levels; never lose
  a Cast member to counting.
- **6 Turns and the scheduler:** each level's update rate.
- **15 Saving:** stores records, chunks and differences.

## 8. How the editor controls it

Reduce, scale and catch-up rules are universe data. The debug console
shows the level tree for any place, its counts and lasting differences,
can force a reduce or scale, and can jump time on a region to test
catch-up.

## 9. Tests that prove it

- **Totals match:** reduce a city record with 12 factories and get 12
  factories; scale it back and get 12, plus any the player built.
- **Differences last:** break a wall, leave, scale the region up, come
  back: the wall is still broken.
- **Catch-up by formula:** a field planted and left for a season has
  grown as the growth function says, whether the player stayed or left.
- **No detail outside the bubble:** a long headless run never creates a
  tile or a full entity outside the bubble.
- **Disk grows with visits:** walking a straight line for an hour of game
  time adds disk in proportion to the area seen, not to the world.
- **The bubble's RAM:** measured on the phone with a full bubble.

## 10. Proposal

1. Jesse's four levels, each with its own records and update rate.
2. Reduce and scale as data-driven rules that keep totals equal, with the
   player's changes stored as lasting differences.
3. Catch-up by closed-form functions for steady processes and sampling for
   rare events, as CDDA and Dwarf Fortress do.
4. A bubble the size of CDDA's (132 by 132 tiles, all z-levels) to start,
   measured on the phone in Sprint 4.
5. Generated chunks stored compressed on first visit, CDDA's way, rather
   than regenerated from seeds, which fits Jesse's choice not to chase
   reproducibility.
6. The four bubble modes as interface only (view and controls), as Jesse
   settled.

## 11. Open questions

1. Settled 2026-12-22: modes are interface only, with constant turns;
   states come from activities, never from the mode.
2. Settled 2026-12-22, his words "Big picture": the universe level holds
   setting-wide facts (dimensions and the rules in force in each,
   galaxy-scale facts and events) that change rarely; a meta-game layer
   (campaign progress, a chronicle, unlocks) can come later if a game
   needs one.
3. Settled by Jesse's Dec 20 words, not asked again: generated chunks are
   stored (CDDA's way). Regenerating unchanged chunks from their seed
   would need repeatable map generation, and he wrote "I am not going to
   go to great lengths to make the game reproduceable." Chunk palettes
   (3) keep stored chunks small.

## 12. End goal and extension options

Needed: the four levels, reduce, scale, catch-up, the bubble, stored
chunks with differences, the disk budget.

Extension options: universes add level records, rules and catch-up
functions; the tycoon-style simulation of a place the player joins
(Jesse's office tower) as a richer reduce rule; space (20) as more levels
of the same tree.

## Sources

- CDDA scales from the earlier research in this repo
  (`docs/research/sqgame.md`, section 1.4).
- [Dwarf Fortress wiki: world activities](https://dwarffortresswiki.org/index.php/World_activities).
- [Inside the AI of S.T.A.L.K.E.R. (Game Developer interview)](https://www.gamedeveloper.com/game-platforms/interview-inside-the-ai-of-i-s-t-a-l-k-e-r-i-).
- GridWorld README in this repo.
- X4, Mount and Blade, Kenshi: general knowledge.
- Disk estimate: arithmetic in this note, to be measured.
