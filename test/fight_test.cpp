// Sprint 3's done-when (docs/plans/sqgame.md): a test
// campaign plays out, headless and turn by turn, a fight
// between two agents with data offers and one between an
// agent and a creature; tests check that each ends (a
// death, an incapacitation or a flight), every act was
// valid, every point of damage is accounted for, and each
// step can be explained from its trace. RAM is recorded.
#include <unistd.h>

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

/// Resident memory now, in KiB.
long
rss_kb()
{
    std::ifstream statm("/proc/self/statm");
    long pages = 0;
    long resident = 0;
    statm >> pages >> resident;
    return resident * (sysconf(_SC_PAGESIZE) / 1024);
}

struct Fighter
{
    Handle h;
    WorldId id = 0;
    std::int32_t hp = 0;
    std::int32_t pdc = 0;
    bool agent = false;
};

enum class Ending
{
    none,
    death,
    incapacitated,
    flight,
};

struct Outcome
{
    Ending how = Ending::none;
    std::int32_t turns = 0;
    std::int32_t acts = 0;
    std::int32_t refused = 0;
    std::int32_t fast = 0;
    std::int32_t slow = 0;
};

/// Play until one dies, can't act, or the two lose track
/// of each other for five turns; check each turn.
Outcome
play_out(
    Arena &a,
    std::array<Fighter, 2> f,
    std::string_view name)
{
    Game &g = *a.game;
    Outcome out;
    std::int32_t apart = 0;
    for (std::int32_t t = 0; t < 600; ++t)
    {
        const TurnReport r = play_turn(g);
        out.acts += r.acts;
        out.refused += r.refused;
        ++out.turns;
        // Each step can be explained from its trace: every
        // agent that acted this turn decided it, and the
        // trace's scores add up to its winner.
        for (const Fighter &x : f)
        {
            if (!x.agent || !g.store.alive(x.h))
            {
                continue;
            }
            const Mind *m = g.store.get<Mind>(x.h);
            if (m == nullptr)
            {
                continue;
            }
            for (const Trace &tr : m->traces)
            {
                if (tr.turn != g.turn - 1)
                {
                    continue;
                }
                tr.fast ? ++out.fast : ++out.slow;
                const auto offers = g.catalog.offers();
                for (const TraceLine &l : tr.lines)
                {
                    std::int32_t sum = offers[l.offer].base;
                    for (const auto &p : l.parts)
                    {
                        sum += p[2];
                    }
                    CHECK_EQ(sum, l.score);
                }
            }
        }
        bool done = false;
        for (const Fighter &x : f)
        {
            if (!g.is_living(x.h))
            {
                out.how = Ending::death;
                done = true;
            }
            else if (!g.can_act(x.h))
            {
                out.how = Ending::incapacitated;
                done = true;
            }
        }
        if (!done)
        {
            const bool lost
                = g.awareness(f[0].h, f[1].h)
                      < Game::Awareness::knows_where
                  && g.awareness(f[1].h, f[0].h)
                         < Game::Awareness::knows_where;
            apart = lost || g.distance(f[0].h, f[1].h) > 25
                        ? apart + 1
                        : 0;
            if (apart >= 5)
            {
                out.how = Ending::flight;
                done = true;
            }
        }
        if (done)
        {
            break;
        }
    }
    // Every act was valid: a mind or behaviour never
    // submitted one that can() refused.
    CHECK_EQ(out.refused, 0);
    for (const Event &e : g.log)
    {
        CHECK(e.kind != EventKind::refused);
    }
    // Every act in the log by an agent came from a
    // decision that turn.
    for (const Event &e : g.log)
    {
        if (e.kind != EventKind::act)
        {
            continue;
        }
        for (const Fighter &x : f)
        {
            if (x.agent && e.who == x.id)
            {
                const bool decided = std::ranges::any_of(
                    g.log,
                    [&](const Event &d)
                    {
                        return d.kind == EventKind::decided
                               && d.who == e.who
                               && d.turn == e.turn
                               && d.what == e.what;
                    });
                CHECK(decided);
            }
        }
    }
    // Every point of damage is accounted for.
    for (const Fighter &x : f)
    {
        const Ledger l = ledger(g, x.id);
        if (const Pools *p = g.store.get<Pools>(x.h))
        {
            CHECK_EQ(l.hp, std::int64_t{x.hp - p->hp.cur});
            CHECK_EQ(
                l.pdc,
                std::int64_t{x.pdc - p->pdc.cur});
        }
        else
        {
            // Dead: it lost exactly all its HP.
            CHECK_EQ(l.hp, std::int64_t{x.hp});
            CHECK(l.pdc <= x.pdc);
        }
    }
    std::int64_t hits = 0;
    for (const Event &e : g.log)
    {
        hits += e.kind == EventKind::hit ? 1 : 0;
    }
    constexpr std::array<std::string_view, 4> how{
        "none",
        "a death",
        "an incapacitation",
        "a flight"};
    std::println(
        "fight_test: {} ended in {} after {} turns: {} "
        "acts, {} hits, {} decisions slow and {} fast",
        name,
        how[static_cast<std::size_t>(out.how)],
        out.turns,
        out.acts,
        hits,
        out.slow,
        out.fast);
    CHECK(out.how != Ending::none);
    return out;
}

Fighter
fighter(Game &g, Handle h, bool agent)
{
    const Pools *p = g.store.get<Pools>(h);
    return Fighter{
        h,
        g.store.id(h),
        p->hp.max,
        p->pdc.max,
        agent};
}

void
agent_against_agent()
{
    for (std::uint64_t seed : {1ull, 2ull, 3ull})
    {
        Arena a(seed);
        Game &g = *a.game;
        const Handle x = a.agent(20, 20, 1);
        const Handle y = a.agent(27, 22, 2);
        a.give(x, "knife.combat");
        a.give(y, "pipe");
        a.give(y, "vest.kevlar", PlaceKind::worn);
        g.store.get<Sheet>(x)->skills.set_level(
            skill::melee,
            3);
        g.store.get<Sheet>(x)->skills.set_level(
            skill::melee,
            2,
            2);
        g.store.get<Sheet>(y)->skills.set_level(
            skill::melee,
            2);
        g.store.get<Sheet>(y)->skills.set_level(
            skill::dodge,
            1);
        a.trait(x, Trait::bravery, 60);
        a.trait(y, Trait::bravery, 20);
        g.store.get<ActorState>(y)->stance = Reaction::roll;
        play_out(
            a,
            {fighter(g, x, true), fighter(g, y, true)},
            std::format(
                "agent against agent (seed {})",
                seed));
    }
}

void
agent_against_creature()
{
    for (std::uint64_t seed : {4ull, 5ull, 6ull})
    {
        Arena a(seed);
        Game &g = *a.game;
        const Handle x = a.agent(20, 20, 1);
        const Handle dog = a.creature(30, 24, 2, "hound");
        a.give(x, "knife.combat");
        g.store.get<Sheet>(x)->skills.set_level(
            skill::melee,
            2);
        a.trait(x, Trait::bravery, 50);
        play_out(
            a,
            {fighter(g, x, true), fighter(g, dog, false)},
            std::format(
                "agent against creature (seed {})",
                seed));
    }
}

void
gunfight()
{
    // A ranged agent against a melee one: the shooter fires
    // from range, the other closes or flees.
    Arena a(8);
    Game &g = *a.game;
    const Handle x = a.agent(10, 10, 1);
    const Handle y = a.agent(24, 12, 2);
    const Handle gun = a.give(x, "pistol.9mm");
    g.store.get<Item>(gun)->ammo = num("item", "ammo.9mm");
    g.store.get<Item>(gun)->charges = 15;
    a.give(x, "ammo.9mm", PlaceKind::carried, 30);
    a.give(y, "pipe");
    g.store.get<Sheet>(x)->skills.set_level(
        skill::marksmanship,
        3);
    a.trait(x, Trait::bravery, 40);
    a.trait(y, Trait::bravery, 90);
    play_out(
        a,
        {fighter(g, x, true), fighter(g, y, true)},
        "a gunfight");
    std::int64_t shots = 0;
    for (const Event &e : g.log)
    {
        shots += e.kind == EventKind::attack
                         && e.note == "shot"
                     ? 1
                     : 0;
    }
    CHECK(shots > 0);
}

void
memory()
{
    // RAM, as Sprint 2 recorded it: a bubble's worth of
    // beings and things.
    const long before = rss_kb();
    Arena a(9, 144);
    Game &g = *a.game;
    std::vector<Handle> agents;
    std::vector<Handle> creatures;
    for (int i = 0; i < 100; ++i)
    {
        agents.push_back(a.agent(
            2 + (i % 20) * 7,
            2 + (i / 20) * 7,
            static_cast<std::uint16_t>(1 + i % 3)));
        g.store.get<Mind>(agents.back())->tier
            = i % 4 == 0 ? Tier::named : Tier::background;
        a.give(
            agents.back(),
            i % 2 ? "knife.combat" : "pipe");
        a.give(
            agents.back(),
            "bag.small",
            PlaceKind::carried);
    }
    for (int i = 0; i < 100; ++i)
    {
        creatures.push_back(a.creature(
            5 + (i % 20) * 7,
            60 + (i / 20) * 7,
            4,
            "hound"));
    }
    for (int i = 0; i < 1000; ++i)
    {
        g.spawn_item(
            num("item", i % 2 ? "brick" : "rod"),
            on_grid(
                a.grid,
                TileAbs{(i * 7) % 140, 100 + i % 40, 0}));
    }
    const std::size_t built = g.store.bytes();
    // Ten turns of everyone thinking and acting.
    const auto t0 = std::chrono::steady_clock::now();
    for (int t = 0; t < 10; ++t)
    {
        play_turn(g);
    }
    const auto t1 = std::chrono::steady_clock::now();
    std::size_t agent_bytes = 0;
    std::size_t named_core = 0;
    std::size_t background_core = 0;
    std::size_t seen_max = 0;
    std::size_t traces_max = 0;
    for (const Handle h : agents)
    {
        if (!g.store.alive(h)
            || g.store.get<Mind>(h) == nullptr)
        {
            continue;
        }
        const EntityBytes b = g.store.bytes_of(h);
        agent_bytes += b.components + b.heap;
        const Mind &m = *g.store.get<Mind>(h);
        // The Mind itself: traits, state, goals. What it
        // saw stands in for Sprint 9's memories, and the
        // traces are a debugging record; the budget leaves
        // both out (note 21: "without memories and ties").
        const std::size_t core
            = sizeof(Mind) + m.traits.capacity() * 2
              + m.goals.capacity() * sizeof(Goal);
        std::size_t traces = 0;
        for (const Trace &tr : m.traces)
        {
            traces += sizeof(Trace)
                      + tr.lines.capacity()
                            * sizeof(TraceLine);
            for (const TraceLine &l : tr.lines)
            {
                traces += l.parts.capacity()
                          * sizeof(l.parts[0]);
            }
        }
        seen_max = std::max(
            seen_max,
            m.seen.capacity() * sizeof(Seen));
        traces_max = std::max(traces_max, traces);
        std::size_t &slot = m.tier == Tier::named
                                ? named_core
                                : background_core;
        slot = std::max(slot, core);
    }
    std::size_t creature_max = 0;
    for (const Handle h : creatures)
    {
        if (g.store.alive(h))
        {
            const EntityBytes b = g.store.bytes_of(h);
            creature_max = std::max(
                creature_max,
                b.components + b.heap);
        }
    }
    const auto ms = std::chrono::duration_cast<
                        std::chrono::microseconds>(t1 - t0)
                        .count();
    std::println(
        "fight_test: 100 agents, 100 creatures and 1,000 "
        "objects: the store's tables {} KiB; "
        "resident memory grew {} KiB with the 144 by 144 "
        "floor",
        built / 1024,
        rss_kb() - before);
    // With tracing off, the traces cost nothing.
    g.tracing = false;
    for (const Handle h : agents)
    {
        if (Mind *m = g.store.get<Mind>(h))
        {
            m->traces.clear();
            m->traces.shrink_to_fit();
        }
    }
    play_turn(g);
    for (const Handle h : agents)
    {
        if (const Mind *m = g.store.get<Mind>(h))
        {
            CHECK(m->traces.empty());
        }
    }
    std::println(
        "fight_test: largest Mind: named {} bytes, "
        "background {} bytes; what one saw, up to {} "
        "bytes; "
        "its last 8 traces, up to {} bytes; largest "
        "creature {} bytes; agents in all {} KiB",
        named_core,
        background_core,
        seen_max,
        traces_max,
        creature_max,
        agent_bytes / 1024);
    std::println(
        "fight_test: a turn of all 200 beings took {} us "
        "on average",
        ms / 10);
    CHECK(named_core < 8 * 1024);
    CHECK(background_core < 1024);
    CHECK(creature_max < 2 * 1024);
}

} // namespace

int
main()
{
    arena_catalog = &*colony("fight_test").catalog;
    agent_against_agent();
    agent_against_creature();
    gunfight();
    memory();
    return checks_done("fight_test");
}
