// Line of sight: TileMap::canSee, World::forEachVisible, World::reveal.
import gridworld;
import std;
#include "check.h"

using namespace sq;

// 7 x 3 map, z = -1..1. Floors on z=0 and z=-1, a wall at (3,1,0),
// and a staircase joining (5,2,0) and (5,2,-1). z=1 is open air.
static TileMap makeMap()
{
    TileMap map(7, 3, -1, 1);
    TileId floor = map.tiles().add({"floor", '.', TileFlag::Floor});
    TileId wall = map.tiles().add({"wall", '#', TileFlag::Blocks | TileFlag::Opaque});
    TileId stairs = map.tiles().add({"stairs", '>', TileFlag::Floor | TileFlag::Climb});
    map.fillLevel(0, floor);
    map.fillLevel(-1, floor);
    map.setTile({3, 1, 0}, wall);
    map.setTile({5, 2, 0}, stairs);
    map.setTile({5, 2, -1}, stairs);
    return map;
}

static void flat()
{
    TileMap map = makeMap();
    CHECK(map.canSee({0, 1, 0}, {2, 1, 0}));
    CHECK(map.canSee({0, 1, 0}, {3, 1, 0}));  // you can see the wall itself
    CHECK(!map.canSee({0, 1, 0}, {5, 1, 0})); // but not what is behind it
    CHECK(!map.canSee({6, 1, 0}, {1, 1, 0})); // from the other side too
    CHECK(map.canSee({0, 0, 0}, {6, 0, 0}));  // a clear row
    CHECK(map.canSee({2, 2, 0}, {2, 2, 0}));  // your own tile

    CHECK(!map.canSee({0, 1, 0}, {9, 1, 0})); // out of bounds is never visible
    CHECK(!map.canSee({9, 1, 0}, {0, 1, 0}));
}

// Corners: a room's corner tiles must be visible, but you cannot slip between two diagonal walls.
static void corners()
{
    TileMap map(5, 5, 0, 0);
    TileId wall = map.tiles().add({"wall", '#', TileFlag::Blocks | TileFlag::Opaque});

    // standing in the corner of a room, looking at its corner
    map.setTile({0, 1, 0}, wall);
    map.setTile({1, 0, 0}, wall);
    map.setTile({0, 0, 0}, wall);
    CHECK(map.canSee({1, 1, 0}, {0, 0, 0}));
    CHECK(map.canSee({3, 3, 0}, {0, 0, 0}));

    // a diagonal line past ONE wall gets through; between TWO diagonal walls it does not
    TileMap gap(5, 5, 0, 0);
    TileId w2 = gap.tiles().add({"wall", '#', TileFlag::Blocks | TileFlag::Opaque});
    gap.setTile({2, 1, 0}, w2);
    CHECK(gap.canSee({0, 0, 0}, {3, 3, 0}));
    gap.setTile({1, 2, 0}, w2);
    CHECK(!gap.canSee({0, 0, 0}, {3, 3, 0}));
}

static void vertical()
{
    TileMap map = makeMap();
    CHECK(!map.canSee({1, 1, 0}, {1, 1, -1})); // a floor is in the way
    CHECK(map.canSee({1, 1, 1}, {1, 1, 0}));   // from above you see the floor's top
    CHECK(!map.canSee({1, 1, 1}, {1, 1, -1})); // but not through it
    CHECK(!map.canSee({1, 1, -1}, {1, 1, 0})); // and not up through the cellar ceiling

    CHECK(map.canSee({5, 2, 0}, {5, 2, -1})); // stairs are open both ways
    CHECK(map.canSee({5, 2, -1}, {5, 2, 0}));
}

static void revealing()
{
    World w(makeMap());
    EntityId hero = w.spawn("hero", '@', {0, 1, 0});

    w.reveal(hero, 1);
    CHECK(w.map().seen({1, 1, 0}));
    CHECK(!w.map().seen({2, 1, 0})); // beyond the radius

    w.reveal(hero, 6);
    CHECK(w.map().seen({2, 1, 0}));
    CHECK(w.map().seen({3, 1, 0}));   // the wall
    CHECK(!w.map().seen({5, 1, 0}));  // behind the wall
    CHECK(w.map().seen({2, 0, 0}));   // a diagonal that clears the wall
    CHECK(w.map().seen({0, 1, 1}));   // the air above
    CHECK(!w.map().seen({0, 1, -1})); // the cellar below the floor
}

static void visibleCount()
{
    World w(makeMap());
    EntityId hero = w.spawn("hero", '@', {0, 1, 0});

    const World &cw = w; // the const overload hands out ConstTileRef
    int n = 0;
    cw.forEachVisible(hero, 1, [&](ConstTileRef) { ++n; });
    // The 2x3 tiles on z=0 and the 2x3 on z=1; the six on z=-1 are under the floor.
    CHECK(n == 12);
}

int main()
{
    flat();
    corners();
    vertical();
    revealing();
    visibleCount();
    return finish("sight_test");
}
