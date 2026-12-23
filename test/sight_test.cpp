// Sight and map memory (bubble-view.md, sections 1 to 3
// and 8): shadowcasting is symmetric and sees past no
// wall, light cuts it, levels below show through open
// cells to four levels, memory keeps what was seen and
// survives a save.
#include "check.hpp"

import std;
import sq.drive;
import sqgame;

#include "fixtures.hpp"
// After fixtures.hpp, which it uses.
#include "colony.hpp"

namespace
{

using namespace sqgame;
using namespace fixtures;

const Catalog *cat = nullptr;

std::uint32_t
num(std::string_view kind, std::string_view id)
{
    return cat->number(
        kind,
        std::string("universe.colony:") + std::string(id));
}

/// A lit room on the station's grid: floor everywhere on
/// levels -5 to 1, walls where asked.
struct Room
{
    Map map;
    std::optional<Game> game;
    std::uint32_t grid = 0;
    std::uint32_t floor = 0;
    std::uint32_t wall = 0;
    std::uint32_t air = 0;

    explicit Room(
        std::int32_t side = 30,
        std::uint8_t light = 128)
    {
        Grid &g = *map.make_grid(
                          *cat->content().find(
                              "world",
                              "universe.colony:station"),
                          cat->content())
                       .value();
        grid = g.number();
        game.emplace(*cat, map, 3);
        floor = num("terrain", "floor.concrete");
        wall = num("terrain", "wall.concrete");
        air = num("terrain", "air");
        for (std::int8_t z = -5; z <= 1; ++z)
        {
            for (std::int32_t y = 0; y < side; ++y)
            {
                for (std::int32_t x = 0; x < side; ++x)
                {
                    put(TileAbs{x, y, z}, floor, light);
                }
            }
        }
    }

    void
    put(TileAbs t,
        std::uint32_t terrain,
        std::uint8_t light = 128)
    {
        game->set_cell(grid, t, terrain);
        Cell c = map.grid(grid)->at(t);
        c.light = light;
        map.grid(grid)->set(t, c);
    }

    Viewer
    at(std::int32_t x,
       std::int32_t y,
       std::int8_t z = 0,
       std::int32_t range = 40)
    {
        Viewer v;
        v.grid = grid;
        v.at = TileAbs{x, y, z};
        v.range = range;
        return v;
    }
};

void
symmetric()
{
    // Pillars in a 30 by 30 room: every pair of floor cells
    // sees each other both ways or neither.
    Room r;
    Game &g = *r.game;
    std::vector<TileAbs> floors;
    for (std::int32_t y = 0; y < 30; ++y)
    {
        for (std::int32_t x = 0; x < 30; ++x)
        {
            const TileAbs t{x, y, 0};
            if ((x * 7 + y * 13) % 11 == 0 && x % 3 != 0)
            {
                r.put(t, r.wall);
            }
            else
            {
                floors.push_back(t);
            }
        }
    }
    std::map<std::pair<std::int32_t, std::int32_t>, Sight>
        seen;
    for (const TileAbs t : floors)
    {
        Viewer v = r.at(t.x, t.y);
        v.levels_below = 0;
        seen.emplace(
            std::pair{t.x, t.y},
            look(g, v, 61, 61));
    }
    std::int64_t pairs = 0;
    std::int64_t asym = 0;
    std::int64_t visible = 0;
    std::int64_t bresenham_agrees = 0;
    for (const TileAbs a : floors)
    {
        const Sight &sa = seen.at({a.x, a.y});
        for (const TileAbs b : floors)
        {
            const Sight &sb = seen.at({b.x, b.y});
            ++pairs;
            if (sa.sees(b) != sb.sees(a))
            {
                ++asym;
            }
            if (sa.sees(b))
            {
                ++visible;
                if (g.line_of_sight(r.grid, a, b))
                {
                    ++bresenham_agrees;
                }
            }
        }
    }
    CHECK_EQ(asym, std::int64_t{0});
    CHECK(visible > 0);
    std::println(
        "sight_test: {} pairs, {} visible, {} of them with "
        "a "
        "clear Bresenham line too ({} per mille)",
        pairs,
        visible,
        bresenham_agrees,
        bresenham_agrees * 1000
            / std::max<std::int64_t>(1, visible));
}

void
open_room_and_walls()
{
    Room r;
    Game &g = *r.game;
    Viewer v = r.at(15, 15);
    v.levels_below = 0;
    // An open room: every cell in range seen, each with a
    // clear line (the shot's line agrees).
    {
        const Sight s = look(g, v, 31, 31);
        for (std::int32_t y = 0; y < 30; ++y)
        {
            for (std::int32_t x = 0; x < 30; ++x)
            {
                const TileAbs t{x, y, 0};
                CHECK(s.sees(t));
                CHECK(g.line_of_sight(r.grid, v.at, t));
            }
        }
    }
    // A wall across the room: nothing past it, the wall
    // itself seen.
    for (std::int32_t x = 0; x < 30; ++x)
    {
        r.put(TileAbs{x, 10, 0}, r.wall);
    }
    const Sight s = look(g, v, 31, 31);
    for (std::int32_t x = 0; x < 30; ++x)
    {
        CHECK(
            s.sees(TileAbs{x, 10, 0})
            == (std::abs(x - 15) <= 15));
        for (std::int32_t y = 0; y < 10; ++y)
        {
            CHECK(!s.sees(TileAbs{x, y, 0}));
        }
    }
    // A corner: around a wall's end, never through it.
    Room c;
    for (std::int32_t y = 0; y <= 10; ++y)
    {
        c.put(TileAbs{10, y, 0}, c.wall);
    }
    for (std::int32_t x = 0; x <= 10; ++x)
    {
        c.put(TileAbs{x, 10, 0}, c.wall);
    }
    Viewer cv = c.at(5, 15);
    cv.levels_below = 0;
    const Sight cs = look(*c.game, cv, 41, 41);
    // Inside the walled corner is never seen.
    for (std::int32_t y = 0; y < 10; ++y)
    {
        for (std::int32_t x = 0; x < 10; ++x)
        {
            CHECK(!cs.sees(TileAbs{x, y, 0}));
        }
    }
    // Range: a cell past the range is not seen.
    Viewer near = r.at(15, 25, 0, 3);
    near.levels_below = 0;
    const Sight ns = look(g, near, 31, 31);
    CHECK(ns.sees(TileAbs{15, 22, 0}));
    CHECK(!ns.sees(TileAbs{15, 21, 0}));
    CHECK(can_see(g, r.at(15, 25), TileAbs{20, 25, 0}));
    CHECK(!can_see(g, r.at(15, 25), TileAbs{15, 5, 0}));
}

void
light()
{
    // A dark room (the station has no daylight): a dark
    // cell beyond 1 is unseen without night vision, seen
    // with it.
    Room r(30, 0);
    Game &g = *r.game;
    Viewer v = r.at(15, 15);
    v.levels_below = 0;
    const Sight blind = look(g, v, 31, 31);
    CHECK(blind.sees(TileAbs{16, 15, 0}));
    CHECK(blind.sees(TileAbs{16, 16, 0}));
    CHECK(!blind.sees(TileAbs{17, 15, 0}));
    v.night = 3;
    const Sight owl = look(g, v, 31, 31);
    CHECK(owl.sees(TileAbs{18, 15, 0}));
    CHECK(!owl.sees(TileAbs{20, 15, 0}));
    // A lit cell far off is seen in the dark.
    r.put(TileAbs{25, 15, 0}, r.floor, 200);
    v.night = 1;
    const Sight lamp = look(g, v, 31, 31);
    CHECK(lamp.sees(TileAbs{25, 15, 0}));
    CHECK(!lamp.sees(TileAbs{24, 15, 0}));
    // Bands.
    CHECK(band_of(0) == LightBand::dark);
    CHECK(band_of(15) == LightBand::dark);
    CHECK(band_of(16) == LightBand::dim);
    CHECK(band_of(64) == LightBand::lit);
    CHECK(band_of(192) == LightBand::bright);
    CHECK_EQ(int(ambient_light(g, r.grid, 0)), 0);
}

void
levels_below()
{
    Room r;
    Game &g = *r.game;
    Viewer v = r.at(15, 15, 1);
    // A floor blocks the level below.
    const Sight s = look(g, v, 31, 31);
    CHECK(!s.sees(TileAbs{16, 15, 0}));
    // An open shaft beside it: down to four levels below.
    for (std::int8_t z = 1; z >= -4; --z)
    {
        r.put(TileAbs{16, 15, z}, r.air);
    }
    const Sight shaft = look(g, v, 31, 31);
    CHECK(shaft.sees(TileAbs{16, 15, 1}));
    CHECK(shaft.sees(TileAbs{16, 15, 0}));
    CHECK(shaft.sees(TileAbs{16, 15, -3}));
    // Depth 5 is never sent.
    CHECK(!shaft.sees(TileAbs{16, 15, -4}));
    CHECK(!shaft.inside(TileAbs{16, 15, -4}));
    CHECK(!shaft.sees(TileAbs{17, 15, 0}));
}

void
memory()
{
    Room r;
    Game &g = *r.game;
    const auto door = num("terrain", "door.hull");
    const auto open = num("terrain", "door.hull.open");
    r.put(TileAbs{20, 15, 0}, open);
    Viewer v = r.at(15, 15);
    v.levels_below = 0;
    Memory m;
    m.update(g, look(g, v, 31, 31));
    CHECK(m.at(r.grid, TileAbs{20, 15, 0}).has_value());
    CHECK_EQ(
        m.at(r.grid, TileAbs{20, 15, 0})->terrain,
        std::uint16_t(open));
    CHECK(!m.at(r.grid, TileAbs{60, 60, 0}).has_value());
    // Closed out of sight: memory still says open.
    r.put(TileAbs{20, 15, 0}, door);
    CHECK_EQ(
        m.at(r.grid, TileAbs{20, 15, 0})->terrain,
        std::uint16_t(open));
    // Seen again: closed.
    m.update(g, look(g, v, 31, 31));
    CHECK_EQ(
        m.at(r.grid, TileAbs{20, 15, 0})->terrain,
        std::uint16_t(door));
    // A creature leaves no memory; an item does.
    const Handle rat = g.spawn(
        num("species", "hound"),
        on_grid(r.grid, TileAbs{12, 15, 0}),
        2);
    (void)rat;
    const Handle knife = g.spawn_item(
        num("item", "knife.combat"),
        on_grid(r.grid, TileAbs{13, 15, 0}));
    (void)knife;
    m.update(g, look(g, v, 31, 31));
    CHECK_EQ(
        m.at(r.grid, TileAbs{12, 15, 0})->item,
        std::uint16_t{0});
    CHECK_EQ(
        m.at(r.grid, TileAbs{13, 15, 0})->item,
        std::uint16_t(num("item", "knife.combat")));
    // Saved and read back exactly, region by region.
    Memory back;
    for (const auto &[grid, rx, ry] : m.regions())
    {
        const auto bytes = m.write_region(grid, rx, ry);
        CHECK(back.read_region(bytes).has_value());
    }
    CHECK(back == m);
    CHECK_EQ(back.count(), m.count());
    CHECK(!back.read_region(std::vector<std::byte>(3))
               .has_value());
    // A negative chunk's region round-trips too.
    Memory neg;
    neg.remember(
        r.grid,
        TileAbs{-1000, -3, -2},
        Remembered{5, 6, 7});
    Memory neg_back;
    for (const auto &[grid, rx, ry] : neg.regions())
    {
        CHECK(
            neg_back
                .read_region(neg.write_region(grid, rx, ry))
                .has_value());
    }
    CHECK(neg_back == neg);
    std::println(
        "sight_test: {} cells remembered in {} pages, {} "
        "bytes",
        m.count(),
        m.pages(),
        m.bytes());
}

void
view_round_trip()
{
    // The snapshot round-trips: written by the model, read
    // back, every field the same; with the reader never
    // reading, the builder goes on (it holds no reader).
    Room r;
    Game &g = *r.game;
    const Handle me = g.spawn(
        num("species", "human"),
        on_grid(r.grid, TileAbs{15, 15, 0}),
        1);
    const Handle dog = g.spawn(
        num("species", "hound"),
        on_grid(r.grid, TileAbs{18, 15, 0}),
        2);
    (void)g.spawn_item(
        num("item", "knife.combat"),
        on_grid(r.grid, TileAbs{14, 15, 0}));
    for (std::int32_t x = 0; x < 30; ++x)
    {
        r.put(TileAbs{x, 10, 0}, r.wall);
    }
    Memory m;
    ViewBuilder b;
    b.width = 41;
    b.height = 21;
    const View v = b.build(g, me, m);
    CHECK_EQ(v.width, std::uint16_t{41});
    CHECK_EQ(v.levels_below, std::uint8_t{4});
    CHECK_EQ(v.cells.size(), std::size_t{41 * 21 * 5});
    const auto bytes = write_view(v);
    CHECK_EQ(bytes.size(), view_bytes(v));
    const auto back = read_view(bytes);
    CHECK(back.has_value());
    CHECK(back.has_value() && *back == v);
    CHECK(!read_view(std::span(bytes).first(bytes.size() - 1)).has_value());
    // Self and a hostile hound; the knife as an item.
    bool self = false;
    bool hostile = false;
    for (const ViewEntity &e : v.entities)
    {
        self = self || (e.relation == Relation::self && e.id == g.store.id(me));
        hostile = hostile || (e.relation == Relation::hostile && e.id == g.store.id(dog));
    }
    CHECK(self);
    CHECK(hostile);
    CHECK_EQ(v.items.size(), std::size_t{1});
    // The wall joins east and west, and is seen; the cell
    // past it is unseen.
    const std::int32_t wx = 15 - v.corner.x;
    const std::int32_t wy = 10 - v.corner.y;
    const ViewCell &w = v.cell(wx, wy);
    CHECK(w.seen() == Visibility::visible);
    CHECK_EQ(w.masks & 0x0f, 0x0a);
    CHECK(v.cell(wx, wy - 1).seen() == Visibility::unseen);
    // The hound steps: a moved event, from and to.
    g.store.move(dog, on_grid(r.grid, TileAbs{19, 15, 0}));
    const View v2 = b.build(g, me, m);
    bool moved = false;
    for (const ViewEvent &e : v2.events)
    {
        if (e.kind == ViewEventKind::moved && e.who == g.store.id(dog))
        {
            moved = e.fx + v2.corner.x == 18 && e.tx + v2.corner.x == 19;
        }
    }
    CHECK(moved);
    CHECK(v2.sequence == v.sequence + 1);
    // Remembered: step away behind the wall's far side, the
    // room stays as memory.
    g.store.move(me, on_grid(r.grid, TileAbs{15, 5, 0}));
    const View v3 = b.build(g, me, m);
    const ViewCell &old = v3.cell(15 - v3.corner.x, 15 - v3.corner.y);
    CHECK(old.seen() == Visibility::remembered);
    std::println("sight_test: a 41 by 21 view with 4 levels below is {} bytes", bytes.size());
}

} // namespace

int
main()
{
    cat = &*colony("sight_test").catalog;
    symmetric();
    open_room_and_walls();
    light();
    levels_below();
    memory();
    view_round_trip();
    return checks_done("sight_test");
}
