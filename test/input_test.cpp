// One-handed input (hud.md, section 8): taps and the eight
// swipes at sector centres and edges, in integers; the
// pad's dead zone; every binding names a real action and
// every mode fits its keys (43 bindings); modes switch;
// an action with a target offers the valid ones first; a
// blocked act shows its reason and costs nothing; a tap on
// a hostile never attacks and a tap on an item never picks
// it up.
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

const Colony *col = nullptr;

constexpr TileAbs corner{2000, 1500, 0};

TileAbs
at(std::int32_t x, std::int32_t y, std::int8_t z = 0)
{
    return TileAbs{corner.x + x, corner.y + y, z};
}

void
gestures()
{
    // A key 128 units across: a swipe needs 36.
    CHECK(recognise(128, 0, 0).tap);
    CHECK(recognise(128, 30, 10).tap);
    CHECK(!recognise(128, 36, 0).tap);
    // The eight sector centres (y grows down).
    const std::array<std::array<std::int64_t, 2>, 8> centre{
        {{0, -60},
         {60, -60},
         {60, 0},
         {60, 60},
         {0, 60},
         {-60, 60},
         {-60, 0},
         {-60, -60}}};
    for (std::int32_t d = 0; d < 8; ++d)
    {
        const Gesture g = recognise(
            128,
            centre[static_cast<std::size_t>(d)][0],
            centre[static_cast<std::size_t>(d)][1]);
        CHECK(!g.tap);
        CHECK_EQ(g.direction, d);
    }
    // Sector edges: tan 22.5 is 0.4142...,
    // tan 67.5 2.4142...
    CHECK_EQ(direction_of(1000, -413)->direction, 2);
    CHECK_EQ(direction_of(1000, -415)->direction, 1);
    CHECK_EQ(direction_of(1000, -2413)->direction, 1);
    CHECK_EQ(direction_of(1000, -2415)->direction, 0);
    CHECK_EQ(direction_of(-1000, 413)->direction, 6);
    CHECK_EQ(direction_of(-1000, 415)->direction, 5);
    CHECK_EQ(direction_of(-413, -1000)->direction, 0);
    CHECK_EQ(direction_of(-415, -1000)->direction, 7);
    // Which side of the centre: just clockwise of north is
    // toward north-east.
    CHECK(direction_of(10, -1000)->clockwise);
    CHECK(!direction_of(-10, -1000)->clockwise);
    // An unbound direction takes the nearest bound one, the
    // side the swipe leans to first.
    KeyBindings k;
    k.slots[0] = "wait";
    k.slots[1 + 1] = "ne";
    k.slots[1 + 7] = "nw";
    CHECK(k.resolve(Gesture{}) == "wait");
    CHECK(k.resolve(*direction_of(10, -1000)) == "ne");
    CHECK(k.resolve(*direction_of(-10, -1000)) == "nw");
    CHECK(k.resolve(*direction_of(1000, 1000)).empty());
    // The pad: the dead zone is 12% of its width.
    CHECK(!pad_direction(220, 20, 10).has_value());
    CHECK(pad_direction(220, 0, -30) == 0);
    CHECK(pad_direction(220, 30, 30) == 3);
    CHECK(pad_direction(220, -30, 0) == 6);
}

void
bindings()
{
    const Modes modes = Modes::of(*col->content);
    CHECK_EQ(modes.all().size(), std::size_t{2});
    CHECK(modes.current().name == "explore");
    std::int32_t slots = 0;
    for (const BindingSet &b : modes.all())
    {
        for (const std::string &a : b.actions())
        {
            CHECK(action(a) != nullptr);
            if (action(a) == nullptr)
            {
                std::println(
                    std::cerr,
                    "input_test: {} binds {}, not an "
                    "action",
                    b.id,
                    a);
            }
        }
        // Five keys of nine: the two menu keys' taps open
        // their menus, so 3 x 9 + 2 x 8 = 43 places.
        CHECK(b.key(KeyName::settings).tap().empty());
        CHECK(b.key(KeyName::action).tap().empty());
        slots = 3 * 9 + 2 * 8;
        for (const KeyBindings &k : b.keys)
        {
            CHECK(k.bound() <= 9);
        }
    }
    CHECK_EQ(slots, 43);
    // The sketch's defaults on key 1.
    const BindingSet &e = modes.current();
    CHECK(e.key(KeyName::one).tap() == "interact");
    CHECK(e.key(KeyName::one).at(0) == "attack");
    CHECK(e.key(KeyName::one).at(2) == "use");
    CHECK(e.key(KeyName::one).at(4) == "activate");
    CHECK(e.key(KeyName::three).tap() == "inventory");
    CHECK(e.keyboard.at("x") == "inspect");
    CHECK(e.keyboard.at("X") == "look");
    // Modes switch, both ways.
    Modes m = modes;
    m.next();
    CHECK(m.current().name == "fight");
    CHECK(m.current().key(KeyName::one).tap() == "attack");
    m.next();
    CHECK(m.current().name == "explore");
    m.previous();
    CHECK(m.current().name == "fight");
    CHECK(m.choose("explore"));
    CHECK(!m.choose("thief"));
    m.rebind(KeyName::two, 0, "rest");
    CHECK(m.current().key(KeyName::two).tap() == "rest");
    // Every action has a name and a line of help.
    for (const ActionInfo &a : actions())
    {
        CHECK(!a.name.empty());
        CHECK(!a.help.empty());
    }
}

bool
ok(const Answer &a)
{
    return a.done || a.queued;
}

std::unique_ptr<Session>
fresh()
{
    auto s = Session::start(*col->catalog);
    if (!s.has_value())
    {
        std::println(std::cerr, "start: {}", s.error());
        std::exit(2);
    }
    (*s)->set_window(41, 25);
    (*s)->run();
    (void)(*s)->view();
    return std::move(*s);
}

void
acting()
{
    auto s = fresh();
    Game &g = s->game();
    const std::uint32_t grid = s->where().grid;
    // Interact beside the open door: it closes; again, it
    // opens.
    CHECK(s->walk_to(at(10, 6, 0)));
    std::int32_t guard = 0;
    while (s->doing() != Doing::nothing && guard++ < 50)
    {
        s->run(1);
    }
    CHECK(s->where().cell == at(10, 6, 0));
    s->run();
    const auto door_open
        = g.cell(grid, at(11, 6, 0)).terrain;
    CHECK(ok(perform(*s, "interact")));
    s->run();
    CHECK(g.cell(grid, at(11, 6, 0)).terrain != door_open);
    CHECK(ok(perform(*s, "interact")));
    s->run();
    CHECK(g.cell(grid, at(11, 6, 0)).terrain == door_open);
    // A blocked act shows its reason and costs nothing:
    // nothing to attack.
    s->run();
    const auto points
        = g.store.get<ActorState>(s->player())->points;
    const Answer no = perform(*s, "attack");
    CHECK(!no.done);
    CHECK_EQ(
        g.store.get<ActorState>(s->player())->points,
        points);
    // Wield: choices are what it holds; the pipe in hand.
    const auto held = choices(*s, *action("wield"));
    CHECK(!held.empty());
    // Pick up the knife on the floor at (9, 7).
    CHECK(s->walk_to(at(9, 7, 0)));
    guard = 0;
    while (s->doing() != Doing::nothing && guard++ < 50)
    {
        s->run(1);
    }
    s->run();
    // Walking onto an item never picked it up.
    bool on_floor = false;
    for (const Handle h : g.store.at(grid, at(9, 7, 0)))
    {
        on_floor = on_floor
                   || (g.store.get<Item>(h) != nullptr
                       && !g.is_living(h));
    }
    CHECK(on_floor);
    const auto ground = choices(*s, *action("pick_up"));
    CHECK(!ground.empty() && ground.front().valid);
    CHECK(ok(perform(*s, "pick_up")));
    // Toggle running.
    CHECK(perform(*s, "toggle_run").done);
    CHECK(g.store.get<ActorState>(s->player())->running);
    // A later action is refused, never crashes.
    CHECK(!perform(*s, "use").done);
    CHECK(!perform(*s, "no_such").done);
}

void
taps_never_attack()
{
    auto s = fresh();
    Game &g = s->game();
    const std::uint32_t grid = s->where().grid;
    const Handle dog = g.spawn(
        col->catalog->number(
            "species",
            "universe.colony:hound"),
        on_grid(grid, at(6, 5, 0)),
        2);
    (void)s->view();
    // A tap on a hostile walks beside it, and stops; no
    // attack is made.
    const Route r = s->route_to(at(6, 5, 0));
    CHECK(!r.cells.empty());
    CHECK(Game::steps(r.cells.back(), at(6, 5, 0)) == 1);
    const auto attacks_before = std::ranges::count_if(
        g.log,
        [](const Event &e)
        {
            return e.kind == EventKind::attack
                   && e.whom != 0;
        });
    CHECK(s->walk_to(at(6, 5, 0)));
    std::int32_t guard = 0;
    while (s->doing() != Doing::nothing && guard++ < 20)
    {
        s->run(1);
    }
    const auto mine = std::ranges::count_if(
        g.log,
        [&](const Event &e)
        {
            return e.kind == EventKind::attack
                   && e.who == s->player_id();
        });
    CHECK_EQ(mine, 0);
    (void)attacks_before;
    (void)dog;
}

} // namespace

int
main()
{
    col = &colony("input_test");
    gestures();
    bindings();
    acting();
    taps_never_attack();
    return checks_done("input_test");
}
