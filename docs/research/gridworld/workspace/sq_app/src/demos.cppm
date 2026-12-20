// The printed (non-interactive) demos: what the API looks like in use.
export module demos;

import std;
import critters;
import gridworld;
import terminal;
import view;

namespace
{
using namespace sq;

void mapDemo()
{

    // ---- build the map: z = -1 (cellar), 0 (ground), +1 (air above) --------------
    TileMap map(10, 6, -1, 1);
    TileId floor = map.tiles().add({"floor", '.', TileFlag::Floor});
    TileId wall = map.tiles().add({"wall", '#', TileFlag::Blocks | TileFlag::Opaque});
    TileId water = map.tiles().add({"water", '~', TileFlag::Blocks | TileFlag::Liquid});
    TileId rock = map.tiles().add({"rock", '%', TileFlag::Blocks | TileFlag::Opaque});
    TileId cellar = map.tiles().add({"cellar floor", ',', TileFlag::Floor});
    TileId down = map.tiles().add({"stairs down", '>', TileFlag::Floor | TileFlag::Climb});
    TileId up = map.tiles().add({"stairs up", '<', TileFlag::Floor | TileFlag::Climb});

    // ground plane
    map.fillLevel(0, floor);
    for (int x = 0; x < 10; ++x)
    {
        map.setTile({x, 0, 0}, wall);
        map.setTile({x, 5, 0}, wall);
    }
    for (int y = 0; y < 6; ++y)
    {
        map.setTile({0, y, 0}, wall);
        map.setTile({9, y, 0}, wall);
    }
    map.setTile({5, 2, 0}, water);
    map.setTile({7, 3, 0}, down);

    // below: solid rock with a small cellar carved out
    map.fillLevel(-1, rock);
    for (int y = 2; y <= 4; ++y)
        for (int x = 6; x <= 8; ++x)
            map.setTile({x, y, -1}, cellar);
    map.setTile({7, 3, -1}, up);

    // z = +1 is left as air (NO_TILE)

    // per-tile state lives in the cell: a torch on one tile
    map.at({3, 1, 0}).light = 200;

    World world(std::move(map));

    // ---- put things on it ------------------------------------------------------
    // spawn(name, glyph, pos, priority): the highest priority is drawn when things share a tile
    EntityId hero = world.spawn("hero", '@', {1, 1, 0}, 10);
    world.spawn("potion", '!', {3, 1, 0});
    world.spawn("key", 'k', {3, 1, 0}); // two things, one tile
    world.spawn("gold", '$', {2, 3, 0});
    world.spawn("rat", 'r', {4, 2, 0}, 5);
    world.spawn("chest", 'C', {8, 4, -1});

    // colors are a component (see view::Tint); anything you attach is yours
    world.add<view::Tint>(hero, {terminal::Color::Yellow});
    world.add<view::Tint>(world.entitiesAt({4, 2, 0}).front().id(), {terminal::Color::Red});

    view::heading("z=0");
    view::level(world, 0);
    view::heading("z=-1");
    view::level(world, -1);

    // ---- ask a tile what it is and what is on it -------------------------------
    view::heading("asking tiles");
    view::tile(world, {3, 1, 0});  // two items and a torch
    view::tile(world, {0, 0, 0});  // a wall
    view::tile(world, {5, 2, 0});  // water
    view::tile(world, {1, 1, -1}); // rock below the ground plane
    view::tile(world, {1, 1, 9});  // out of bounds counts as solid

    view::heading("height and depth");
    for (Coord c : {Coord{1, 1, 0}, Coord{1, 1, 1}})
        std::println(terminal::out(), "{} standable: {}", c, world.map().standable(c));

    // ---- an entity looks around; reveal what it sees (a property OF the tile) ---
    view::heading(std::format("hero at {} looks around (radius 2)", world.find(hero)->pos()));
    world.reveal(hero, 2); // marks every tile the hero can see as Seen
    world.forEachVisible(hero, 2,
                         [&](ConstTileRef t)
                         {
                             for (const Entity &e : t.entities())
                                 if (e.id() != hero)
                                     std::println(terminal::out(), "  {} at {}", e.name(), t.pos());
                         });
    std::println(terminal::out(), "\nz=0 as hero remembers it:");
    view::level(world, 0, {.fog = true});

    // ---- vertical movement ------------------------------------------------------
    view::heading("stairs");
    std::println(terminal::out(), "descend from a plain floor tile: {}", world.move(hero, {0, 0, -1}));
    for (int i = 0; i < 6; ++i)
        world.move(hero, {1, 0, 0});
    for (int i = 0; i < 2; ++i)
        world.move(hero, {0, 1, 0});
    const Coord here = world.find(hero)->pos();
    std::println(terminal::out(), "hero now at {} on {}", here, world.at(here).terrain().name);

    std::println(terminal::out(), "6-neighbours here:");
    for (auto t : world.neighbors(here, Neighborhood::Six))
        std::println(terminal::out(), "  {} {} {}", t.pos(), t.terrain().name, t.blocked() ? "[blocked]" : "[open]");

    std::println(terminal::out(), "descend on stairs: {}, now at {}", world.move(hero, {0, 0, -1}),
                 world.find(hero)->pos());
    world.reveal(hero, 2);
    std::println(terminal::out(), "\nz=-1 as hero remembers it:");
    view::level(world, -1, {.fog = true});

    // ---- stable references ------------------------------------------------------
    view::heading("references");
    Entity *p = world.find(hero);
    for (int i = 0; i < 1000; ++i)
        world.spawn("junk", 'j', {8, 4, 0});
    std::println(terminal::out(), "hero pointer stable after 1000 spawns: {}", p == world.find(hero));

    EntityId rat = world.entitiesAt({4, 2, 0}).front().id();
    world.despawn(rat);
    std::println(terminal::out(), "rat handle valid after despawn: {}", world.find(rat) != nullptr);
    std::println(terminal::out(), "rat's color component after despawn: {}", world.get<view::Tint>(rat) != nullptr);
    std::println(terminal::out(), "sizeof(Cell) = {} bytes", sizeof(Cell));
}

void critterDemo()
{
    TileMap map(14, 5, 0, 0);
    TileId floor = map.tiles().add({"floor", '.', TileFlag::Floor});
    TileId wall = map.tiles().add({"wall", '#', TileFlag::Blocks | TileFlag::Opaque});
    map.fillLevel(0, floor);
    for (int x = 0; x < 14; ++x)
    {
        map.setTile({x, 0, 0}, wall);
        map.setTile({x, 4, 0}, wall);
    }
    for (int y = 0; y < 5; ++y)
    {
        map.setTile({0, y, 0}, wall);
        map.setTile({13, y, 0}, wall);
    }
    World world(std::move(map));

    EntityId cat = critters::spawn(world, critters::CAT, {2, 2, 0});
    EntityId kitten = critters::spawn(world, critters::KITTEN, {2, 3, 0});
    critters::spawnFood(world, "fish", 'f', {10, 2, 0}, 6);
    critters::spawnFood(world, "milk", 'm', {5, 3, 0}, 4);

    for (int t = 0; t <= 16; ++t)
    {
        if (t % 4 == 0)
        {
            view::heading(std::format("critters, tick {}", t));
            view::level(world, 0);
            std::println(terminal::out(), "{}", critters::describe(world, cat));
            std::println(terminal::out(), "{}", critters::describe(world, kitten));
        }
        critters::tick(world);
    }
}
} // namespace

export namespace sq::demos
{
// Prints both demos.
void run()
{
    mapDemo();
    critterDemo();
}
} // namespace sq::demos
