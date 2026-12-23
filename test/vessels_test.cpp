// Vehicles and vessels (vehicles.md, section 9): stats
// from parts, placing at every heading, turning, skids,
// coasting, crashes, boarding, hull breaches, air, a
// creature walking out into local space and back, and
// local space shared by near ships.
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

/// The planet with a flat field of soil, 80 by 80 from
/// (1000, 1000).
struct Field
{
    Map map;
    std::optional<Game> game;
    std::uint32_t grid = 0;

    explicit Field(std::uint64_t seed = 3)
    {
        Grid &g
            = *map.make_grid(
                      *cat->content().find(
                          "world",
                          "universe.colony:first-landing"),
                      cat->content())
                   .value();
        grid = g.number();
        game.emplace(*cat, map, seed);
        const auto soil = num("terrain", "soil");
        for (std::int32_t y = 1000; y < 1080; ++y)
        {
            for (std::int32_t x = 1000; x < 1080; ++x)
            {
                game->set_cell(
                    grid,
                    TileAbs{x, y, 0},
                    soil);
            }
        }
    }

    Handle
    driver(Handle rover, std::int32_t driving)
    {
        Game &g = *game;
        const Grid &vg = *vessel_grid(g, rover);
        const TileAbs seat
            = to_parent(vg, TileAbs{0, 0, 0});
        const Handle h = g.spawn(
            num("species", "human"),
            on_grid(grid, TileAbs{seat.x - 1, seat.y, 0}),
            1,
            true);
        g.store.get<Sheet>(h)->skills.set_level(
            skill::driving,
            driving);
        begin_turn(g, h);
        Act board;
        board.verb = Verb::board;
        board.actor = g.store.id(h);
        board.target = g.store.id(rover);
        const Result r = submit(g, board);
        CHECK(!r.refused);
        return h;
    }

    void
    drive(
        Handle who,
        std::int32_t throttle,
        std::int32_t steer)
    {
        Game &g = *game;
        begin_turn(g, who);
        Act d;
        d.verb = Verb::drive;
        d.actor = g.store.id(who);
        d.param = throttle;
        d.param2 = steer;
        const Result r = submit(g, d);
        CHECK(!r.refused);
    }
};

void
parts_and_totals()
{
    Field f;
    Game &g = *f.game;
    const Handle rover = build_vehicle(
        g,
        num("vehicle", "rover"),
        f.grid,
        TileAbs{1020, 1040, 0},
        0);
    const Totals t = totals(g, rover);
    // Six frames 40 kg, six decks 20 kg, two seats 15 kg,
    // controls 5 kg, four wheels 20 kg, a motor 80 kg, a
    // battery 30 kg.
    CHECK_EQ(
        t.mass_kg,
        std::int64_t{240 + 120 + 30 + 5 + 80 + 80 + 30});
    CHECK_EQ(t.power_w, std::int64_t{120000});
    CHECK_EQ(t.max_velocity, 20);
    CHECK_EQ(t.movers, 4);
    CHECK_EQ(t.seats, 2);
    // Removing a wheel lowers the mass by its share; a
    // broken motor stops counting.
    const Grid &vg = *vessel_grid(g, rover);
    const auto parts
        = parts_at(g, vg.number(), TileAbs{0, 2, 0});
    g.store.destroy(parts.back());
    CHECK_EQ(totals(g, rover).mass_kg, t.mass_kg - 20);
    CHECK_EQ(totals(g, rover).movers, 3);
    for (const Handle p :
         parts_at(g, vg.number(), TileAbs{1, 1, 0}))
    {
        if (g.item_of(p)->part->role == PartRole::engine)
        {
            g.store.get<Resist>(p)->broken = true;
        }
    }
    CHECK_EQ(totals(g, rover).power_w, std::int64_t{0});
}

void
placing()
{
    // At every heading every vessel cell lands on its own
    // parent cell, and unplaced() undoes placed().
    for (std::uint8_t h = 0; h < 8; ++h)
    {
        std::set<std::pair<std::int32_t, std::int32_t>>
            seen;
        for (std::int32_t y = -6; y <= 6; ++y)
        {
            for (std::int32_t x = -6; x <= 6; ++x)
            {
                const Delta d = placed(x, y, h);
                CHECK(seen.insert({d.x, d.y}).second);
                const auto [bx, by] = unplaced(d, h);
                CHECK_EQ(bx, x);
                CHECK_EQ(by, y);
            }
        }
    }
    // The front is north at heading 0, north-east at 1.
    CHECK(placed(0, -1, 0) == (Delta{0, -1, 0}));
    CHECK(placed(0, -1, 1) == (Delta{1, -1, 0}));
    CHECK(placed(0, -1, 2) == (Delta{1, 0, 0}));
    CHECK(placed(0, -1, 4) == (Delta{0, 1, 0}));
}

void
turning_and_skids()
{
    Field f;
    Game &g = *f.game;
    const Handle rover = build_vehicle(
        g,
        num("vehicle", "rover"),
        f.grid,
        TileAbs{1040, 1070, 0},
        0);
    const Handle d = f.driver(rover, 2);
    CHECK(
        g.store.place(d).grid
        == vessel_grid(g, rover)->number());
    // Speed up: 120 kW over 585 kg, / 50, is 4 tiles a
    // turn per turn.
    f.drive(d, 1, 0);
    drive_turn(g, rover);
    CHECK_EQ(g.store.get<Vehicle>(rover)->velocity, 4);
    // One 45-degree step at a time within the limit, no
    // check. With no throttle it coasts, 1 slower a turn,
    // before it turns: 4 - 1 = 3, limit 2 - 3 / 5 = 2.
    g.store.get<Vehicle>(rover)->velocity = 4;
    f.drive(d, 0, 1);
    Motion m = drive_turn(g, rover);
    CHECK_EQ(m.turned, 1);
    CHECK(!m.checked);
    CHECK_EQ(vessel_grid(g, rover)->placement.facing, 1);
    CHECK_EQ(g.store.get<Vehicle>(rover)->velocity, 3);
    f.drive(d, 0, -1);
    drive_turn(g, rover);
    CHECK_EQ(vessel_grid(g, rover)->placement.facing, 0);
    // At speed the limit falls.
    g.store.get<Vehicle>(rover)->velocity = 10;
    CHECK_EQ(turn_limit(g, rover), 0);
    g.store.get<Vehicle>(rover)->velocity = 4;
    CHECK_EQ(turn_limit(g, rover), 2);
    // Never two steps past the limit without a check.
    f.drive(d, 0, 3);
    m = drive_turn(g, rover);
    CHECK(m.checked);

    // A hard turn at speed past the limit, by a poor
    // driver: a skid, the same from the same state every
    // time.
    auto skid_once = [&]()
    {
        Field ff;
        Game &gg = *ff.game;
        const Handle r = build_vehicle(
            gg,
            num("vehicle", "rover"),
            ff.grid,
            TileAbs{1040, 1070, 0},
            0);
        const Handle dd = ff.driver(r, 0);
        gg.store.get<Vehicle>(r)->velocity = 10;
        ff.drive(dd, 0, 3);
        const Motion mm = drive_turn(gg, r);
        return std::tuple{
            mm.skidded,
            mm.turned,
            mm.moved,
            vessel_grid(gg, r)->placement.position,
            vessel_grid(gg, r)->placement.facing,
            gg.store.get<Vehicle>(r)->velocity};
    };
    const auto first = skid_once();
    CHECK(std::get<0>(first));
    // Drag first (10 to 9), then a check it fails: it
    // spins 4 steps (3 tried and 1 more), slides 4 tiles
    // north on its old heading, and drops to 4.
    CHECK_EQ(std::get<1>(first), 4);
    CHECK_EQ(std::get<2>(first), 4);
    CHECK_EQ(static_cast<int>(std::get<4>(first)), 4);
    CHECK_EQ(std::get<5>(first), 4);
    CHECK_EQ(std::get<3>(first).y, 1066);
    for (int i = 0; i < 5; ++i)
    {
        CHECK(skid_once() == first);
    }
    // A snap-turn craft keeps its limit at every speed.
    Map space;
    Grid &sys = *space
                     .make_grid(
                         *cat->content().find(
                             "world",
                             "universe.colony:system"),
                         cat->content())
                     .value();
    Game sg(*cat, space, 5);
    const Handle cutter = build_vehicle(
        sg,
        num("vehicle", "cutter"),
        sys.number(),
        TileAbs{100, 100, 0},
        0);
    for (std::int32_t v = 0; v <= 40; v += 10)
    {
        sg.store.get<Vehicle>(cutter)->velocity = v;
        CHECK_EQ(turn_limit(sg, cutter), 2);
    }
}

void
crashes()
{
    Field f;
    Game &g = *f.game;
    // A concrete wall across the rover's path.
    const auto wall = num("terrain", "wall.concrete");
    for (std::int32_t x = 1030; x < 1050; ++x)
    {
        g.set_cell(f.grid, TileAbs{x, 1050, 0}, wall);
    }
    const Handle rover = build_vehicle(
        g,
        num("vehicle", "rover"),
        f.grid,
        TileAbs{1040, 1060, 0},
        0);
    const Handle d = f.driver(rover, 2);
    g.store.get<Vehicle>(rover)->velocity = 12;
    f.drive(d, 0, 0);
    const Motion m = drive_turn(g, rover);
    CHECK(m.crashed);
    CHECK_EQ(m.moved, 9);
    CHECK_EQ(g.store.get<Vehicle>(rover)->velocity, 0);
    CHECK_EQ(
        vessel_grid(g, rover)->placement.position.y,
        1051);
    // Both took bash by mass and velocity: 585 kg at 11
    // after drag is 64.
    bool logged = false;
    for (const Event &e : g.log)
    {
        if (e.kind == EventKind::crash)
        {
            logged = true;
            CHECK_EQ(e.amount, 585 * 11 / 100);
        }
    }
    CHECK(logged);
    CHECK(
        g.cell(f.grid, TileAbs{1040, 1050, 0}).state != 0);
    // The belted driver took nothing.
    CHECK_EQ(
        g.store.get<Pools>(d)->pdc.cur,
        g.store.get<Pools>(d)->pdc.max);
    // Leaving puts the rider on the planet, on one grid.
    begin_turn(g, d);
    Act leave;
    leave.verb = Verb::leave;
    leave.actor = g.store.id(d);
    CHECK(!submit(g, leave).refused);
    CHECK_EQ(g.store.place(d).grid, f.grid);
}

/// The test's ship in the star system, with its air.
struct Ship
{
    Map map;
    std::optional<Game> game;
    std::uint32_t system = 0;
    Handle cutter;
    std::uint32_t grid = 0;

    Ship()
    {
        Grid &sys = *map.make_grid(
                            *cat->content().find(
                                "world",
                                "universe.colony:system"),
                            cat->content())
                         .value();
        system = sys.number();
        game.emplace(*cat, map, 9);
        cutter = build_vehicle(
            *game,
            num("vehicle", "cutter"),
            system,
            TileAbs{100, 100, 0},
            0);
        grid = vessel_grid(*game, cutter)->number();
        compartments(*game, grid);
    }
};

void
air_and_breach()
{
    Ship s;
    Game &g = *s.game;
    // Two compartments split by the closed door.
    CHECK_EQ(
        g.vessels[s.grid].compartments.size(),
        std::size_t{2});
    for (const Compartment &c :
         g.vessels[s.grid].compartments)
    {
        CHECK_EQ(c.pressure, 1000);
        CHECK(c.breaches.empty());
    }
    // A hound in the fore compartment.
    const Handle dog = g.spawn(
        num("species", "hound"),
        on_grid(s.grid, TileAbs{2, 1, 0}),
        2);
    // Break the hull at (4, 1): its cell becomes a breach
    // and the fore compartment vents.
    while (g.cell(s.grid, TileAbs{4, 1, 0}).terrain
           == num("terrain", "wall.hull"))
    {
        hit_cell(
            g,
            s.grid,
            TileAbs{4, 1, 0},
            Hit{DamageType::ballistic,
                400,
                4,
                false,
                false},
            0);
    }
    CHECK(
        g.cell(s.grid, TileAbs{4, 1, 0}).terrain
        == num("terrain", "hull.breach"));
    bool breach = false;
    for (const Event &e : g.log)
    {
        breach = breach || e.kind == EventKind::breach;
    }
    CHECK(breach);
    // The decompression pulls the small hound out.
    for (int t = 0; t < 4; ++t)
    {
        air_turn(g, s.grid);
    }
    const Compartment *fore
        = compartment_at(g, s.grid, TileAbs{2, 1, 0});
    const Compartment *aft
        = compartment_at(g, s.grid, TileAbs{2, 3, 0});
    CHECK(fore && fore->pressure < 1000);
    CHECK(aft && aft->pressure == 1000);
    CHECK(g.local_space != 0);
    CHECK_EQ(g.store.place(dog).grid, g.local_space);
    for (int t = 0; t < 10; ++t)
    {
        air_turn(g, s.grid);
    }
    fore = compartment_at(g, s.grid, TileAbs{2, 1, 0});
    CHECK(fore && fore->pressure == 0);
    // A closed door kept the aft air.
    CHECK_EQ(
        compartment_at(g, s.grid, TileAbs{2, 3, 0})
            ->pressure,
        1000);
    // Opening the door joins them and the air evens out.
    g.set_cell(
        s.grid,
        TileAbs{2, 2, 0},
        num("terrain", "door.hull.open"));
    const Compartment *joined
        = compartment_at(g, s.grid, TileAbs{2, 1, 0});
    CHECK(
        joined
        == compartment_at(g, s.grid, TileAbs{2, 3, 0}));
    CHECK(joined->pressure > 0 && joined->pressure < 1000);
}

void
walk_out_and_back()
{
    // A creature walks out through the breach onto local
    // space and back in, on one grid before and after.
    Ship s;
    Game &g = *s.game;
    while (g.cell(s.grid, TileAbs{4, 1, 0}).terrain
           == num("terrain", "wall.hull"))
    {
        hit_cell(
            g,
            s.grid,
            TileAbs{4, 1, 0},
            Hit{DamageType::ballistic,
                400,
                4,
                false,
                false},
            0);
    }
    // Let it vent first, so the walk is the drone's own.
    for (int t = 0; t < 10; ++t)
    {
        air_turn(g, s.grid);
    }
    const Handle drone = g.spawn(
        num("species", "drone.maintenance"),
        on_grid(s.grid, TileAbs{3, 1, 0}),
        3);
    const WorldId id = g.store.id(drone);
    auto step = [&](std::int32_t h)
    {
        begin_turn(g, drone);
        g.store.get<ActorState>(drone)->points = 200;
        Act a;
        a.verb = Verb::move;
        a.actor = id;
        a.param = h;
        const Result r = submit(g, a);
        CHECK(!r.refused);
        if (r.refused)
        {
            std::println(
                std::cerr,
                "step {} refused: {}",
                h,
                name_of(r.reason));
        }
    };
    step(2);
    CHECK(g.store.place(drone).cell == (TileAbs{4, 1, 0}));
    CHECK_EQ(g.store.place(drone).grid, s.grid);
    step(2);
    CHECK(g.local_space != 0);
    CHECK_EQ(g.store.place(drone).grid, g.local_space);
    CHECK(g.store.find(id) == drone);
    // On local space it floats beside the hull; stepping
    // back west goes in through the breach.
    step(6);
    CHECK_EQ(g.store.place(drone).grid, s.grid);
    CHECK(g.store.place(drone).cell == (TileAbs{4, 1, 0}));
    // Exactly one place throughout.
    int places = 0;
    for (const Handle h :
         g.store.at(s.grid, TileAbs{4, 1, 0}))
    {
        places += h == drone ? 1 : 0;
    }
    CHECK_EQ(places, 1);
    // And it can't walk through intact hull.
    begin_turn(g, drone);
    Act a;
    a.verb = Verb::move;
    a.actor = id;
    a.param = 4;
    CHECK(can(g, a).reason == Reason::cant_walk_there);
}

void
shared_local_space()
{
    Map map;
    Grid &sys = *map.make_grid(
                        *cat->content().find(
                            "world",
                            "universe.colony:system"),
                        cat->content())
                     .value();
    Game g(*cat, map, 4);
    const Handle a = build_vehicle(
        g,
        num("vehicle", "cutter"),
        sys.number(),
        TileAbs{100, 100, 0},
        0);
    const Handle b = build_vehicle(
        g,
        num("vehicle", "cutter"),
        sys.number(),
        TileAbs{100, 100, 0},
        2);
    const Handle c = build_vehicle(
        g,
        num("vehicle", "cutter"),
        sys.number(),
        TileAbs{100, 100, 0},
        4);
    g.store.get<Vehicle>(b)->offset_mm = {500'000, 0, 0};
    g.store.get<Vehicle>(c)->offset_mm = {2'000'000, 0, 0};
    const std::uint32_t local = make_local_space(g, a);
    CHECK(local != 0);
    CHECK_EQ(vessel_grid(g, a)->placement.parent, local);
    CHECK_EQ(vessel_grid(g, b)->placement.parent, local);
    CHECK_EQ(vessel_grid(g, b)->placement.position.x, 500);
    CHECK_EQ(
        vessel_grid(g, c)->placement.parent,
        sys.number());
    fold_local_space(g);
    CHECK_EQ(
        vessel_grid(g, b)->placement.parent,
        sys.number());
    CHECK_EQ(
        g.store.get<Vehicle>(b)->offset_mm[0],
        std::int64_t{500'000});
}

void
space_coasting()
{
    Map map;
    Grid &sys = *map.make_grid(
                        *cat->content().find(
                            "world",
                            "universe.colony:system"),
                        cat->content())
                     .value();
    Game g(*cat, map, 4);
    const Handle a = build_vehicle(
        g,
        num("vehicle", "cutter"),
        sys.number(),
        TileAbs{100, 100, 0},
        0);
    make_local_space(g, a);
    g.store.get<Vehicle>(a)->velocity = 3;
    drive_turn(g, a);
    CHECK_EQ(g.store.get<Vehicle>(a)->velocity, 3);
    CHECK_EQ(vessel_grid(g, a)->placement.position.y, -3);
}

} // namespace

int
main()
{
    cat = &*colony("vessels_test").catalog;
    parts_and_totals();
    placing();
    turning_and_skids();
    crashes();
    air_and_breach();
    walk_out_and_back();
    shared_local_space();
    space_coasting();
    return checks_done("vessels_test");
}
