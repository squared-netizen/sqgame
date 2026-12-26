# Plan: sqgame, a story engine with an editor and a player

Status: **vision confirmed 2026-12-21** ("Confirm it"), as revised from
Jesse's words of 2026-12-17 (evening). **Decided: rewrite the engine
(Jesse, 2026-12-17).** The earlier
vision (an editor and player on CDDA's engine, confirmed the same
afternoon) is replaced by this one. Nothing is built until Sprint 1, a
review of every system, is done and Jesse has accepted it. **Sprint 1
started 2026-12-21** (Jesse: "we can start the system design and research
can begin in the background") **and was done 2026-12-22**, when Jesse
accepted all 31 design notes in six groups (`docs/design/README.md`). Process: squared `docs/guidelines/planning.md`.

Research: [../research/editor-player.md](../research/editor-player.md)
(EasyRPG's editor and player, CDDA's systems and their sizes, rewrite
against port, Aurora 4X, how other tools split setting from campaign) and
[../research/sqgame.md](../research/sqgame.md) (CDDA's engine, map
editing, tile map editors). Jesse's agent design notes:
[../research/agent-architecture-notes.md](../research/agent-architecture-notes.md);
his summary of a later discussion about the plan's questions:
[../research/emergent-worlds-summary.md](../research/emergent-worlds-summary.md);
his world and travel notes: [../research/world-design-notes.md](../research/world-design-notes.md);
his GridWorld tile map prototype, mapped to the Sprint 1 systems:
[../research/gridworld/README.md](../research/gridworld/README.md);
his entity, Cast and scale notes of 2026-12-20 (loose ideas, design
input): [../research/entity-cast-scale-notes.md](../research/entity-cast-scale-notes.md);
his notes of 2026-12-21 on the Cast, hard-coded skills and attributes, the
design skill and sharing (decisions):
[../research/cast-skills-sharing-notes.md](../research/cast-skills-sharing-notes.md).
Sprint 1's design notes and the list of specifications:
[../design/README.md](../design/README.md).
The plugin side rests on squared's extension
plan (squared `docs/plans/extensions.md`).

## Vision

Jesse's words, 2026-12-17 (afternoon):

> My vision is an EasyRPG style editor player setup. sqIDE with the sqgame
> plugin turns into the editor. while a dedicated player runs games on the
> engine. I want CDDA gameplay, the turn based maps, depth, etc.
>
> As proof of concept i want to get this setup to run vanilla CDDA. As a
> layered approach, where the raw engine in the editor is a debug build and
> the player is optimized for speed. The editor will allow complete control
> over every aspect of the engine, mod authoring, sprite drawing, etc. I
> also want users to be able to add entities and change mechanics.

Jesse's words, 2026-12-17 (evening):

> I dont want to actually use Endless sky code. it would not work, two very
> different engines. Its the space exploration style i was looking for like
> Aurora 4x but with a turn based 2d style.
>
> I am open to a complete rewrite of the engine and content. I just dont
> want some vibe coded crap. if we rewrite it from the ground we are going
> to have to go over every api, system and system boundary.
>
> i was thinking more EasyRPG and less hard coded CDDA. However, unlike
> EasyRPG i am ok with hard constraints, like being required to use a z
> level tile map, all entities having a fine level of detail, etc.

> Right because i want users to be able to tell stories with the engine.
> like a fan recreating Fallout by hand. [...] Or maybe someone want to
> recreate a movie or something they could load a .sq cartridge containing
> the "Universe" and maybe another containing the "Campaign" to use table
> top terminology.

Earlier scope, 2026-12-16: "the plugin should add a tile map editor screen
and some extra game specific commands to the code and gui editor. When the
run command is used another screen the game screen should launch."

Cleaned up (for Jesse to confirm or correct):

> sqgame is an engine for telling stories as turn-based games, with an
> editor and a player set up the way EasyRPG and RPG Maker are.
>
> - **A general engine with hard constraints.** Like EasyRPG, the engine
>   does not hard-code one game; the rules and content come from data the
>   editor edits. Unlike EasyRPG, every game accepts a few fixed
>   constraints: every world is a tile map with z-levels, every entity is
>   modelled at a fine level of detail, and play is turn-based.
> - **Universe and Campaign.** A game is loaded from `.sq` cartridges: a
>   **Universe** cartridge holds the setting, its rules data and its
>   entities; a **Campaign** cartridge holds a story played in that
>   universe. One universe can carry many campaigns.
> - **The editor** is sqIDE with the sqgame plugin. It runs a debug build
>   of the engine and gives complete control over it: maps, entities,
>   mechanics, sprites, universes and campaigns. Run opens the game screen
>   on what is being edited.
> - **The player** is a separate program that runs finished games on a
>   build of the engine made for speed.
> - **The first game** has CDDA's kind of gameplay: survival, turn-based,
>   on tile maps with z-levels and depth.
> - **A later game** is space exploration in the style of Aurora 4X, but
>   turn-based and in 2D. No Endless Sky code or content is used.
> - **Users tell their own stories.** A fan can rebuild a setting they
>   love by hand, or retell a film. sqgame ships none of that content; what
>   users make is theirs to answer for.
> - **Nothing is written by guesswork.** Before any engine code, every
>   API, system and system boundary is reviewed and written down.

## Decision: rewrite the engine

Jesse chose the rewrite on 2026-12-17 ("Rewrite the engine"). sqgame's
engine is written from the ground up, each system after its review in
Sprint 1, with CDDA as the main reference and EasyRPG and Aurora 4X where
they apply. No CDDA code is copied in. The first game is a small game of
our own with CDDA's kind of gameplay, not vanilla CDDA.

**Fixed for the rewrite:** Jesse, the same day: "But i want tiles and turn
based play." Every game on the engine is played on tiles and in turns,
and that includes the space game: a galaxy and a star system are tile
maps too, and space travel and combat run in turns, never in real time.
These sit with the other hard constraints (a z-level tile map for every
world, entities at fine detail) and no system design may relax them.
Tiled, turn-based space is well tried: Starfinder's starship combat and
Star Fleet Battles both put ships on a hex map and run turns (research
section 5.6), so the galaxy and star system maps are single-level tile
maps, and z-levels stay on surfaces and ship interiors. Jesse chose
squares for space too (2026-12-17), so the engine has one grid kind for
every map; review entry 20 adapts the hex games' facing and turning rules
to squares.

### Not chosen: porting CDDA's engine

Kept here so the reasons are not lost (research section 4 has the
details):

- It starts from about 640,000 lines of C++ that break squared's rules:
  CDDA throws exceptions, uses global state and is not built as named
  modules.
- CDDA's rules live largely in its C++ (`game.cpp` alone is 11,690
  lines), so the general, EasyRPG-like engine would mean pulling them out
  one by one.
- Space exploration would be a large addition to a survival game's code.
- What it gave, vanilla CDDA running early, no longer outweighs these now
  that the vision is a general story engine.

| | Port CDDA's engine (not chosen) | Rewrite the engine (chosen) |
| --- | --- | --- |
| What we start from | About 640,000 lines of CDDA C++ in `src/`, plus its content | Nothing; CDDA, EasyRPG and Aurora 4X as references |
| Vanilla CDDA as the proof | Yes, early | No; a small first game of our own, in sqgame's own data format (Jesse, question 1) |
| General engine (EasyRPG-like) | Only after pulling rules out of the C++ | From the start; rules are data, the engine holds the constraints |
| squared's rules (`-fno-exceptions`, sq.errors, RAM first, named modules) | Broken until rewritten piece by piece | Met from the first line |
| Space exploration later | Large engine additions | A planned system from Sprint 1 |
| Time to something playable | Shortest | Longest |
| Licence | CDDA's, CC BY-SA 3.0 | MIT (Jesse, question 2) |

## Decisions from Jesse's answers (2026-12-17)

His answers and notes are in the Questions and Sprints sections in his own
words. What they settle:

- **Content format:** sqgame's own data-driven format, built on what
  CDDA's format does well and badly. JSON only for records (Jesse,
  2026-12-22: "JSON only"); logic lives in the engine. No reader for CDDA's
  JSON (question 1).
- **Licence:** MIT, so others can make money from what they build
  (question 2).
- **Target:** Jesse's phone, 2 GB of RAM at most; a download of 2 GB at
  most, with heavy use of procedural generation; disk use capped at 20 GB
  to start, as a setting, not hard-coded (question 4).
- **Maps never run out:** maps are generated from seeds and templates,
  with a few variants of a place (a power plant, a spaceport) rather than
  unique ones, and keep generating as the player travels, within rules for
  the world's overall shape and its system blocks. This joins the hard
  constraints (question 5).
- **Universe structure:** a universe has one or more dimensions; each sets
  how the game's rules work there, and each has a galaxy, which may hold
  nothing when a story does not need one. Adventures (small) and
  Campaigns hold authored content and chosen seeds and work the same way.
  Plugins or DLC add to a published universe or campaign, from one sprite
  to a new dimension (question 6).
- **Order:** the agent sprints (9 to 11) run right after the player runs
  on the phone, before the editor sprints (question 8). On 2026-12-24 Jesse
  picked Sprint 5 to come next, before 9 to 11 ("Sprint 5, sqIDE"), and
  only Sprint 5 ("Only Sprint 5 moves"): 6 to 8 still follow the agents.
- **The behaviour VM** is an idea for running a mind cheaply, not a
  requirement (his note on Sprint 10).
- **Dialogue:** a few options from the agent's personality and the
  situation, plus a "type your own answer" box with shaded completion that
  a campaign can turn off, over standard verbs like CDDA's (reload,
  unload, wear, wield) (his note on Sprint 11).
- **The tile map editor** is sqtile, a library like sqgui. No standalone
  sqtile app is planned (Jesse, 2026-12-18: "i dont want to deal with a
  standalone sqtile app. i was making a point"). It is not in the base sqIDE download: installing
  the sqIDE sqgame plugin has pkg fetch sqtile as a library, and sqIDE
  loads it, with no rebuild. The plugin supplies only data and commands
  (Jesse, 2026-12-18: "i mean its a plugin. if it was bundled in it would
  be a different app."; chose "Library via pkg").
- **Editor and engine:** the engine is its own program; the sqgame
  plugin, through sqIDE's general plugin system, adds the editor's screens
  and features and starts it, and sqIDE rebuilds it when its code changes
  (question 7, decided 2026-12-18).
- **References to read** for Sprint 1: libgdx's third-party console (the
  player's debug console), SpriteStudio (sprite animation, and how it fits
  with tweening), Dwarf Fortress (world history).

His summary of the later discussion describes evolving CDDA's code; Jesse
confirmed on 2026-12-18 that sqgame is still a rewrite, so the summary is
read as design input, not as the plan.

## Jesse's world and travel notes (2026-12-18)

His notes are kept word for word in [research/world-design-notes.md](../research/world-design-notes.md). He calls them evolving thoughts, with more on dynamic quests to come. What they add:

- **A first setting:** players start at a far colony with one city, First Landing (Jesse, 2026-12-22; his first notes spelt it "firstlansing"), and one orbital station (mining, trade, starship docks and yards), in a system of three planets; the main planet has three moons. This is the natural home for the small first game.
- **Planets are finite but made on demand:** a planet has a total surface area in squares, and squares are generated as they are needed, up to that number. No planet-wide map is generated, so long trips stay possible within space and processing limits. This bounds his earlier "never run out of map".
- **Travel at every scale:** on foot, mounted, by land vehicle, boat, ship, aircraft, spacecraft, teleport or portal. The player picks a square or a destination on the overmap, or a named place they have visited from a list or a search. A route finder for that mode takes the first suitable route (not always the best one), straight where it can, or follows the player's waypoints, down to every square. The game fast-forwards, and travel stops when a choice is needed or an event fires. Unexplored or fogged land is crossed region by region, the player choosing each next step; roads, highways and trails are followed until they branch. Only the terrain the trip needs is generated.
- **One way to describe systems:** everything is a system with equivalence classes and transition functions, so each Sprint 1 review note states its system's classes and transitions.
- **Scales:** dimension, universe, galaxy, solar system, world, nation (land mass), city (region), community (local area), agent (player or NPC).
- **Top-down generation with detail on demand:** a world's resources and hard limits (climate, average temperature, water) shape its population growth, food, industry and material flows, which set how many farms, power plants and factories it needs. Those are counted and aggregated at the world level, and the city and its communities are generated from the counts. A place is simulated only as finely as it matters: an office tower is a productivity modifier for its city until the player enters its region; then it gets staff, managers, schedules and a tycoon-style simulation the player can join, and its state is kept and brought up to date when they come back, years later.
- **An origin story as the tutorial:** the player character's early life is played as a sequence that sets who they are, for example growing up to work at the light industrial plant beside a parent. Jesse (2026-12-22): it "follows the pc as they progress through the lifespan development. Fallout 3 style", so each played scene is one life stage from the species' data (note 29). The player's choices set the PC across skipped years, and skipping is optional: "the pc could just get to high school and Riverdale the game."
- **Priorities for sqgame:** speed, RAM, extensibility, developer ergonomics, its own order rather than squared's (RAM, speed, developer ergonomics, extensibility). Jesse chose this on 2026-12-18 (question 9); RAM stays within the 2 GB cap.

## Jesse's HUD sketch (2026-12-18)

His sketch, nine photos and a transcription, is in
[research/hud-sketch/](../research/hud-sketch/README.md). He wants the HUD
"almost fully programmable". What it sets:

- **Panels pinned to corners and edges over the map**, which moves under
  them: the log (top left), status with stamina, mana and energy (top
  right), a directional touch pad (bottom left), three swipe keys (bottom
  right), a compass (top centre), and the Settings button, minimap and
  Action Pane button (bottom centre). This is the layering-with-alignment
  layout (GUI editor question 5).
- **Edge tabs** open full-screen tabbed sheets: the social sheet
  (relationships, factions, quests) from the left, the character sheet
  (stats, conditions, skills, traits) from the right.
- **Tap a panel for its full view**: the log, the map, or the full
  conditions sheet from the status panel.
- **The actor in the centre** (Jesse, 2026-12-18); **tap any tile** to act
  as tapping the actor and walk there, by default.
- **Swipe keys** that work like CleverKeys: a tap and eight swipes per key,
  so three keys give 27 bindings (1: interact, attack, use, activate; 2:
  user-defined; 3: inventory). Settings and the Action Pane button are
  swipe keys too. Every binding can be changed in Settings.
- **Programmable:** the HUD is a layout a universe or campaign carries and
  can change, made in the GUI editor, with its panels, keys and bindings
  as data.

## Jesse's Cast, skills and sharing notes (2026-12-21)

His message of 2026-12-21 is kept word for word in
[research/cast-skills-sharing-notes.md](../research/cast-skills-sharing-notes.md).
It started Sprint 1 and decides:

- **The player character is in the Cast, as its protagonist,** and is
  never simulated automatically. Play is the PC's simulation. The story,
  setting and narrative come from the PC moving the reality bubble, the
  dramas in the background and the macro simulation together. Review
  entry 31 (new).
- **The engine hard-codes its core vocabulary, like CDDA:** skills, core
  attributes, derived attributes, creature types and subtypes, and the
  action verbs. Skills can be added, hidden or changed by data; core
  attributes stay stable. The core attributes are Jesse's eight
  (2026-12-22): IQ, Will, Affinity (a character's "it" factor, shown as
  words from slovenly to charming or intimidating), Strength, Endurance,
  Dexterity, Beauty and Speed
  ([research/core-attributes-notes.md](../research/core-attributes-notes.md)). Derived attributes
  include Focus (from Will, "the stamina of the mind"), Perception (its
  modifier from IQ, its current value falling as Focus falls) and Stamina;
  Dexterity is hand-eye coordination.
- **Shared core systems, invariant resolution functions** (Jesse,
  2026-12-22): every universe has the same crafting, combat, design,
  vehicle piloting, stealth and similar systems (stealth: an opposed
  check of stealth skill against perception and awareness. Awareness
  is two states every creature has: alertness, set by activity and raised
  by noise, and awareness of each other creature in steps (unaware, knows
  it's around, knows where, can see it); only seeing allows a direct
  attack, and knowing where allows indirect ones such as grenades);
  skills tied to them always exist, even when a universe hides them; the functions that resolve their
  actions are fixed in the engine, and universes feed them parameters.
  Core skills can only be hidden; changing one means recompiling the
  engine. Universes can add skills of their own, which mostly add a
  qualitative scale to success (Jesse, 2026-12-22). Added skills work
  through a generic check and as the skill a core function uses; outcomes
  are signed integers in bands of three (1 to 3 partial, -1 to -3
  botched, and so on in threes; 0 means nothing happened, wasted effort
  without consequences); some skills hide failure from the player
  (interrogation); skills have specializations, hidden by genre. Magic is
  a core system, built later.
- **One genre at a time, starting with space science fiction with a
  colonial plot** (Jesse, 2026-12-22). The first game and its universe are
  space sci-fi; fantasy and magic come later.
- **The first slice is the colony's star system** (Jesse, 2026-12-22): the
  planet, its moons and the orbital station, with travel between them, so
  the map system proves it can handle very different scales before much
  else is built. Cybernetics are in it; psychic powers are a core system
  that comes later. Entities can be larger than one square, as in
  tabletop games. Cells are storey cells, chosen over 1 m "voxel" cubes
  ("Yes, storey cells"): 1 m by 1 m by one storey, all the same size so
  volume is even, one z-level a storey, a person one cell, slopes made of
  shaped cells with integer heights. A planet or moon surface is a
  cylinder that wraps east to west, with the poles as hard edges ("A
  cylinder but treat the poles as edges."). A z-level tile engine, not true 3D
  ([research/first-slice-and-tiles.md](../research/first-slice-and-tiles.md)).
- **A slice with as many features as possible** (Jesse, 2026-12-22): "I
  am looking for deep slice. Even if the features are shallow the first
  game should have as many as possible." Asked whether that means wide
  and shallow, narrow and deep, or wide with a deep core, he picked "Wide
  and shallow" (the option's label): every system is in the first game,
  each as a simple first version.
- **Pointwells** (Jesse, 2026-12-22,
  [research/pointwells-notes.md](../research/pointwells-notes.md)): every
  living thing has hit points (lethal, from Endurance and body size; any
  HP damage is a stacking Injured condition; one pair of pools per
  creature, body parts carry only injuries and wounds) and personal
  damage capacity (from Endurance and Strength; taken first; a hit above the
  wound threshold, from Endurance, adds a wound). Ballistic damage and
  some melee hits go straight to HP; ongoing damage such as bleeding
  comes off PDC. Objects have structural damage capacity. Attacks carry a
  penetration value against DR per physical type and ER per energy type;
  each DR point is a tenfold step, and negative DR passes through (50/50,
  10/90, 1/99). Sensitive objects break on any pass-through. Review
  entries 3, 7, 8, 10 and 29.
- **Bubble modes are interface only** (Jesse, 2026-12-22): social,
  tactical, survival and thief change view and controls, because three
  swipe keys (27 buttons) and two side drawers can't hold every style of
  play; they change no bonuses, states or verb behaviour, and states come
  from activities such as skulking or guarding. Turns
  stay one length in every mode; how many turns an action takes varies
  with the activity. Review entries 18, 28 and 6.
- **Integers wherever they can reasonably be used** (Jesse, 2026-12-22),
  to avoid floating point's inaccuracy. Every quantity has an integer
  unit, and the data format names one rounding rule. A design constraint
  for every system. This narrows the vision's "rules are data":
  the engine fixes the vocabulary, and cartridges supply content and
  change what the engine lets them change. Review entry 29 (new).
- **The design skill is a skill,** whose usable states are set in its
  skill definition, an invariant. It is a subsystem of its own, a kind
  of game and mod writer inside the game, where simple proportions and
  inverse-variation functions decide which designs are possible (his
  firearm example, recoil against power or rate of fire against heat, is
  illustrative, not a final choice). Its trade-offs are researched from
  real engineering and gamed. Review entry 30 (new).
- **Crafting** takes real manufacturing requirements and abstracts or
  games them the way CDDA does. Review entry 11.
- **Sharing is part of the systems design:** a player can share one entry
  from their character bible, an ecosystem and its bestiary, or a whole
  universe. Review entries 1 and 31.

## Jesse's agent architecture (design input)

Jesse's notes of 2026-10-17 ([research copy](../research/agent-architecture-notes.md))
propose how sqgame's people think, talk and remember, so that stories come
out of the simulation rather than only from written scripts. He calls them
design hypotheses; this plan treats them the same way. Each idea gets a
review note in Sprint 1 and is tried in a small, repeatable world before it
grows.

What the notes propose, in short:

- **One agent model** for the player character and every NPC: the same
  personality, cognition, memory and behaviour machinery. The player's
  choices go through the same action checks as an NPC's.
- **Traits and values as biases, not rules**: a short list of core
  traits fixed in the engine first (Jesse, 2026-12-22: "Short fixed
  list"), then Dark Tetrad and Light Triad dimensions, other traits such
  as empathy and honesty, and Spiral
  Dynamics colours as weighted value orientations, kept separate from
  current state (hunger, panic), relationships, beliefs and goals.
- **Cognitive modes with budgets**: a fast path (reflexes, habits), a slow
  path (planning, memory, self-audit) and reflection after big events,
  each costing time or a compute budget.
- **HFSM and decision trees**: the state machine picks the domain
  (survival, trade, combat, social, rest); trees and programs score the
  choices inside it; an action interface checks and commits the result.
- **A bounded behaviour VM**: evolved bytecode with a small, versioned
  instruction set, instruction and memory limits, no host access, fixed
  seeds and traces.
- **Evolution in tiers**: validity, consistency with the agent, its goals,
  social results, adaptation and diversity, judged over many scenarios.
- **Dialogue acts before prose**: player text parsed by a PEG into intent;
  an agent chooses an act (ask, promise, threaten, refuse); a PEG grammar
  turns the act into words in that speaker's style.
- **World history apart from memory**: an event graph of what happened,
  with stable ids and causes, and each agent's own memories and beliefs of
  it, which can be partial or wrong.
- **A directed relationship graph**: A's view of B separate from B's view
  of A, with several dimensions (liking, trust, attraction, fear, respect,
  resentment) changed by evidence, never by fixed points.
- **Decision traces**: why an agent acted, what it knew and how it learned
  it, replayable from a seed.

**Where each idea goes in the review** (Sprint 1's table below):

| Idea in the notes | Review entry |
| --- | --- |
| One agent model, traits, values, state, goals, cognitive modes, HFSM, decision trees, the action interface | 21 (new); 13 keeps pathfinding and movement |
| World history graph | 22 (new) |
| Memories, beliefs, how news spreads | 23 (new) |
| Relationship graph | 24 (new) |
| Behaviour VM and evolution | 25 (new) |
| Player text parsing and dialogue acts as text | 26 (new); 12 keeps authored events and dialogue |
| Decision traces and inspectors | 19 (widened) |
| Bounded work per turn | 6 (turns and the scheduler) |

**How they fit the fixed rules.** Turns give the notes' budgets a natural
unit: each agent gets a VM instruction limit and a cognition budget per
turn, measured on the phone. The notes ask for runs that replay exactly
from a seed; Jesse set that aside on 2026-12-20 for bottom-up emergence,
so replay is not a goal: each system is proven by its own tests and by
valid input and output loops. RAM comes first in squared, so
history needs the retention and summary rules the notes name before it
can run for long.

**How they fit the cartridges.** A universe holds the kinds of things: the
trait and value dimensions it adds to the engine's short fixed list of
core traits (Jesse, 2026-12-22, "Short fixed list"), agent templates, behaviour domains and
trees, VM programs (trained offline and shipped as data), dialogue grammars
and word lists. A campaign holds a starting point: named agents, the
history that came before the story starts, and the relationships at the
start. A save holds what play produced: new history, each agent's
memories and beliefs, and the relationship graph.

**How they fit the editor.** sqIDE gains an agent inspector in the debug
console (traits, current domain, the last decision and its trace), a
history browser, a relationship view, dialogue grammars edited in the Code
editor, and training runs started from sqIDE against a saved scenario.
sqedit already has a PEG engine with grammars for C, C++, INI and JSON;
entry 26 decides whether that engine moves into squared so both can use
it.

**His build order.** The notes build in nine phases: a small deterministic
world, hand-written behaviour, events and memory, relationships, the VM,
evolution, PEG dialogue, deeper cognition, then the world at scale. Sprint
3 below is his phases 1 and 2 on sqgame's own core; Sprints 9 to 11 are
his phases 3 to 7; phase 8 is under Could, and phase 9 is the first game
itself. Question 8 asks whether these sprints come before the editor's.

## End goal

### Must (the first game)

- **The system review done and accepted** (Sprint 1): every system, its
  API and its boundaries written down in `docs/design/` and accepted by
  Jesse before its code starts.
- **The engine's hard constraints held in code**: tiles and turn-based
  play in every game, space included (Jesse, 2026-12-17); a z-level tile
  map for every world; entities modelled at fine detail (body parts,
  materials, contents, parts that wear and break); maps generated from
  seeds and templates that never run out (Jesse, question 5).
- **Universe and Campaign cartridges.** Two cartridge kinds, packed as
  `.sq`. A campaign names the universe it needs and its version; the
  player loads one universe and one campaign together; a save records
  both.
- **The player.** A separate program, built optimized (`-O3`, LTO), that
  runs a universe and campaign on the phone: title, new game, play, save,
  load.
- **The editor's engine.** The same engine built for debugging (`-Og`,
  symbols, sanitizers on request), started by sqIDE in test play.
- **Run and Run here** in sqIDE: start the debug engine on the current map
  and tile, the way RPG Maker's editor starts its player.
- **A debug console reachable from sqIDE**, with complete control over the
  running game (spawn, teleport, edit any entity, change time, reveal the
  map), the way CDDA's debug menu and Aurora's SpaceMaster mode work. Its
  commands appear in sqIDE's Commands search while the game runs.
- **Touch.** Playable with one hand on the phone through squared's input
  (one key, one act), with keyboard commands for a keyboard.
- **A small first game** with CDDA's kind of gameplay, as a universe and a
  campaign made in the editor, in sqgame's own data format, in space
  science fiction with a colonial plot (Jesse, 2026-12-22).
- **The colony's star system** in the first game (Jesse, 2026-12-22): a
  system map, the planet, its moons and the station, ships and the station
  as their own grids, travel between them in turns; cybernetics; entities
  larger than one square.
- **Businesses of both kinds** in the first game (Jesse, 2026-12-22, "Yes,
  both kinds"): NPC businesses built from rooms and crews, and the PC
  able to build a workshop room by room and hire a crew (note 11).
- **A simple debug console in the player** (Jesse; libgdx's third-party
  console is his reference).
- **RAM and frame time recorded** on the phone, player and debug builds,
  within 2 GB of RAM and a 2 GB download.

### Should (the editor)

- **The tile map editor screen** (Dec 16 scope): paints by symbol or id,
  z-levels, undo, stamps, fills, drawn with the universe's tileset.
- **Universe authoring**: entity types, materials, body plans, rules data,
  edited as forms with inheritance shown, checked against what the engine
  loads.
- **Campaign authoring**: start conditions, maps, placed entities, story
  events and dialogue, edited in the editor and run with Run here.
- **Mechanics**: the engine's event and condition data (CDDA's EOCs are
  the reference) edited in the Code editor with completion and checks.
- **Sprite drawing**: a sprite editor screen that draws tiles into the
  universe's tileset.
- **Tilesets a phone can hold**: pages of at most 2048 or 4096 pixels,
  loaded on demand.
- **Game commands** in the Code and GUI editors (Dec 16 scope): new map,
  new universe, new campaign, validate, run, run here, pack.

### Should (agents and emergent stories, from Jesse's notes)

- **One agent model** for the player and NPCs, with traits and values as
  data in the universe, and the player's acts checked like an NPC's.
- **History, memories and beliefs kept apart**: what happened, and what
  each agent saw, heard or worked out.
- **A directed relationship graph** with several dimensions, changed by
  evidence and traceable to it.
- **Dialogue acts** chosen by agents and turned into text by PEG grammars;
  player text parsed into the same acts. The player sees a few options and
  a "type your own answer" box with shaded completion that a campaign can
  turn off, over standard verbs like CDDA's (Jesse).
- **The bounded behaviour VM** with fixed seeds and traces, and offline
  training runs: an idea for running a mind cheaply, not a requirement
  (Jesse).
- **Decision traces** an author can read in sqIDE for any agent's last act.
- **The Cast and dramas** (Jesse, 2026-12-20 and 2026-12-21): the
  characters that matter, the player character among them as protagonist
  and never simulated automatically; background dramas on another thread
  that start from a conflict and a plot and hand their results to the
  world at a turn boundary. Dramas run only among elites, never more than
  one relationship node deep (the elite's family, friends and coworkers);
  elites almost always relate to each other, and a recognized opponent of
  an elite is an elite. A drama can target the PC but never acts for it.
  The Cast holds every elite, the PC and everyone the PC deals with
  regularly, so it can be large. A PC outside the elites' reach (slice of
  life) is touched only when a drama spirals into world-wide change; the
  games Jesse authors aim to pull the PC in (2026-12-22).
- **The design skill** (Jesse, 2026-12-21): players design new items in
  play (a drafting kit, table, studio or CAD) within trade-offs set by
  simple proportions and inverse variation, instead of modding. In-game
  research is part of it, unlocking design families, features and better
  values; medicine and biology are specializations of design, so one
  research rule serves ships, implants and drugs (Jesse, 2026-12-22).

### Could

- **The space game's systems**: maps at more than one scale (a galaxy of
  star systems linked by jump points, a star system, a body's surface, a
  ship's interior as a z-level tile map), survey that reveals what is there,
  ships built from components with crew at stations, colonies and
  production, all on tiles and in turns. The galaxy and star system maps
  are single-level tile maps; a ship's turn runs in fixed phases
  (Starfinder's engineering, helm and gunnery are the reference). Space
  uses squares like every other map (Jesse, 2026-12-17).
- **Deeper cognition** (the notes' phase 8): planning, self-audit and
  reflection with budgets, and traits that change with experience or
  across generations.
- Hot reload of changed data into the running debug engine.
- A packaging command that bundles a universe and a campaign as a player
  install.
- Add-on cartridges (Jesse calls them plugins or DLC) that add to a
  published universe or campaign, from one sprite to a new dimension, like
  Foundry's modules and CDDA's mods. Wanted (question 6). The cartridge
  format allows for them from the start; making them in the editor comes
  after the first game (Jesse, 2026-12-18). Sharing comes in every size,
  from one entry of a player's character bible to an ecosystem and
  bestiary to a whole universe (Jesse, 2026-12-21).

### Extension options

- **Content (data layer)**: universes, campaigns and add-ons as `.sq`
  cartridges, merged by kind and id as squared's extension plan proposes.
- **Editor (plugin layer)**: the sqgame plugin registers screens (tile map,
  sprites, entity forms), commands and `plugin.sqgame.` settings through
  squared's extension facilities.
- **Engine scripting**: Lua 5.4 only for small, stable hooks in squared's
  shared sandbox, if the event data is not enough. CDDA removed its Lua
  because its bindings broke constantly, so this waits for a real use.
- **Engine code**: a rule the data cannot express is a change to sqgame's
  engine, made in sqIDE's Code editor, reviewed like any system change.

### What sqgame ships, and what users make

sqgame and its own example content name no existing game, film or book
and copy none of their names, characters, art, maps or writing. Users can
build whatever stories they want in their own cartridges; those are theirs
to answer for. Whether a fan rebuild is allowed depends on more than
copying assets or code (names, characters and stories can be protected
too), so sqgame's docs make no promise about it. (Not legal advice.)

### The licence line

CC BY-SA 3.0 was agreed on 2026-12-15 because sqgame was to carry CDDA's
code. With the rewrite, no CDDA code or content is in sqgame, and Jesse
chose MIT on 2026-12-17 so others can make money from what they build
(question 2). The engine
is its own program; sqIDE starts it and talks to it and does not link it,
so sqIDE keeps its own licence. This is the line EasyRPG draws between its
editor and player.

## Sprints

Order (Jesse, question 8): Sprints 1 to 4, then 9 to 11 (agents, the VM,
dialogue), then 5 to 8 (the editor). The numbers stay as they are so that
references to them hold. Changed 2026-12-24 (Jesse, "Sprint 5, sqIDE", then "Only Sprint 5
moves"): the order is now Sprints 1 to 4, then 5, then 9 to 11, then 6
to 8. Added 2026-12-24 (Jesse, "I like your suggestions"): the
inventory, equipment and character sheet sprint comes right after
Sprint 5, before the proposed martial practice sprint and Sprint 9.
Added 2026-12-25 (Jesse, "After the inventory sprint"): the power and
signals sprint, then the computers sprint, come right after the
inventory sprint (docs/plans/computers.md).

Data mining (Jesse, 2026-12-24): "We need to add a data mining sprint or
a task in several sprints. for example to get the skills and proficiency
list i was thinking we mine the occupational outlook and book and other
games. Compile a comprehensive, but coherent list." He picked "A task in
several sprints": each sprint that needs a list mines it when its system
is built, by one shared method (a task below). The mining tasks are in
Sprints 7, 9 and 11; the skills list comes first, in Sprint 9 (ours for
which lists go where).

Genre (Jesse, 2026-12-22): one genre at a time, starting with space
science fiction with a colonial plot, the setting of his first colony
(First Landing, its station and its three planets). Magic, a core system,
comes after. The first slice is the colony's star system (Jesse,
2026-12-22), so the multi-scale map model (nested grids) is specified
early and the star system parts of review entry 20 move into the first
game.

### Sprint 1: Review every system (before any code)

For each system below, one design note in `docs/design/` that says: what
the system owns; its API; its boundaries (what it reads from and writes to
other systems, and what it must never touch); its data and file formats;
its RAM budget; how the editor controls it; how CDDA does it (with the
files and their sizes), and Aurora 4X, EasyRPG or Jesse's agent notes
where they apply; its equivalence classes and transition functions (Jesse,
2026-12-18); and the decision. Each note goes to Jesse; a system's code starts only after he
accepts its note.

The systems, with the size of CDDA's code for each (rough, from file
names in CDDA's `src/`, so groups overlap a little):

| # | System | CDDA reference, about |
| --- | --- | --- |
| 1 | Ids, data loading, inheritance, cartridges (universe, campaign, add-ons); sharing in every size, from one character-bible entry to a universe (Jesse, 2026-12-21) | 9,800 lines (`json`, `generic_factory`, `init`, `mod_manager`) |
| 2 | Coordinates and scales (tile, map, region, z-levels; Jesse's scales from dimension and universe down to community and agent) | 3,900 |
| 3 | The tile map: terrain, furniture, fields, map memory | 12,800 |
| 4 | The world map and regions (CDDA's overmap) | 19,600 |
| 5 | Map generation and placed maps | 13,000 |
| 6 | Time, turns and the scheduler; weather | 4,100 |
| 7 | Entities at fine detail: creatures, body parts, characters, NPCs | 91,700 |
| 8 | Items: materials, contents, containers, uses | 64,900 |
| 9 | Vehicles and ships built from parts | 29,400 |
| 10 | Combat: melee, ranged, projectiles, explosions, damage | 11,500 |
| 11 | Crafting, construction, recipes, activities; the chain from materials to parts, components and frames (Jesse, 2026-12-20), with real manufacturing requirements gamed like CDDA (2026-12-21) | 50,600 |
| 12 | Authored events, conditions and dialogue (CDDA's EOCs and talkers) | 17,100 |
| 13 | Pathfinding and movement (agents' decisions are 21) | 13,400 |
| 14 | Sight, light and sound | part of 3; sounds 3,200 |
| 15 | Saving and loading | 8,100 |
| 16 | The game loop and actions (`game.cpp`, `do_turn.cpp`, `handle_action.cpp`) | 18,800 |
| 17 | Rendering and tilesets | 21,500 |
| 18 | UI and input | 45,900 |
| 19 | The debug console, test play and decision traces | 18,200 |
| 20 | Space: galaxy, jump points, survey, ship design, ship combat on tiles, colonies (Aurora 4X, Starfinder and Star Fleet Battles as references) | none in CDDA |
| 21 | The agent model: one for player and NPCs; traits, values, state, goals; cognitive modes and budgets; HFSM and decision trees; the action interface (Jesse's notes) | CDDA's NPC and monster AI is part of 7 and 13 |
| 22 | World history: events with stable ids and causes, retention and summaries (Jesse's notes; Dwarf Fortress as reference) | not measured in CDDA |
| 23 | Memories, beliefs and how news spreads (Jesse's notes) | not measured in CDDA |
| 24 | The relationship graph: directed, several dimensions, evidence-based (Jesse's notes) | not measured in CDDA |
| 25 | The behaviour VM and evolution: instruction set, limits, seeds, traces, training (Jesse's notes) | none in CDDA |
| 26 | Dialogue acts and PEG text: parsing player text, writing agents' words; sqedit's PEG engine (Jesse's notes) | none in CDDA |
| 27 | Travel and fast-forward: every mode, routes, waypoints, stops, region-by-region travel through unexplored land, generating only what a trip needs (Jesse's notes of 2026-12-18) | CDDA's auto-travel is part of 13 |
| 28 | Top-down world simulation and level of detail: world limits to counts of facilities, cities and communities from the counts, places simulated as finely as they matter and caught up when visited (Jesse's notes of 2026-12-18); scaling and reducing across his levels, reality bubble to universe (2026-12-20) | none in CDDA |
| 29 | Skills, attributes, creature types and action verbs: the engine's hard-coded vocabulary, what data may add, hide or change, and what stays stable (Jesse, 2026-12-21) | stats and actions in C++ (`character.h`, `action.cpp`); skills in JSON read by `skill.cpp` |
| 30 | The design skill: designing items in play, its usable states, trade-offs as proportions and inverse variation, researched from real engineering (Jesse, 2026-12-20 and 2026-12-21) | none in CDDA |
| 31 | The Cast and dramas: the characters that matter, the PC as protagonist never simulated automatically, background dramas from a conflict and a plot, the character bible (Jesse, 2026-12-20 and 2026-12-21) | none in CDDA |

- Repos: sqgame (the notes), squared (where a note finds something shared,
  such as the cartridge kinds).
- Notes, progress and the list of specifications: [../design/README.md](../design/README.md).
  Entries 29 to 31 were added on 2026-12-21 from Jesse's notes of that day.
  Progress: all 31 notes and a first map of the systems were drafted on
  2026-12-22, and Jesse accepted all of them the same day in six groups.
  Sprint 1 is done.
- Done when: all thirty-one notes are accepted by Jesse, and the boundaries
  between them are drawn in one map of the systems.

### Sprint 2: The core, headless

Systems 1, 2, 3, 6 and 15: data loading and cartridges, coordinates, the
tile map with z-levels, turns, save and load. No screen; tests only.

- Repos: sqgame, squared.
- Done when: a universe and a campaign cartridge load, a map with z-levels
  is built and saved, and it reloads identical; RAM recorded.
- Waits on: the Sprint 1 notes for these systems (accepted 2026-12-22)
  and six specifications written first (Jesse, 2026-12-22, "Sprint 2
  specs first"): data format, cartridge manifest and share pack,
  coordinate ladder, multi-scale map model, save format, stored chunk
  and difference format (`docs/specs/`). All six were accepted on
  2026-12-23.
- Built 2026-12-23 (PRs 128 to 131): records and cartridges, coordinates,
  the tile map with z-levels, turns, and save and load on sqdrive, with
  tests. A universe and a campaign load packaged, a planet with a
  three-storey compound and a two-level cellar is built, saved on the
  background thread and reloaded identical.
- Measured 2026-12-23 on the cloud test machine (x86-64, clang 23, -O2),
  not yet on the phone: the test world (3 grids, 88 chunks) holds 449 KiB
  of cells and chunks in RAM and packs to a 17 KiB save. A square
  kilometre of ground on one level of a 21-level planet is 4,096 chunks
  and 10 MiB in RAM; packed, 286 KiB with every tile random (the worst
  case) and 18 KiB for a town, against the estimate of about 1 MB. The
  bubble's part of a save took under 0.5 ms.

### Sprint 3: Entities at fine detail

Systems 7, 8, 9, 10, 13 and the first part of 21: creatures with body
parts, items with materials and contents, vehicles from parts, combat,
movement, and hand-written agent behaviour (an HFSM and decision trees,
Jesse's phases 1 and 2) on fixed seeds.

- Also, from Sprint 2 (they waited for entities): moving between grids,
  hull breaches and air leaking out, and local space. Note 21's Focus as
  the thinking budget is tried here.
- Repos: sqgame.
- Done when: a test campaign plays out a fight between two creatures in a
  headless run, turn by turn, and the result is checked by tests.
- Waits on: nine specifications written first, as for Sprint 2: entity
  model, attributes, skills, resolution functions, damage types and
  armour, items, verbs, minds and behaviour, vehicles (`docs/specs/`).
  All nine accepted 2026-12-23 (PRs 135 to 161); agents' minds choose by
  scored offers (Jesse's pick, research in
  `docs/research/mind-architecture.md`). Accepted with them (the fight
  test and vehicle tests in the behaviour and vehicles specs): the fight is run twice, two agents and an agent against a
  creature, since "two creatures" was written before the objects,
  creatures and agents split; and Sprint 3 also proves a vehicle turning,
  skidding and crashing, and a creature walking out through a hull breach
  into local space.
- Done 2026-12-23 (PRs 162 to 166): headless tests fight two agents and
  an agent against a creature with scored-offer minds (each fight ends in
  a death or a flight), and a gunfight; a vehicle turns, skids the same
  way from the same state, and crashes; a creature walks out through a
  hull breach into local space and back. RAM for 100 agents, 100
  creatures and 1,000 objects: store tables 409 KiB, a Mind 204 bytes, a
  creature 470 bytes, a turn of 200 beings about 30 ms on the cloud
  machine. The gaps we filled are in `docs/plans/sprint3-decisions.md`,
  for Jesse's review.

### Sprint 4: The player on the phone

Systems 17, 18 and 16: a squared frontend, tile rendering, input with one
hand, the game loop.

- Repos: sqgame, squared.
- Done when: on Jesse's phone the first game runs from title to a saved and
  reloaded game, with RAM and frame time recorded in this plan.
- Target: Jesse's phone, 2 GB of RAM at most (question 4, answered).
- From Jesse: The player needs a simple in-game debug console. Use libgdx’s third-party console as inspiration. its one github.
- Waits on: five specifications written first, as for Sprints 2 and 3:
  the player program and game loop, the bubble view snapshot (sight, map
  memory, light, events), the tileset and animation format, the HUD
  layout and bindings, and the command registry with the player's console
  (`docs/specs/`). Drafted 2026-12-23 after research
  (`docs/research/sprint4-console-touch.md`,
  `docs/research/sprint4-tiles-rendering.md`); squared already has the
  console (`sq.console`), the model's thread and snapshots, so Sprint 4
  builds on them.
- All five accepted 2026-12-23 (PRs 170 to 181), with Jesse's answers:
  walking steps run into debt ("Yes, step debt"); diagonal steps
  alternate normal and double cost ("do alternating"); the test game is "a
  small compound outside" the frontier fortress town; CDDA tiles in
  development builds only, licensed tiles and a SpriteStudio-inspired
  sprite editor in Sprint 8; 43 bindings with "One button type to rule
  them all", the minimap between Settings and the Action pane; a tap
  inspects a cell in CDDA's look pane, a second tap walks; release builds
  strip all debug code, debug builds include the console; crash logs and
  cartridges move through shared storage.
- Built 2026-12-23 (PRs 182 to 188): the engine's sight, memory, view
  snapshot, game loop, tilesets, swipe keys and debug commands, and the
  player app in `player/` (squared's Android template). Every headless
  test passes, the app's own on the desktop
  (`test/player_test.cpp`). Gap decisions:
  `docs/plans/sprint4-decisions.md`. Waiting: the phone run and its
  measurements (RAM and GL memory at the title and after 10 minutes, frame
  time walking and fighting, turn time, start, load and save times, install
  size), recorded here when Jesse reports them.
- First phone measurements, 2026-12-23 (Jesse's phone, the debug build,
  `sqmake console`): at the title, resident 172 MB (peak 180 MB), PSS
  46.7 MB (native heap 20.9 MB, Java 13.4 MB). Playing (turn 28,911, 12
  entities, 342 cells remembered): resident 156.5 MB, PSS 28.1 MB (native
  9.9 MB), 21.7 MB swapped out. Allocations over 4,795 frames: 603,111
  (49.6 MB in all), at most 16,206 in one frame; operator new holds
  2.2 MB (peak 8.2 MB). Release APK: 4.6 MB, nearly all of it the
  library. Death (Jesse, 2026-12-24): a death screen with the life's
  stats, world data and an export of the play stats, then the title with
  the save kept (`docs/specs/death.md`); successor play is Sprint 9.
  Still to measure: frame and turn time, start, load and save
  times, and GL memory. The debug build logs the times (2026-12-24):
  lines starting `time:` in the in-app console and on the dev log
  port (`nc -klu 5555` in Termux): a new game or load to the first
  view, each save, each 50 acts' mean and worst time from the input to
  the snapshot out, and each 600 frames' mean and worst interval with
  the count over 33 ms. On the host test, a new game takes 10 ms, a
  load 5 ms, a save 2 to 4 ms and an act 155 to 261 us on average.
- Interface suggestions (Jesse, 2026-12-24): one attack button with
  options over it, targeting on the move pad, numbers for HP, PDC, SDC
  and DR, AP under the clock (a tap opens a calendar), a wielded item
  window, inspect cards with action buttons. Tasks and questions:
  `docs/plans/interface-suggestions.md`. The interface parts finish
  Sprint 4; trained maneuvers, combos and injury from untrained blows go
  to a proposed new sprint, "Martial training and combos", after
  Sprint 5.

### Sprint 5: The editor runs the game

The sqgame plugin in sqIDE: Run and Run here start the debug engine in test
play; the debug console's commands show in sqIDE's Commands search; the
game screen launches (Jesse, 2026-12-16: "another screen the game screen
should launch"; whether that is its own window or a tab in sqIDE is
question 1 of Sprint 5's research, docs/research/sprint5-test-play.md).
Decided 2026-12-24 (Jesse, "Play window in sqIDE"): the game opens in a
play window of sqIDE's own app, in a process of its own, as Godot's
Android editor does. Specs: docs/specs/test-play.md, editor-link.md and
sqgame-plugin.md, all three accepted 2026-12-24; the code waits on
Jesse's go-ahead.

- Repos: sqIDE, sqgame (the plugin cartridge), squared (the extension
  plan's sprints).
- Done when: from sqIDE, Run here starts the game on a chosen tile and a
  debug command run from sqIDE (spawning an item) shows in the game.

### Proposed: Inventory, equipment and the character sheet

Jesse (2026-12-24): "As to the interface, yes we need to schedule them,
some will require engine work. Pockets and switching equipment around and
wielding weapons in one two or primary and offhand. cdda does a good job,
but i think we can do better." and "Some will have to wait till the
appropriate sprint." Plan and tasks: docs/plans/inventory-and-sheets.md
(research: docs/research/inventory-and-equipment.md). Placed right after Sprint 5 and before the
proposed martial practice sprint (Jesse, 2026-12-24: "I like your
suggestions"). Parts that wait go
to Sprints 7, 8 and 9 and the martial practice sprint, as the plan lists.

- Specs: docs/specs/items.md version 2 and docs/specs/sheets.md
  version 1, both accepted 2026-12-24; the code waits on Jesse's go-ahead.
- Repos: sqgame, squared (widgets that fall short).
- Done when: on the phone, the player character moves a pistol from a
  backpack to a holster, draws it into the off hand with a knife in the
  primary, sees each move's AP before doing it, and the inventory, body
  view and conditions sheet show where everything is.

### Power and signals, then computers

Jesse (2026-12-25): "I want tonadd computers like fallout4, where they
can actually control things in the game", "allow actual programming",
"A sandboxed lua", and "we need to clarify the electrical systems a
little." Design session and plan: docs/plans/computers.md (research:
docs/research/computers.md). Two sprints right after the inventory sprint
(Jesse, 2026-12-25, "After the inventory sprint"): power and signals,
then computers, before the proposed martial practice sprint and Sprint 9.
Each starts with its specs.

### Sprint 6: The tile map editor screen

The Dec 16 screen over sqgame's own map format, with z-levels.

- Repos: sqIDE, sqgame.
- Done when: a map is made in the editor, saved into a campaign, and Run
  here opens it in the game.

### Sprint 7: Universes, campaigns and entities in the editor

Universe and campaign trees, new universe, new campaign, entity forms
with inheritance, event and dialogue editing with checks from the engine.

- Repos: sqIDE, sqgame.
- Done when: a new universe and campaign made only in sqIDE add a creature
  and an item, and both appear in the game started by Run.
- Data mining (ours, from Jesse's "A task in several sprints"): lists of
  materials, item kinds and creature types for the first universe, mined
  from public sources and other games' names and ideas, by the shared
  method.

### Sprint 8: Sprite drawing

A sprite editor screen for the universe's tileset.

- Repos: sqIDE, sqgame, sqgui (if its drawing tools are shared).
- Done when: a sprite drawn on the phone shows for a new entity in the
  game.
- from Jesse: use sprite studio as inspiration. I like the idea of using sprite animations in the game, but i dont know how that would work with tweening.
- From Jesse (2026-12-23): "Make sure an spritestudio inspired sprite
  editor is included". So the sprite editor is SpriteStudio-inspired:
  parts on a timeline, keys for position, rotation, scale, opacity and
  draw order, interpolation between keys, and cell swaps, writing the
  part animation that `docs/specs/tileset.md` reserves (section 6).
- From Jesse (2026-12-23): "look for appropriately licensed tiles. Even if
  we have to hodgepodge them into sheets and maybe run some filter scripts
  we can do it. You know we'll save that for the tools sprints." So this
  sprint also finds tiles under licences that fit MIT, packs them into
  sheets, and evens out their look with filter scripts, to replace the
  CDDA tiles that only development builds use (Sprint 4).

### Sprint 9: Agents, history and relationships

Systems 21 to 24 (Jesse's phases 3 and 4): world history with stable ids,
each agent's memories and beliefs, news passed between agents, and the
directed relationship graph with evidence-based updates; the agent
inspector and history browser in the debug console.

- Repos: sqgame, sqIDE (the inspector screens).
- Done when: a headless scenario (one agent finds supplies missing and
  suspects another, as in the notes) runs, tests check that each agent's
  trust changes for the right reasons, and the inspector shows why.
- from Jesse: use Dwarf fortress as inspiration.
- Data mining (Jesse, 2026-12-24, "A task in several sprints"): the
  skills and proficiency list, mined from the Occupational Outlook
  Handbook (Jesse: "a good free resource"), the O*NET 31.1 Database (the
  skills, knowledge and abilities of each job, CC BY 4.0, credited as its
  licence asks) and other games (names and ideas only, no copied text, so
  sqgame stays MIT), compiled into one comprehensive but coherent list
  and sorted into core skills and what a universe adds (skills.md). First,
  before the agents need it (ours).
- Successor play (Jesse, 2026-12-24: "Play on as a successor", then
  "Successor in Sprint 9"): when the player character dies, play goes on
  as a successor tied to them, the relationships here deciding who; what
  passes to them and the other open questions are in
  `docs/specs/death.md`, section 3. Sprint 4 has the death screen only.

### Sprint 10: The behaviour VM and training

System 25 (Jesse's phases 5 and 6): the instruction set, validation,
limits and traces; training runs against saved scenarios, started from
sqIDE, scored on the notes' tiers.

- Repos: sqgame, sqIDE.
- Done when: a trained program ships in a universe, runs within its
  per-turn limit on the phone, and its trace explains a choice.
- from jesse: this is not a hard option but was an idea about how to efficiently implement a mind.

### Sprint 11: Dialogue acts and PEG text

System 26 (Jesse's phase 7): player text parsed into intent, agents'
dialogue acts written as text by grammars that vary with the speaker.

- Repos: sqgame, squared (the PEG engine moves there), sqedit.
- Done when: typed text such as a promise to a trader reaches the agent
  model as an act, and the trader answers in words built from its own
  grammar.
- from Jesse: I am actually rather proud of this idea. Agents get a few dialog options based on their personality and the situation. but if the agent or the player doesnt like the options or would rather cut their own path they get a “type your own answer” text edit on the bottom. I was thinking about using shaded tab like completion so the box isnt completely mysterious. adding a little discoverability, but it can be turned off by the campaign writer for specific game styles. so you have to figure it out. Howwver. we need standars verbs like cdda uses. relead, unlead, wear, wield, etc.
- Data mining (ours, from Jesse's "A task in several sprints"): the
  standard verbs and the dialogue acts' vocabulary, mined from CDDA's and
  other games' verb lists (names and ideas only) by the shared method.

## Tasks

- Write the data mining method (Jesse, 2026-12-24, "A task in several
  sprints"), in docs/research/: the sources and their licences (the
  Occupational Outlook Handbook, a US government work; the O*NET
  Database under CC BY 4.0, credited with its version and the change
  note its licence asks for; other games for names and ideas only), how
  a raw list is cut to a coherent one (merge near duplicates, one level
  of grouping, every entry used by a system), and where each list lives
  in the cartridges. Each sprint's mining task follows it.

- Replace the template placeholder in
  `cartridge/tree/sq_pkg/sqgame/sqgame.cppm` when Sprint 2 starts. Done
  2026-12-23 (PR 128).
- Change the cartridge's description ("The game engine from Cataclysm:
  DDA") and its licence to MIT (question 2), with the repo's licence file.
- Read libgdx's third-party console, SpriteStudio and Dwarf Fortress for
  Sprint 1's review notes (Jesse's references).
- Propose the `universe` and `campaign` cartridge kinds in squared's
  extension plan.
- Write the plugin cartridge (`plugin.sqgame`) with its commands and
  settings section.
- Record build times, binary sizes, RAM and frame times in this plan as
  each sprint measures them.
- Move sqedit's PEG engine into squared, and change sqedit to use it from
  there (Jesse, 2026-12-22, "Move it"; review entry 26).
- Keep the first research's tileset work (the UltiCa measurements) for
  Sprint 4. The composer in Lua and the committed CDDA art were removed on
  2026-12-23 so the repo is all MIT; `tools/dev_tiles.lua` fetches the dev
  art instead (Sprint 4 decision 49).
- Find tiles under licences that fit MIT, pack and filter them (Sprint 8;
  Jesse, 2026-12-23). Until then, the CDDA tilesets are for development
  builds only ("CDDA tiles, dev only").

## Questions for Jesse

1. **The first game:** a small game of our own with CDDA's kind of
   gameplay (the plan's default), or a reader for CDDA's JSON so its
   content runs where the engine supports it? from Jesse: “We should use a data driven fromate of our own, taking lessons about the good and bad of CDDA. Could be lua or json, or some combination? ”
2. **The licence:** CC BY-SA 3.0 was agreed because
   sqgame carried CDDA. Keep it, or choose another for an engine with no
   CDDA code? I like MIT. from Jesse: Lets other people make moneynif they want.
3. **Hexes or squares in space:** answered 2026-12-17: squares, the same
   grid as every other map.
4. **The phone for the first game:** which device and how much RAM? from Jesse: Mine and the goal is crazy efficientl, i am thinking 2gb ram max. but the code never lies. The secondary i was thinking about 2gb max download. heavy use of procedural generation. maybe a 20gb disk space cap to start. A setting not hard coded
5. **More hard constraints:** besides the z-level tile map, fine-detail
   entities and turns, which others? Candidates: one map grid size for all
   games, deterministic turns (same save and inputs give the same result),
   every entity saved whole. from Jesse: I like the idea of procedural map generation. With the use of seeds and templates. A nuclear power plant or a space port can have a few variants, but thwy dont have to be unique. Much like cdda. The player should never run out of map, ever. If they keep going the map keeps generating, maybe with some rules like expected global shape, and system blocks.
   Decided 2026-12-20 (Jesse): deterministic turns are not a constraint.
   From Jesse: "I was thinking bottom up emergence rather than seeds and re playability. I am not going to go to great lengths to make the game reproduceable. Its system based. so if each system works, which old school testing can determine, and each input / output loop is valid then the game works. Nonreproduction necessary"
6. **Universe, campaign and add-ons:** is a third kind, an add-on that
   changes a universe without being a story (Foundry's modules, CDDA's
   mods), wanted from the start, or later? From Jesse: The Universe has 1 or more dimensions. When the player is in these dimensions the game rules work a certain way. and changing dimensionscan change the way the game works. Each dimension has a endless sky style galaxy, even if their is no real data there. For example, a little narative heavy story set in a small town doesnt need a galaxy of solar systems. A user who wants to author a little story shouldn’t have to worry about it, but the shape should be consistent across Campaigns. A small Adventure should function similarly to a full campaign. A ln Adventure or Campaign contains authored content and maybe specially choosen seeds. Unique characters and possibly seeded quests or since the game authors content carefully choosen agents and environments. A plugin or DLC adds to published Universes or Campaigns, they can be as small as changing a since sprite to as heavy as adding another dimension to a universe. For example, if a user wanted to add a Beyond the Supernatural plot to the small town Campaign they could.
7. **The editor and the engine:** the editor starts the debug engine as its
   own program (EasyRPG's way), not inside sqIDE. Is that split right? From Jesse: No, swIDE needs a general plugin system so it can add screens and features. The stage, model, telegraph abstraction should make the reasonable. I dont want to have to reinvent features ill need in the editor. for example what if the engine needs a change that requires a recompile? it needs an ide. Plus i was inspired by cdda’s development strategy.
   Decided 2026-12-18 (Jesse): the engine is its own program; the sqgame
   plugin adds the editor screens and features to sqIDE and starts it.
8. **Sprint order for agents:** Sprints 9 to 11 (agents, the VM,
   dialogue) come after the editor's sprints in this plan. Should they come
   first, right after the player runs on the phone, so the first game is
   built around them? ya, lets get the shape right before we go building tools for it.
9. **sqgame's priorities:** your notes of 2026-12-18 list speed, RAM,
   extensibility, developer ergonomics. squared's order is RAM, speed,
   developer ergonomics, extensibility. Is sqgame's order meant to differ
   from squared's, and where they pull apart, which wins?
   Decided 2026-12-18 (Jesse): sqgame's own order.

### Open questions from Jesse's agent notes

Carried over from section 16 of his notes, to be answered by experiment in
the review notes and Sprints 3 and 9 to 11:

1. Is the weighted graph a general directed graph, a ring, or a graph with
   cyclic substructures? I was thinking a table of
   Jesse, 2026-12-18: "well i had a directed weighted graph idea. but lost
   my notes." "the weights where a set i think". Leaning to a directed
   graph whose edges each carry a set of weights; left open for review
   entry 21 and Sprint 9 to settle by experiment.
2. Does the graph score candidate actions, activate intermediate concepts,
   or control transitions?
3. Does the HFSM choose candidate actions, or does it only establish the
   current behavioral domain?
4. Does bytecode choose actions, score them, or generate parameters for a
   separately validated action?
5. Which traits are fixed per character, which change through experience,
   and which can evolve across generations?
6. Are cognitive levels fixed capabilities, dynamically activated modes,
   or evolvable capacities?
7. How are memories compressed, forgotten, contradicted, or revised?
8. How does an agent distinguish direct observation, testimony, rumor, and
   inference?
9. How should romance, attraction, friendship, loyalty, and trust be
   represented without collapsing them into one score?
10. Which fitness objectives are hard constraints, which are soft
    preferences, and which are diversity measures?
11. How should the parser handle ambiguity, unsupported intentions,
    deception, and malformed input?
12. What event and relationship data should be persisted, and what can be
    derived or cached?

Here is a summary of my conversation with an agent regarding your questions. This was a discussion so take what you need from it, but doesnt consider it absolute:

(Jesse's summary, "Emergent Worlds & Simulation Architecture", is kept
word for word in [research/emergent-worlds-summary.md](../research/emergent-worlds-summary.md).)
