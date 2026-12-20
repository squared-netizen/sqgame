// TileMap: indexing, bounds, per-tile flags, standable.
import gridworld;
import std;
#include "check.h"

using namespace sq;

// A z range that starts below zero catches indexing mistakes.
static void indexing()
{
    TileMap map(4, 3, -2, 1); // z = -2..1
    CHECK(map.depth() == 4 && map.zMin() == -2 && map.zMax() == 1);

    // Give every cell its own tile kind, then read them all back: no two cells may share storage.
    std::vector<TileId> expected;
    for (int z = -2; z <= 1; ++z)
        for (int y = 0; y < 3; ++y)
            for (int x = 0; x < 4; ++x)
            {
                TileId id = map.tiles().add({"t", 't', TileFlag::None});
                map.setTile({x, y, z}, id);
                expected.push_back(id);
            }
    std::size_t i = 0;
    bool same = true;
    for (int z = -2; z <= 1; ++z)
        for (int y = 0; y < 3; ++y)
            for (int x = 0; x < 4; ++x)
                same = same && map.tileId({x, y, z}) == expected[i++];
    CHECK(same);

    // level(z) is one z-level, row-major.
    auto level = map.level(-1);
    CHECK(level.size() == 12);
    CHECK(level[2 * 4 + 3].tile == map.tileId({3, 2, -1}));
    CHECK(map.level(2).empty());
    CHECK(map.level(-3).empty());
}

static void bounds()
{
    TileMap map(4, 3, -2, 1);
    CHECK(map.inBounds({0, 0, -2}));
    CHECK(map.inBounds({3, 2, 1}));
    CHECK(!map.inBounds({4, 0, 0}));
    CHECK(!map.inBounds({0, 3, 0}));
    CHECK(!map.inBounds({0, 0, 2}));
    CHECK(!map.inBounds({0, 0, -3}));
    CHECK(!map.inBounds({-1, 0, 0}));
    CHECK(map.get({0, 0, 2}) == nullptr);
    CHECK(map.get({0, 0, 0}) != nullptr);

    // Out of bounds counts as solid in every direction, and has no tile.
    CHECK(map.blocked({-1, 0, 0}));
    CHECK(map.blocked({0, 0, 2}));
    CHECK(map.opaque({0, 0, -3}));
    CHECK(map.tileId({9, 9, 9}) == NO_TILE);
}

static void tileSet()
{
    TileMap map(2, 2, 0, 0);
    CHECK(map.tiles()[NO_TILE].name == "air");
    CHECK(map.terrain({0, 0, 0}).name == "air"); // untouched cells are air
    CHECK(map.tiles().size() == 1);
}

static void flagsPerTile()
{
    TileMap map(3, 3, 0, 0);
    TileId wall = map.tiles().add({"wall", '#', TileFlag::Blocks | TileFlag::Opaque});
    TileId floor = map.tiles().add({"floor", '.', TileFlag::Floor});

    // setTile copies the definition's flags into the cell...
    map.setTile({1, 1, 0}, wall);
    CHECK(map.blocked({1, 1, 0}) && map.opaque({1, 1, 0}));

    // ...and replacing the tile resets them but keeps the runtime Seen flag.
    map.at({1, 1, 0}).flags |= TileFlag::Seen;
    map.setTile({1, 1, 0}, floor);
    CHECK(!map.blocked({1, 1, 0}));
    CHECK(map.seen({1, 1, 0}));

    // A cell's flags can diverge from its kind: open a door on ONE tile.
    map.setTile({0, 0, 0}, wall);
    map.setTile({1, 0, 0}, wall);
    map.at({0, 0, 0}).flags &= ~TileFlag::Blocks;
    CHECK(!map.blocked({0, 0, 0}));
    CHECK(map.blocked({1, 0, 0}));
    CHECK(map.terrain({0, 0, 0}).name == "wall"); // still the same kind
}

static void standable()
{
    TileMap map(3, 3, -1, 1);
    TileId floor = map.tiles().add({"floor", '.', TileFlag::Floor});
    TileId wall = map.tiles().add({"wall", '#', TileFlag::Blocks | TileFlag::Opaque});
    map.fillLevel(0, floor);
    map.setTile({0, 0, 0}, wall);

    CHECK(map.standable({1, 1, 0}));  // a floor in its own cell
    CHECK(!map.standable({1, 1, 1})); // air above a floor
    CHECK(!map.standable({0, 0, 0})); // a wall

    // The other style: no floor tile, but solid ground below.
    map.setTile({2, 2, 0}, NO_TILE);
    map.setTile({2, 2, -1}, wall);
    CHECK(map.standable({2, 2, 0}));
    CHECK(!map.standable({2, 2, 1})); // air over air
}

int main()
{
    indexing();
    bounds();
    tileSet();
    flagsPerTile();
    standable();
    return finish("tilemap_test");
}
