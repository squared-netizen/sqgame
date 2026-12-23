// Minds (behaviour.md, section 8): bands, budgets,
// determinism, traces, hidden enemies, orders, bravery,
// a universe's own trait, creatures fleeing, and never a
// mind for the player character.
#include "check.hpp"

import std;
import sq.drive;
import sqgame;

#include "fixtures.hpp"
// After fixtures.hpp, which they use.
#include "arena.hpp"
#include "colony.hpp"

namespace
{

using namespace sqgame;
using namespace fixtures;

/// The trace's scores add up: base plus each part.
bool
adds_up(const Game &g, const Trace &t)
{
    const auto offers = g.catalog.offers();
    for (const TraceLine &l : t.lines)
    {
        if (l.offer >= offers.size())
        {
            return false;
        }
        std::int32_t sum = offers[l.offer].base;
        for (const auto &p : l.parts)
        {
            sum += p[2];
        }
        if (sum != l.score)
        {
            return false;
        }
    }
    return true;
}

std::string_view
offer_name(const Game &g, std::int32_t i)
{
    return i >= 0
               ? std::string_view(
                     g.catalog
                         .offers()[static_cast<std::size_t>(
                             i)]
                         .id)
               : std::string_view("order");
}

void
bands_and_orders()
{
    {
        // An order and a hostile in reach: it attacks
        // (emergency beats order).
        Arena a;
        Game &g = *a.game;
        const Handle leader = a.agent(5, 5, 1);
        const Handle mate = a.agent(10, 10, 1);
        const Handle foe = a.agent(11, 10, 2);
        g.store.get<ActorState>(mate)->leader
            = g.store.id(leader);
        begin_turn(g, leader);
        Act order;
        order.verb = Verb::order;
        order.actor = g.store.id(leader);
        order.target = g.store.id(mate);
        order.param = static_cast<std::int32_t>(Verb::move);
        order.other = g.store.id(leader);
        CHECK(!submit(g, order).refused);
        begin_turn(g, mate);
        const Choice c = think(g, mate);
        CHECK(c.act.has_value());
        CHECK(c.act && c.act->verb == Verb::attack);
        CHECK(c.act && c.act->target == g.store.id(foe));
    }
    {
        // An order and no hostile: it obeys.
        Arena a;
        Game &g = *a.game;
        const Handle leader = a.agent(5, 5, 1);
        const Handle mate = a.agent(10, 10, 1);
        g.store.get<ActorState>(mate)->leader
            = g.store.id(leader);
        begin_turn(g, leader);
        Act order;
        order.verb = Verb::order;
        order.actor = g.store.id(leader);
        order.target = g.store.id(mate);
        order.param = static_cast<std::int32_t>(Verb::move);
        order.other = g.store.id(leader);
        CHECK(!submit(g, order).refused);
        begin_turn(g, mate);
        const Choice c = think(g, mate);
        CHECK(c.act && c.act->verb == Verb::move);
        CHECK_EQ(c.offer, -1);
        CHECK(
            g.store.get<Mind>(mate)->traces.back().band
            == OfferBand::order);
    }
}

void
deterministic_and_traced()
{
    auto once = [](std::uint64_t seed)
    {
        Arena a(seed);
        Game &g = *a.game;
        const Handle x = a.agent(5, 5, 1);
        const Handle y = a.agent(9, 6, 2);
        a.give(x, "knife.combat");
        a.give(y, "pipe");
        a.trait(x, Trait::bravery, 40);
        begin_turn(g, x);
        const Choice c = think(g, x);
        const Trace &t
            = g.store.get<Mind>(x)->traces.back();
        CHECK(adds_up(g, t));
        std::int32_t winners = 0;
        for (const TraceLine &l : t.lines)
        {
            winners += l.won ? 1 : 0;
        }
        CHECK(winners >= 1);
        return std::tuple{
            c.offer,
            c.act ? c.act->param : -1,
            c.act ? static_cast<int>(c.act->verb) : -1};
    };
    const auto first = once(1);
    for (std::uint64_t s = 1; s < 10; ++s)
    {
        // Seeds change nothing here: no chance in the
        // choice.
        CHECK(once(s) == first);
    }
}

void
hidden_enemy()
{
    // An agent that hasn't seen or heard a hidden enemy
    // doesn't target it.
    Arena a;
    Game &g = *a.game;
    const auto wall = num("terrain", "wall.concrete");
    for (std::int32_t y = 0; y < 64; ++y)
    {
        g.set_cell(a.grid, TileAbs{30, y, 0}, wall);
    }
    const Handle x = a.agent(5, 5, 1);
    const Handle y = a.agent(62, 5, 2);
    static_cast<void>(y);
    begin_turn(g, x);
    const Choice c = think(g, x);
    for (const TraceLine &l :
         g.store.get<Mind>(x)->traces.back().lines)
    {
        CHECK(l.target != g.store.id(y));
    }
    CHECK(!c.act || c.act->target != g.store.id(y));
}

void
budgets()
{
    // A crowd: no agent passes its tier's budget.
    Arena a;
    Game &g = *a.game;
    std::vector<Handle> all;
    for (int i = 0; i < 12; ++i)
    {
        all.push_back(a.agent(
            10 + i * 3,
            10,
            static_cast<std::uint16_t>(1 + i % 2)));
        g.store.get<Mind>(all.back())->tier
            = i % 3 == 0 ? Tier::background : Tier::named;
    }
    for (int t = 0; t < 20; ++t)
    {
        play_turn(g);
        for (const Handle h : all)
        {
            if (const Mind *m = g.store.get<Mind>(h))
            {
                for (const Trace &tr : m->traces)
                {
                    CHECK(
                        tr.steps
                        <= thinking_budget(m->tier));
                }
            }
        }
    }
    // Slow thinking spent Focus.
    std::int32_t spent = 0;
    for (const Handle h : all)
    {
        if (const Pools *p = g.store.get<Pools>(h))
        {
            spent += p->focus.max - p->focus.cur;
        }
    }
    CHECK(spent > 0);
}

void
never_the_player()
{
    Arena a;
    Game &g = *a.game;
    const Handle pc = a.agent(5, 5, 1);
    g.store.get<ActorState>(pc)->controller
        = Controller::player;
    a.agent(8, 8, 2);
    a.creature(20, 20, 3, "hound");
    std::int32_t asked = 0;
    for (int t = 0; t < 50; ++t)
    {
        play_turn(
            g,
            [&](Game &, Handle h) -> std::optional<Act>
            {
                CHECK(h == pc);
                ++asked;
                return std::nullopt;
            });
        CHECK(think(g, pc).act == std::nullopt);
    }
    for (const Event &e : g.log)
    {
        if (e.kind == EventKind::decided)
        {
            CHECK(e.who != g.store.id(pc));
        }
        if (e.kind == EventKind::act)
        {
            CHECK(e.who != g.store.id(pc));
        }
    }
    CHECK(asked > 0);
}

/// Of `starts`, how many times the agent chose to flee in
/// the first ten turns of facing a stronger foe.
std::int32_t
flights(std::int32_t bravery, std::int32_t starts)
{
    std::int32_t fled = 0;
    for (std::int32_t s = 0; s < starts; ++s)
    {
        Arena a(static_cast<std::uint64_t>(100 + s));
        Game &g = *a.game;
        const Handle x = a.agent(10, 10, 1);
        const Handle y = a.agent(16 + s % 5, 10 + s % 7, 2);
        a.give(x, "knife.combat");
        a.give(y, "pipe");
        g.store.get<Sheet>(y)->skills.set_level(
            skill::melee,
            2 + s % 3);
        a.trait(x, Trait::bravery, bravery);
        a.trait(y, Trait::bravery, 0);
        bool ran = false;
        for (int t = 0; t < 10 && g.is_living(x); ++t)
        {
            play_turn(g);
            for (const Event &e : g.log)
            {
                if (e.kind == EventKind::decided
                    && e.who == g.store.id(x) && e.part >= 0
                    && offer_name(g, e.part).ends_with(
                        "flee_hostile"))
                {
                    ran = true;
                }
            }
        }
        fled += ran ? 1 : 0;
    }
    return fled;
}

void
bravery()
{
    // Over many seeded starts, brave agents stay and fight
    // measurably more often than cowards, who flee (a
    // statistical test, not a replay).
    const std::int32_t brave = flights(80, 30);
    const std::int32_t coward = flights(-80, 30);
    std::println(
        "minds_test: of 30 starts, bravery 80 fled {}, "
        "bravery -80 fled {}",
        brave,
        coward);
    CHECK(coward > brave + 10);
}

void
creature_flees()
{
    // A creature with flee_below 250 flees once its HP
    // drops under a quarter.
    Arena a;
    Game &g = *a.game;
    const Handle dog = a.creature(10, 10, 2, "hound");
    const Handle man = a.agent(11, 10, 1);
    Pools &p = *g.store.get<Pools>(dog);
    hit_being(
        g,
        dog,
        1,
        Hit{DamageType::cut,
            p.hp.max - p.hp.max / 5,
            0,
            true,
            false},
        HitTier::hit,
        g.store.id(man));
    begin_turn(g, dog);
    const auto act = simple_think(g, dog);
    CHECK(act.has_value());
    CHECK(act && act->verb == Verb::move);
    if (act)
    {
        const TileAbs here = g.store.place(dog).cell;
        const TileAbs to
            = here
              + headings[static_cast<std::size_t>(
                  act->param)];
        CHECK(
            Game::steps(to, g.store.place(man).cell)
            > Game::steps(here, g.store.place(man).cell));
    }
    CHECK_EQ(
        g.store.get<SimpleMind>(dog)->fleeing,
        g.store.id(man));
}

void
universe_trait()
{
    // A universe that adds a trait and a consideration on
    // an offer changes choices with no engine change.
    Colony &c = colony("minds_test");
    const auto path = pack_files(
        "addon.zeal",
        {{"SQ-INF/manifest.json",
          manifest(
              "addon",
              "addon.zeal",
              "1.0.0",
              R"({"id": "universe.colony", "version": ">=1.0.0"})")},
         {"tree/data/offer/zeal.json",
          R"([{"kind": "offer", "id": "preach", "source": "idle", "act": "wait",
               "target": "none", "band": "idle", "domain": "rest", "base": 0,
               "considerations": [{"signal": "zeal",
                 "curve": [[0, 0], [100, 1000]], "weight": 1000}]}])"}});
    auto addon = Cartridge::open(path).value();
    std::vector<const Cartridge *> set{
        &*c.universe,
        &addon};
    const Content content = sqgame::load(set).value();
    const Catalog cat2 = Catalog::of(content).value();
    auto choose = [&](std::int16_t zeal)
    {
        Map map;
        Grid &grid = *map.make_grid(
                             *content.find(
                                 "world",
                                 "universe.colony:station"),
                             content)
                          .value();
        Game g(cat2, map, 3);
        const auto floor = content.number(
            "terrain",
            "universe.colony:floor.concrete");
        for (std::int32_t y = 0; y < 16; ++y)
        {
            for (std::int32_t x = 0; x < 16; ++x)
            {
                g.set_cell(
                    grid.number(),
                    TileAbs{x, y, 0},
                    floor);
            }
        }
        const Handle h = g.spawn(
            content.number(
                "species",
                "universe.colony:human"),
            on_grid(grid.number(), TileAbs{8, 8, 0}),
            1,
            true);
        Mind &m = *g.store.get<Mind>(h);
        // zeal is the sixth trait: the engine's five, then
        // the universe's.
        CHECK_EQ(m.traits.size(), std::size_t{6});
        m.traits[5] = zeal;
        begin_turn(g, h);
        const Choice ch = think(g, h);
        return ch.offer >= 0
                   ? cat2.offers()[static_cast<std::size_t>(
                                       ch.offer)]
                         .id
                   : std::string("none");
    };
    const std::string calm = choose(0);
    const std::string zealous = choose(100);
    CHECK(calm != "addon.zeal:preach");
    CHECK_EQ(zealous, "addon.zeal:preach");
}

} // namespace

int
main()
{
    arena_catalog = &*colony("minds_test").catalog;
    bands_and_orders();
    deterministic_and_traced();
    hidden_enemy();
    budgets();
    never_the_player();
    bravery();
    creature_flees();
    universe_trait();
    return checks_done("minds_test");
}
