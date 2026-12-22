# 11. Crafting, construction, recipes and activities

Status: accepted 2026-12-22 (group acceptance, see README). Review entry 11 in the plan's Sprint 1.

How things are made: materials are taken from the world and transformed,
parts are made from materials, components from parts, and objects from a
frame and its components. The same chain builds an item in a backpack, a
wall on a tile and, counted in bulk, a factory's output at the faction
scale.

## 1. Jesse's vision

> objects follow a crafting form, where everything has a frame or
> formfactor and certain components. components are made from parts and
> parts are made from materials. Materials are extracted from the world and
> transformed into other materials. That way their is a consistency.
> (2026-12-20)

> For crafting subsystem we will look into real manufacturing requirements
> and abstract them or game them like CDDA. (2026-12-21)

And from his world notes (2026-12-18): a world's resources set its
material flows, which set how many farms, power plants and factories it
needs.

> We first need to workout the entire tree; material, parts, components,
> frames and formfactors. (2026-12-22)

The tree's research and a draft with questions are in
`docs/research/crafting-tree.md`. Settled there (Jesse, 2026-12-22):
frame and form factor are "One layer", the kind of object (a vehicle or
a computer); chemicals, medicine and drugs use a formula; the tree "can
not be ahard limit", so a recipe can skip layers (herbs into medicine);
and layers run general to specific, so a component names the frames it
fits (a receiver fits firearms, rifle or pistol).

## 2. What exists

**CDDA** (`crafting.cpp`, `recipe.cpp`, `requirements.cpp`,
`construction.cpp`, `activity_actor.cpp`; about 50,600 lines in the plan's
count):

- A recipe names its result, the skill used and a difficulty, a time,
  how it is learned (automatically at a skill level, or from books),
  **tool qualities** (CUT 1, HAMMER 2: what a tool can do, not which tool),
  specific tools with the charges they use, **components** as nested
  groups (every group needed, any one option inside a group), byproducts,
  and proficiencies with time and failure multipliers.
- Proficiencies are narrow expertise with a time to learn (for example 20
  hours) and penalties when missing, typically 1.5x to 5x time.
- Construction is a separate recipe kind that changes terrain and
  furniture on a tile; activities are long tasks that can be interrupted
  and resumed.
- Crafted items remember their components, so disassembly gives back what
  went in.

Players praise tool qualities (any knife cuts) and the reality of needing
a forge for steel. They complain about recipe lists that run to thousands,
hard-to-find requirements, and proficiency penalties that feel hidden
(from forum threads on proficiencies and crafting, general knowledge).
CDDA's own `STEEL_CRAFTING.md` shows the team gaming real metallurgy:
steel grades and processes abstracted into a few item tiers.

**Real manufacturing: process selection.** Engineers screen processes in
stages: first material compatibility (a table of routine, difficult or
unsuitable for each material and process), then technical performance
(size, shape, tolerance and surface finish the process can reach: sand
casting is poor on both tolerance and finish, die casting very good), then
cost, which depends on batch size (a set-up cost spread over the batch plus
a cost per unit). Process families: shaping metals (casting, forging,
rolling), shaping polymers and composites, ceramics, machining, joining,
and today additive manufacturing.

**Factory games** (Factorio, Satisfactory; general knowledge): material
flows as chains of recipes with rates; players love planning chains and
dislike chains whose only purpose is length.

## 3. Responsibilities

- **Materials:** what a world contains and what can be made from it, with
  the properties other systems read (density, stiffness, strength,
  hardness, melting point, conductivity, burn, and so on).
- **Items:** anything you can hold, from iron ore and a steel bar to a
  spring, a receiver or a rifle, each listing the materials it is made
  of, as in CDDA. Any item can be an ingredient in any recipe. Part,
  component and frame are roles an item plays where it is used, not
  record kinds (Jesse, 2026-12-22, "Roles"; his "Given the context").
- **Transformations:** item to item (iron ore to steel, wood to charcoal,
  crude to fuel), each a recipe with tools, skill and time.
- **Processes:** a business's rooms and crews (Jesse, "Rooms and crews").
- **The part role:** an item carrying a grade, capped by the tools that
  made it.
- **The component role:** an item that fills a slot, names the frames it
  fits (a receiver fits any firearm, rifle or pistol), and names the
  minimum grade of the items it needs.
- **The frame role:** the kind of object, such as a firearm, vehicle or
  computer, with slots for components. Frame and form factor are one
  layer (Jesse, "One layer").
- **Formulas:** chemicals, medicine and drugs mix ingredients into a dose
  in a dosage form instead of filling slots (Jesse, 2026-12-22).
- **Recipes:** CDDA's shape (skill, difficulty, time, qualities, tools,
  component groups, proficiencies, byproducts), generated for designs
  (30) and written by authors for everything else.
- **Construction:** recipes that change tiles (3).
- **Activities:** long tasks with progress that survives interruption.

It must never: create matter (every output traces to inputs), lose an
object's bill of materials (an object always knows what it was made from,
down to materials, though a recipe may skip layers), or run on a tile the reality bubble does not hold (out of the
bubble, production is counted by system 28).

## 4. Data

```text
Material   id, name, class (metal, polymer, ceramic, composite, organic,
           ...), properties, transforms_to (recipes)
Room       id, kind, tool qualities it supplies, size, build recipe
Crew       id, kind, skills, headcount, labour per day
Process    a business's rooms and crews together: the recipes their
           qualities and skills allow, at a rate set by the crews, with
           set-up time per batch (Jesse, 2026-12-22, "Rooms and crews")
Item       id, kind, materials: [ {material, portion} ], grade, stats;
           roles it can play, each optional:
             fits:  [ frame kinds ]  and needs: [ {item kind, min
                    grade, count} ]  (the component role)
             slots: [ component kinds ]  (the frame role)
           (Jesse, 2026-12-22, "Roles": one item record, CDDA style)
Formula    result, ingredients with amounts, dosage form
Recipe     result, skill, difficulty, time, qualities, tools, component
           groups, proficiencies, byproducts
Activity   kind, actor, target, progress, needs (re-checked on resume)
```

An object made in play stores its bill of materials once (frame,
components, their parts and materials), shared by every copy made in a
batch, so a stack of a hundred bolts costs one record.

## 5. Inputs and outputs

- Reads: material, process, part, component, frame and recipe records (1);
  skills, proficiencies and tool qualities (29, 8); the tile and its
  furniture for facilities (3); designs (30).
- Gives: `can_craft(actor, recipe) -> yes or reasons`, `craft(actor,
  recipe, batch)` as an activity, `disassemble(actor, item)`,
  `construct(actor, tile, recipe)`.
- Writes: consumes inputs and creates outputs in the world (8, 3) at the
  end of each activity step; practice to the actor's skills (16).
- Gives system 28 each business's capacity from its rooms and crews, so a
  facility can be counted as output per day at the faction scale.

## 6. Equivalence classes and transitions

- **Material stages:** raw (extracted), refined (transformed), stock
  (bars, sheets, planks), worked (a part). Each recipe moves one stage.
- **Grades:** rough, fair, fine, precision. Tool quality caps the grade;
  the crafter's skill decides where under the cap a part lands. (Our
  reading after "Only scale": a process adds rate, not grade.) Each grade
  above a component's minimum adds a small whole-number bonus to the
  object (Jesse, "A little", open question 2).
- **Activity states:** queued, in progress, interrupted, resumed, done,
  failed. Interrupted keeps progress; resuming re-checks tools and
  components.
- **Object states:** whole, damaged, broken, disassembled. Breaking a
  component lowers the object's stats by that component's share.

## 7. Boundaries

- **8 Items and 9 Vehicles:** are objects made by this chain; they own how
  an object is used, this system owns how it is made and taken apart.
- **30 Design:** produces designs; this system turns a design into a
  derived recipe and builds it.
- **3 Tile map:** owns terrain and furniture; construction asks it to
  change a tile.
- **28 Scaling:** counts facilities' output out of the bubble from the
  capacity this system reports.
- **29 Vocabulary:** owns skills, proficiencies and the craft, construct
  and disassemble verbs.

## 8. How the editor controls it

Materials, processes, parts, components, frames and recipes are forms with
inheritance (copy-from, as CDDA does). The editor shows a recipe's whole
chain down to raw materials and flags any chain with a missing step. The
debug console spawns any part or component at a chosen grade.

## 9. Tests that prove it

- **Conservation:** every recipe's outputs come only from its inputs; a
  loader check rejects a recipe that makes something from nothing unless it
  is marked as extraction.
- **Every chain closes:** for each craftable object, a walk down the chain
  reaches materials that a world can extract.
- **Grades:** a part never beats the grade its tools allow; a component
  refuses parts below its minimum.
- **Disassembly:** take an object apart and get back the items it was
  made from, from its bill of materials, minus the recipe's stated
  losses. **Salvage:** cut any item, even a found one with no recipe,
  down to its materials by weight with a cutting tool, as CDDA does
  (Jesse, 2026-12-22, "Plus salvage").
- **Activities:** interrupt at each step, save, load, resume, and the
  result equals an uninterrupted run's.
- **Batch time:** set-up plus count times per-unit time, checked at batch
  sizes 1, 10 and 100.

Crafting is one of the core systems every universe shares (Jesse,
2026-12-22), so its resolution functions (whether a craft succeeds, how
long it takes, what grade a part comes out at) are invariant engine
functions; recipes, processes and materials are the parameters universes
supply.

## 10. Proposal

1. Keep CDDA's recipe shape, tool qualities and proficiencies.
2. Add the chain Jesse asked for: materials, parts, components, frames,
   with every object remembering its bill of materials.
3. Start from tool qualities, as CDDA does (Jesse, 2026-12-22, open
   question 1): an individual crafts from tool qualities and materials
   alone, and "a business needs a process".
   A business's process is built from rooms and crews, after Pathfinder's
   rooms and teams: each room supplies tool qualities and a place, and
   each crew supplies skill and labour, which set the rate. Casting,
   forging, machining and the like are names for what a set of rooms can
   do, not records of their own. Handmade or home-made things need no
   facility, and the PC can build facilities through construction, CDDA
   style. Write a short research note on real process capabilities when
   the first world's processes are chosen.
4. Four part grades carry precision through the chain; components name
   the grade they need.
5. Construction and activities as in CDDA, on the same recipes.

## 11. Open questions

1. Settled 2026-12-22. Asked about eight processes, tool qualities only,
   or a finer list, Jesse answered: "i like processes and tools. A
   "handmade" or "home made" thing doesnt need a facility and the pc
   should be able to build a facility CDDA style. The list doesnt need to
   be fine. Start with tool quantities and use add process if needed".
   Read "tool quantities" as tool qualities. So recipes start from tool
   qualities, a process is added to a recipe only where it is needed,
   handmade things need no facility, and the PC can build facilities.
   Asked to confirm, he refined it (`docs/research/crafting-notes.md`):
   an individual agent needs only tool qualities and materials up the
   chain ("materials for parts, parts for components and components and a
   frame or formfactor"), as in his garage chip example (lithography 1+,
   semiconductor materials, doping chemicals); "a business needs a
   process"; casting is "a matter of quantity over necessity". He floated
   Pathfinder Ultimate Campaign's rooms and teams combining into
   businesses or factions, and "Maybe we could use qualities to create
   processes?" Asked what a business's process adds (only scale, scale
   and steady quality, or some items need one), he picked "Only scale"
   (the option's label): anyone with the right tool qualities can make an
   item, and a process lets a business make many at a set rate after
   set-up time; nothing is locked behind a process. Asked what "use
   qualities to create processes" means (rooms and crews, process
   records, or designed in play), he picked "Rooms and crews" (the
   option's label): a business builds rooms that each supply tool
   qualities and a place, and hires crews that supply skill and labour,
   which set the rate.
2. Settled 2026-12-22. Asked whether a part's grade changes the finished
   object's stats (only whether it can be made, a little, or a lot), Jesse
   picked "A little" (the option's label): each grade above a component's
   minimum adds a small whole-number bonus through that component, such as
   +1 accuracy for a rifle with a precision barrel.
3. Settled 2026-12-22. "Only scale" made batch crafting with set-up time
   what a business's process does. Asked whether businesses are in the
   first game (both kinds, NPC businesses only, or later), Jesse picked
   "Yes, both kinds" (the option's label): NPC businesses run, and the PC
   can build a workshop room by room and hire a crew.

## 12. End goal and extension options

Needed: the chain and its records; processes and grades; recipes,
construction and activities; disassembly; the capacity report for scaling.

Extension options: universes add materials, processes and recipes;
designs (30) add objects; a factory the player runs in the bubble (Jesse's
tycoon-style office) uses the same processes at batch scale; research
unlocks processes.

## Sources

- [CDDA recipe JSON reference](https://srgnis.github.io/cdda-wiki/cdda_wiki/Recipe_JSON_Info.html).
- [CDDA proficiencies documentation](https://docs.cataclysmdda.org/PROFICIENCY.html).
- [Cambridge materials tutorial: process selection](https://www-materials.eng.cam.ac.uk/mpsite/tutorial/IE/processing.html).
- CDDA `doc/STEEL_CRAFTING.md` (named from the search results, not read
  in full for this note).
