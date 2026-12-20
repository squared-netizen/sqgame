# Object model for GridWorld

A discrete-3D tile map. A "layer" is a z-level: z = 0 is the ground plane,
z > 0 is height, z < 0 is depth. A tile is one `Cell` at (x, y, z), and every
fact about the tile lives in that cell. There are no side layers for properties.

``` cpp
export module gridworld;
import std;

export namespace sq
{
    struct Coord;          // {x, y, z}, signed, no clamping

    template <class T>
    class Grid3;           // dense x*y*z array; one z-level is contiguous

    class TileSet;         // shared TileDef{name, glyph, flags}, indexed by TileId
    struct Cell;           // 8 bytes: tile id, per-tile flags (incl. Seen), state, light
    class TileMap;         // TileSet + Grid3<Cell>: terrain/property queries, no entities

    class Entity;          // what the grid knows: id, name, glyph, position, draw priority
    class World;           // TileMap + entity pool + per-tile occupancy

    // Value handles / lazy views, no allocation:
    //   TileRef / ConstTileRef   (world*, coord): ask about one tile
    //   BasicEntityRange<Const>  walk the entities on one tile (a real range)
    //   world.add/get/has/remove/each<T>   your own state, see Components below
    //   World::neighbors(...)    lazy view of TileRefs

}
```

The model knows nothing about screens. Drawing lives in two other modules:

``` cpp
export module terminal;    // ANSI helpers: setColor, bold, resetColor, clear, cursor
export module view;        // reads the world through its public queries
{
    Look look(const World&, Coord);               // pure: glyph + color for one tile
    void level(const World&, int z, LevelStyle);  // draw one z-level (fog, color options)
    void tile(const World&, Coord);               // one line of facts about a tile
    void heading(std::string_view);
}
```

`Coord` has a `std::formatter`, so `std::println("{}", coord)` prints `(x,y,z)`.

## Asking questions

| Question                         | Call                                              |
|----------------------------------|---------------------------------------------------|
| What is this tile?               | `world.at(c).terrain()` / `map.terrain(c)`        |
| Does it block / is it standable? | `blocked()`, `map.standable(c)`                   |
| What is on it?                   | `world.at(c).entities()`, `.with<T>()`, `.top()`  |
| Has it been seen? lit?           | `seen()`, `light()`, or `cell()` for raw access   |
| What is around entity E?         | `world.forEachAround(id, r, f)`                   |
| Adjacent tiles                   | `world.neighbors(c, Neighborhood::Six)`           |
| What can E see?                  | `world.reveal(id, r)` (marks `Seen`), `world.forEachVisible(id, r, f)` |
| Can A see B?                     | `map.canSee(a, b)`                                |

## Rules worth remembering

- `get(c)` returns a pointer (null if out of bounds); `at(c)` is unchecked and
  aborts in debug builds. Out of bounds counts as solid in every direction.
- A cell's flags start as its `TileDef` flags and can then diverge per tile
  (open a door, set `Seen`). `setTile` keeps runtime flags (`Seen`).
- Cell and entity pointers stay valid until the cell's grid is destroyed or the
  entity is despawned; entity handles are generational and fail `find()` after despawn.
- `move(id, delta)` is walking: it follows the rules and fires triggers. `moveTo(id, c)` is placement
  (spawning, teleporting, loading) and fires nothing.
- Vertical moves (`delta.z != 0`) are allowed only from a `Climb` cell; see "Triggers, anchors and
  edges" for where you end up.

## Line of sight

`canSee` walks the line cell by cell. Opaque cells block it, but you do see the opaque
tile itself. A floor is the bottom of its cell and blocks sight to the level below,
unless the cell is stairs (`Climb`). A line through a corner gets by if either cell it
grazes is open; only a squeeze between two diagonal walls stops it.

## Tests

`sqmake test` builds each `sq_app/test/*.cpp` against the modules. `include/check.h`
provides `CHECK(cond)` and `finish("name")`; include it after `import std;`.

## Components: your own state and systems

gridworld knows an entity's place and nothing else. Anything else about it (hunger, a mind,
hit points, "is edible") is a component: any struct you write. You never register it.

``` cpp
struct Hunger { int level = 0; };                 // your code, your module

world.add<Hunger>(cat, {.level = 3});             // attach (replaces if already there)
if (Hunger* h = world.get<Hunger>(cat)) ++h->level;   // nullptr if it has none
world.has<Hunger>(cat);   world.remove<Hunger>(cat);

world.each<Mind, Hunger>([&](EntityId id, Mind& m, Hunger& h) { ... });   // a system
for (const Entity& e : world.at(c).with<Edible>()) ...                    // on one tile
```

- A pointer from `get` stays valid until that component is removed or the entity despawns.
  Despawning removes all of an entity's components; a reused slot starts with none.
- A system is a plain function of `World&`. You call your systems in your own game loop.
- `each` may add components and despawn other entities from inside the callback.
- Colors on screen are a component too: `view::Tint`.
- Creature types are data, not C++ types (the typed-object pattern): see `Species` in
  `sq_app/src/critters.cppm`, where a kitten is a cat record with a few fields overridden.
- `critters.cppm` is written only against this API and is the worked example.

## Glyphs: a character, or a texture region

What a tile kind or an entity looks like is a `Glyph`. It always has a character, and may also carry a
texture region for a graphical renderer. gridworld never loads or draws textures; it only carries the region.

``` cpp
map.tiles().add({"wall", '#', TileFlag::Blocks});                                   // a plain character
map.tiles().add({"wall", Glyph::textured('#', {.atlas = 0, .x = 16, .y = 0, .w = 16, .h = 16}),
                 TileFlag::Blocks});                                                // with a texture
world.spawn("keeper", Glyph::textured('@', {0, 0, 0, 16, 16}), {1, 1, 0});

e.glyph().ch();        // '@': always there, used by the terminal view, map files and the inspector
e.glyph().region();    // std::optional<TextureRegion>: atlas, x, y, w, h in pixels
view::look(world, c)   // the glyph to draw at c (entity first, else terrain) plus a terminal color
```

- A `char` converts to a `Glyph`, so `spawn("rat", 'r', ...)` and `{"floor", '.', ...}` are unchanged.
- `atlas` is an index into your own table of atlases. A renderer asks `view::look` (or the tile/entity)
  for the glyph, and draws `region()` when there is one and `ch()` otherwise.
- In files: `# wall blocks opaque tex=0:16,0,16,16` on a legend line and
  `entity 1 name="keeper" glyph="@" tex=0:0,0,16,16 ...` on an entity. The character stays the tile's key
  in the level rows, so two kinds cannot share one.

## Carrying

An entity is either standing on a tile or carried by another entity, never both.

``` cpp
world.pickUp(keeper, fish);     // same tile only; not itself; no cycles (a bag cannot hold its holder)
world.drop(fish);               // lands on the carrier's tile
for (const Entity& e : world.held(keeper)) ...
e.carried();  e.carrier();
```

- A carried entity is not on any tile, so `world.at(c).entities()` and `forEachVisible` skip it.
- Its `pos()` follows the carrier (nested carriers too). It cannot `move` or `moveTo` itself.
- Components stay on it. Despawning a carrier drops what it holds on its tile.

## Triggers, anchors and edges

Three pieces of data on the map, so stairs do not have to line up and maps can connect.

- **Anchor**: a name for a tile. `map.setAnchor("cellar_stairs", {12, 4, -1})`.
- **Trigger**: something on a tile that fires when an entity enters it, leaves it, or uses it.
  Kinds: `Link` (go to an anchor in this map), `Exit` (go to an anchor in another map), `Named`
  (the game decides what it means).
- **Edge**: where walking off a side of the map goes (`west east north south` -> map + anchor).

``` cpp
map.setAnchor("cellar", {12, 4, -1});
map.addTrigger({13, 3, 0}, {.kind = TriggerKind::Link, .when = TriggerWhen::Use, .name = "cellar"});
map.addTrigger({5, 1, 0},  {.kind = TriggerKind::Named, .when = TriggerWhen::Enter, .name = "creak"});
map.setEdge(Side::East, {"town.map", "west_gate"});

world.move(id, {1, 0, 0});      // walks; may queue events; true if it moved OR something was queued
world.use(id);                  // fires the Use triggers on the tile it stands on
world.exitTo(id, "harbor.map", "pier");   // queue an Exit by hand (a train does this)
for (TriggerEvent& ev : world.takeEvents()) { /* ev.who, ev.trigger */ }
```

- **Links happen immediately** inside `move`/`use`, and never show up as events. Arriving by a link (or by
  a transfer) fires no triggers, so two links pointing at each other cannot loop.
- **Named and Exit triggers become events.** `takeEvents()` drains them; with a `Realm` (below) you call
  `realm.process()` instead, which carries out the Exits and returns the rest.
- **Stairs**: climbing (`dz != 0`, from a `Climb` tile) tries, in order, (1) a `Link` trigger on that tile
  that goes the way you asked, (2) the tile straight above/below if it is open, (3) the nearest `Climb`
  tile on the next level within 8 tiles. So a map with no links still works; links just override it.
- Walking off the map with no edge defined simply fails. Corners are not edges. A carried entity
  cannot walk (it moves with its carrier).
- Names are single words (no spaces).

In a `.map` file these are three sections, after the levels:

```
[anchors]
cellar_stairs 12 4 -1
[triggers]
13 3 0 link cellar_stairs                 ; default on=use
5 1 0 named creak on=enter
17 3 0 exit town.map west_gate             ; default on=enter
[edges]
east town.map west_gate
```

`on=` is `enter`, `leave` or `use`. A link to an anchor that is not defined is a load error with a line
number. **Comments (`;`) are not allowed inside a `[level N]` block** (they would be read as map rows); put
them under any other section header.

## Several maps: the realm

`realm::Realm` keeps named maps and moves entities between them. Your `World` object stays the one
you draw and simulate; the realm swaps what is inside it.

``` cpp
realm::Realm realm(world, registry, "sq_app/assets");
realm.start("test.map");            // loads it into `world`
realm.setFocus(player);             // "the map you are in" follows this entity
// every turn, after things moved:
auto report = realm.process();      // carries out Exit events; report.events are the Named ones
if (report.mapChanged) player = realm.focus();   // the player has a NEW handle in the new map
for (auto& err : report.errors) { /* missing map or anchor */ }
```

- Maps you have visited stay in memory, frozen. Only the active map is simulated. `unload(name)` discards one.
- An entity crossing takes what it carries with it. It is copied (registered components only, `EntityId`
  fields pointing at things that did not travel become none) and the original is removed. **Handles change
  when an entity crosses**, which is why `focus()` is updated for you.
- `saveAll(folder)` writes one file per map in memory plus `realm.txt`; `restore(folder)` loads the
  active map from it and loads the others when something goes there (saved copy first, original otherwise).
- `file::transfer(from, group, to, at, registry)` is the underlying move, usable without a realm.

## Loading a map from text

`mapLoader` turns text into a `TileMap`; the file format is documented at the top of
`sq_app/src/mapLoader.cppm`.

``` cpp
auto map = parseMap(text);           // or loadMapFile("house.map")
if (!map) { std::println("{}", map.error()); return; }   // "line 7: unknown flag 'blokcs'"
World world(std::move(*map));
```

A legend line is `glyph name flags...` (a `_` in the name is a space); each `[level N]` block is one
z-level, rows top to bottom. A space is air; skipped levels are air. Optional: `[map]` with `width N` /
`height N` for a minimum size, and `[level N y=K]` when a level's first rows are air.
`sq_app/assets/test.map` is a complete example.

## Screens: the state machine

`stateMachine` is generic (it knows nothing about gridworld) and is for **menus and moving between
screens**, not for gameplay logic. A screen is a subclass of `state::State<Ctx>`; its menu is a vector
of lambdas and the number the user types is the index.

``` cpp
struct Home : state::State<App>
{
    std::string title() const override { return "Home"; }
    void show(state::Machine<App>& m) override { /* print this screen's information */ }
    void build(state::Machine<App>& m) override        // runs after every command
    {
        add("Feed the cat", [](auto& m) { feedCat(m.ctx()); m.say("Purr."); });
        add("Settings",     [](auto& m) { m.template push<Settings>(); });
    }
};
state::Machine<App> machine(app);  machine.push<Home>();  machine.run();
```

- Moves (`push`, `pop`, `replace`, `quit`) take effect after the command returns, so a command can
  pop its own screen. `m.say("...")` shows one line under the next draw.
- Built-in keys: `0`/`b` back, `q` quit, `n`/`p` page through menus longer than nine entries.
- Every input clears the screen (`terminal::clear()`) and redraws. All output goes through
  `terminal::out()` and all input through `terminal::in()`, so a test can `setOutput` / `setInput` with
  string streams and read the screen.

**Single-key screens.** A screen you play rather than read (a map you walk, a cursor you move) overrides
`keys()` to return true and `onKey(m, key)` to use each key press, with no Enter. Codes come from
`terminal::readKey()`: plain characters are their own code, arrows are `terminal::Key::Up/Down/Left/Right`,
plus `Escape`, `Enter`, `CtrlC`. A key `onKey` does not use falls through: `q` / Escape go back, Ctrl-C
quits. `keyHelp()` is the one line shown under the screen. Where a key needs a choice (which item?), push an
ordinary numbered menu screen.

## The inspector

`inspector::Menu` opens screens for every part of a world: overview, map browser (cursor, levels,
fog), tile detail, tile kinds, entity list and detail (position, carrier, held items, components),
components, and vision from any tile. Your own components appear once registered:

``` cpp
inspector::Context ctx{world};
ctx.addComponent<Hunger>("Hunger", [](const Hunger& h) { return std::format("{}/{}", h.level, h.hungryAt); });
inspector::Machine machine(ctx);  machine.push<inspector::Menu>();
```

From your own screens, `inspector::openEntity(m, id)`, `openTile(m, coord)` and `openVision(m, coord)` jump to
the matching screen.

## The caretaker game

`caretaker::Play` is a single-key screen, vim style:

| key | action |
| --- | --- |
| `h j k l` or arrows | walk west, south, north, east |
| `<` `>` | climb up / down stairs (a tile with the `climb` flag) |
| `u` | use the tile you stand on (fires its Use triggers, e.g. linked stairs) |
| `b` | board the train on your tile / get off the train |
| `g` / `d` | pick up / drop (a numbered menu opens when there is more than one choice) |
| `f` | feed a critter within one tile with food you carry |
| `.` / `W` | wait one / five turns |
| `i` | the inspector |
| `?` / `q` | help / back |

Every action that takes time runs `critters::tick`, moves the trains, and calls `realm.process()`.
A `caretaker::Train` is a component (`maps`, `anchors`, `dwell`): once someone is aboard (carried by it)
it waits `dwell` turns and then `exitTo`s the next stop, cycling. The maps `test.map`, `town.map`
and `harbor.map` in `sq_app/assets` connect through an east doorway and a train.
The map inspector uses the same movement keys
(`h j k l`, `< >` for levels, `f` fog, `i` inspect tile, `v` vision).

## Saving and loading a world

`worldFile` writes and reads a whole World as text: the map (same format as above), cells that differ
from their kind, and every entity with its components. `sq_app/assets/test.map` is the starting world and
`Save the game` in the app writes every map in memory to `sq_app/assets/save/` (see "Several maps").

``` cpp
file::Registry reg;                                   // which components can be saved, and how
reg.add<Hunger>("Hunger", [](auto& io, auto& h) {     // ONE function, used for saving and loading
    io.field("level", h.level);
    io.field("hungryAt", h.hungryAt);
});
reg.add<Keeper>("Keeper");                            // a component with no fields

auto text  = file::saveWorld(world, reg);             // std::expected<std::string, std::string>
auto again = file::parseWorld(*text, reg);            // std::expected<World, std::string>
file::saveWorldFile(world, reg, "save.map");   file::loadWorldFile("save.map", reg);
```

```
[cells]
cell 3 1 0 light=200 seen=1

[entities]
entity 3 name="kitten" glyph="k" x=4 y=2 z=0 priority=5
  Hunger level=0 hungryAt=3
  Mind food=[4,5]
entity 4 name="fish" glyph="f" x=2 y=3 z=0 priority=1 carrier=1 hold=0
```

- Fields can be bool, integers, floating point, enums, `std::string`, `EntityId`, `Coord`, and
  `std::vector` / `std::optional` of those.
- Entities are numbered in the file. An `EntityId` field is written as that number and comes back as the
  new entity's handle, so a `Mind` that remembers food still points at the right food after a load.
- `carrier=` and `hold=` (position in the inventory, oldest first) restore who carries what, in order.
- A field missing from the file keeps its default, so old saves load after you add a field. An unknown
  component or field name is an error with a line number (it catches typos). Unregistered components are not saved.
- A tile kind needs a unique glyph other than space, `;`, `[`, and a name without `_`; `saveWorld`
  reports an error instead of writing a file that would not load back.
