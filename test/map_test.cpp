// The multi-scale map model (map-model.md, section 8),
// the parts Sprint 2 builds: grids nested in a star
// system, storey cells, shapes, wrapping, digging and
// the bubble. Entities crossing between grids, hull
// breaches and local space come with entities (Sprint 3).
#include "check.hpp"

import std;
import sq.drive;
import sqgame;

#include "fixtures.hpp"

namespace
{

using namespace sqgame;
using namespace fixtures;

std::optional<Cartridge> universe;
std::optional<Content> content;

const Record &
world(std::string_view id)
{
    return *content->find(
        "world",
        std::string("universe.colony:") + std::string(id));
}

void
four_grids()
{
    Map map;
    Grid *system
        = map.make_grid(world("system"), *content).value();
    Grid *planet
        = map.make_grid(world("first-landing"), *content)
              .value();
    Grid *station
        = map.make_grid(world("station"), *content).value();
    Grid *ship
        = map.make_grid(world("shuttle"), *content).value();
    CHECK_EQ(map.grids().size(), 4u);
    CHECK(system->kind() == GridKind::space);
    CHECK(planet->kind() == GridKind::surface);
    CHECK(station->kind() == GridKind::vessel);
    CHECK_EQ(system->cell_mm(), 1'000'000'000'000);
    CHECK_EQ(planet->edges().width, 16 * 4096);
    CHECK(planet->edges().wraps_x);
    CHECK_EQ(int{planet->z_min()}, -10);
    // The station and ship are placed in the system; the
    // surface is linked to its body there.
    station->placement = Placement{
        system->number(),
        TileAbs{2000, 2000, 0},
        0};
    ship->placement = Placement{
        system->number(),
        TileAbs{2010, 1990, 1},
        2};
    planet->placement.parent = system->number();
    CHECK_EQ(station->placement.parent, system->number());
    // Grid numbers are never reused.
    CHECK_EQ(map.next_number(), 5u);
    // A ship moves by whole cells and turns by 45 degree
    // steps, one at a time.
    ship->move(Delta{1, -1, 0});
    CHECK(
        ship->placement.position
        == (TileAbs{2011, 1989, 1}));
    ship->turn(1);
    CHECK_EQ(int{ship->placement.facing}, 3);
    for (int i = 0; i < 4; ++i)
    {
        ship->turn(-1);
    }
    CHECK_EQ(int{ship->placement.facing}, 7);
    ship->turn(1);
    CHECK_EQ(int{ship->placement.facing}, 0);
}

void
cells_and_levels()
{
    Map map;
    Grid &g
        = *map.make_grid(world("first-landing"), *content)
               .value();
    const TileTypes types = TileTypes::of(*content);
    const auto air = types.terrain("universe.colony:air");
    const auto rock = types.terrain("universe.colony:rock");
    const auto floor
        = types.terrain("universe.colony:floor.concrete");
    const auto wall
        = types.terrain("universe.colony:wall.concrete");
    const auto chair
        = types.furniture("universe.colony:chair");
    CHECK(air != 0 && rock != 0 && floor != 0 && wall != 0);
    // Never built: air at and above 0, rock below.
    CHECK_EQ(g.at(TileAbs{100, 100, 0}).terrain, air);
    CHECK_EQ(g.at(TileAbs{100, 100, 5}).terrain, air);
    CHECK_EQ(g.at(TileAbs{100, 100, -1}).terrain, rock);
    CHECK(g.chunk(ChunkAbs{6, 6, 0}) == nullptr);
    // A level outside the grid, and a y off the map.
    CHECK(g.at(TileAbs{0, 0, 11}) == off_map_cell);
    CHECK(g.at(TileAbs{0, -1, 0}) == off_map_cell);
    CHECK(!g.set(TileAbs{0, -1, 0}, types.cell(floor)));
    // A building: floor, walls, a chair.
    for (std::int32_t x = 100; x < 106; ++x)
    {
        for (std::int32_t y = 100; y < 106; ++y)
        {
            const bool edge = x == 100 || x == 105
                              || y == 100 || y == 105;
            CHECK(g.set(
                TileAbs{x, y, 0},
                types.cell(edge ? wall : floor)));
        }
    }
    g.set(TileAbs{102, 102, 0}, types.cell(floor, chair));
    const Cell c = g.at(TileAbs{102, 102, 0});
    CHECK_EQ(c.terrain, floor);
    CHECK_EQ(c.furniture, chair);
    // Flags start from the terrain's and furniture's.
    CHECK(
        (g.at(TileAbs{100, 100, 0}).flags
         & tile_flag_bit("opaque"))
        != 0);
    CHECK((c.flags & tile_flag_bit("opaque")) == 0);
    // Digging down under the building lowers cells level
    // by level on the same grid.
    g.set(TileAbs{102, 103, -1}, types.cell(air));
    g.set(TileAbs{102, 103, -2}, types.cell(air));
    CHECK_EQ(g.at(TileAbs{102, 103, -1}).terrain, air);
    CHECK_EQ(g.at(TileAbs{102, 103, -2}).terrain, air);
    CHECK_EQ(g.at(TileAbs{102, 103, -3}).terrain, rock);
    CHECK_EQ(g.at(TileAbs{103, 103, -1}).terrain, rock);
    // One chunk was made; its untouched levels cost one
    // cell each.
    const Chunk *ch
        = g.chunk(chunk_of(TileAbs{102, 102, 0}));
    CHECK(ch != nullptr);
    CHECK(ch->level(5).is_uniform());
    CHECK(ch->level(-5).is_uniform());
    CHECK(!ch->level(0).is_uniform());
    CHECK(!ch->level(-1).is_uniform());
    // Wrapping: x past the east edge is the west.
    g.set(TileAbs{-1, 50, 0}, types.cell(wall));
    CHECK_EQ(
        g.at(TileAbs{16 * 4096 - 1, 50, 0}).terrain,
        wall);
}

void
shapes()
{
    const auto t = [](std::string_view id) -> const Record &
    {
        return *content->find(
            "terrain",
            std::string("universe.colony:")
                + std::string(id));
    };
    // A storey cell holds 3,000,000 ml.
    CHECK_EQ(open_volume_ml(t("air")), 3'000'000);
    CHECK_EQ(
        open_volume_ml(t("floor.concrete")),
        3'000'000);
    CHECK_EQ(open_volume_ml(t("wall.concrete")), 0);
    // A ramp facing north rising to step 4 (1 m): a wedge
    // of 0.5 m3 solid.
    const Record &ramp = t("ramp.concrete.north");
    CHECK_EQ(ramp.text("shape"), "ramp_north");
    CHECK_EQ(ramp.integer("top"), 4);
    CHECK_EQ(open_volume_ml(ramp), 2'500'000);
}

void
lap()
{
    // A small wrapping test world: 48 by 16 tiles.
    Loader loader;
    loader.add(
        CartridgeRecords{"t", {}, {{"data/a.json", R"([
  { "kind": "terrain", "id": "ground", "name": "ground" },
  { "kind": "world", "id": "ring", "name": "ring",
    "grid_kind": "vessel", "cells_x": 48, "cells_y": 16,
    "wraps_x": true, "default_cell": { "terrain": "ground" } }
])"}}});
    auto small = loader.finish();
    CHECK(small.has_value());
    Map map;
    Grid &g = *map.make_grid(
                      *small->find("world", "t:ring"),
                      *small)
                   .value();
    const TileAbs start{5, 7, 0};
    TileAbs at = start;
    for (int i = 0; i < 48; ++i)
    {
        at = neighbour(at, 2, g.edges());
        CHECK(on_map(at, g.edges()));
    }
    CHECK(at == start);
    // A width not in whole chunks is refused.
    Loader odd;
    odd.add(CartridgeRecords{"t", {}, {{"data/a.json", R"([
  { "kind": "terrain", "id": "ground", "name": "ground" },
  { "kind": "world", "id": "ring", "name": "ring",
    "grid_kind": "vessel", "cells_x": 50, "cells_y": 16,
    "wraps_x": true, "default_cell": { "terrain": "ground" } }
])"}}});
    auto odd_content = odd.finish();
    CHECK(!Map{}
               .make_grid(
                   *odd_content->find("world", "t:ring"),
                   *odd_content)
               .has_value());
}

void
bubble()
{
    Map map;
    const Grid &g
        = *map.make_grid(world("first-landing"), *content)
               .value();
    Bubble b(g, chunk_of(TileAbs{1000, 1000, 0}));
    CHECK_EQ(b.chunks().size(), 81u);
    CHECK(
        b.contains(chunk_of(TileAbs{1000 + 64, 1000, 0})));
    CHECK(
        !b.contains(chunk_of(TileAbs{1000 + 80, 1000, 0})));
    // Crossing a chunk edge northward shifts one row.
    const TileAbs edge{1000, (1000 / 16) * 16, 0};
    auto none = b.follow(edge);
    CHECK(none.leaving.empty() && none.entering.empty());
    auto s = b.follow(edge + Delta{0, -1, 0});
    CHECK_EQ(s.leaving.size(), 9u);
    CHECK_EQ(s.entering.size(), 9u);
    for (const ChunkAbs &c : s.leaving)
    {
        CHECK_EQ(c.y, chunk_of(edge).y + 4);
    }
    for (const ChunkAbs &c : s.entering)
    {
        CHECK_EQ(c.y, chunk_of(edge).y - 5);
    }
    // Across the wrap: a bubble at x 0 holds chunks at
    // the east edge.
    Bubble w(g, ChunkAbs{0, 30, 0});
    CHECK(w.contains(ChunkAbs{16 * 256 - 1, 30, 0}));
    const auto wrapped_chunks = w.chunks();
    CHECK_EQ(wrapped_chunks.front().x, 16 * 256 - 4);
}

} // namespace

int
main()
{
    work_dir("map_test");
    universe = Cartridge::open(
                   pack_folder("test/data/universe.colony"))
                   .value();
    std::vector<const Cartridge *> set{&*universe};
    auto loaded = sqgame::load(set);
    if (!loaded.has_value())
    {
        for (const auto &p : loaded.error())
        {
            std::println(std::cerr, "{}", p.text());
        }
        return 1;
    }
    content = std::move(*loaded);
    four_grids();
    cells_and_levels();
    shapes();
    lap();
    bubble();
    return checks_done("map_test");
}
