// Damage and resolution (damage.md and resolution.md,
// section 9 and 10): penetration, armour, pools, marks,
// bleeding, melee and ranged attacks with no dice.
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

struct Arena
{
    Map map;
    std::optional<Game> game;
    std::uint32_t grid = 0;

    explicit Arena(std::uint64_t seed = 7)
    {
        Grid &g = *map.make_grid(
                          *cat->content().find(
                              "world",
                              "universe.colony:station"),
                          cat->content())
                       .value();
        grid = g.number();
        game.emplace(*cat, map, seed);
        const auto floor = num("terrain", "floor.concrete");
        for (std::int32_t y = 0; y < 64; ++y)
        {
            for (std::int32_t x = 0; x < 64; ++x)
            {
                game->set_cell(
                    grid,
                    TileAbs{x, y, 0},
                    floor);
            }
        }
    }

    Handle
    human(
        std::int32_t x,
        std::int32_t y,
        std::uint16_t faction)
    {
        const Handle h = game->spawn(
            num("species", "human"),
            on_grid(grid, TileAbs{x, y, 0}),
            faction,
            true);
        ready(h);
        return h;
    }

    void
    ready(Handle h)
    {
        game->store.get<ActorState>(h)->points = 100;
    }
};

void
penetration()
{
    // Note 10's table cases.
    CHECK_EQ(penetrate(100, 1, 2).taken, 10);
    CHECK_EQ(penetrate(100, 1, 3).taken, 1);
    CHECK_EQ(penetrate(50, 1, 3).taken, 0);
    const Split half = penetrate(40, 3, 2);
    CHECK_EQ(half.taken, 20);
    CHECK_EQ(half.carry, 20);
    const Split cap = penetrate(100, 5, 1);
    CHECK_EQ(cap.effective, -3);
    CHECK_EQ(cap.taken, 1);
    CHECK_EQ(cap.carry, 99);
    CHECK_EQ(cap.carry_pv, 1);
    // A fist (PV 0) never dents steel (DR 2).
    CHECK_EQ(penetrate(4, 0, 2).taken, 0);
    // Pass-through never makes or loses damage.
    for (std::int32_t pv = 0; pv <= 10; ++pv)
    {
        for (std::int32_t amount = 0; amount <= 300;
             amount += 7)
        {
            const Split s = penetrate(amount, pv, 1);
            if (s.effective <= 0)
            {
                CHECK_EQ(s.taken + s.carry, amount);
            }
        }
    }
}

void
objects_and_cells()
{
    Arena a;
    Game &g = *a.game;
    // A sensitive lens breaks on a 1-point pass-through.
    const Handle lens = g.spawn_item(
        num("item", "glass.sensor"),
        on_grid(a.grid, TileAbs{1, 1, 0}));
    hit_object(
        g,
        lens,
        Hit{DamageType::stab, 2, 2, false, false},
        0);
    CHECK(g.store.get<Resist>(lens)->broken);
    const Handle plate = g.spawn_item(
        num("item", "plate.steel"),
        on_grid(a.grid, TileAbs{2, 1, 0}));
    const std::int32_t full
        = g.store.get<Resist>(plate)->sdc.cur;
    hit_object(
        g,
        plate,
        Hit{DamageType::bash, 4, 0, false, false},
        0);
    CHECK_EQ(g.store.get<Resist>(plate)->sdc.cur, full);

    // A brick wall breaks after the hits its SDC predicts;
    // a thicker one takes three times as many.
    const auto thin = num("terrain", "wall.brick");
    const auto thick = num("terrain", "wall.brick.thick");
    g.set_cell(a.grid, TileAbs{10, 10, 0}, thin);
    g.set_cell(a.grid, TileAbs{11, 10, 0}, thick);
    // DR 1 bash: a 100 bash hit does 10.
    auto hits_to_break = [&](TileAbs t, std::uint32_t was)
    {
        int n = 0;
        while (g.cell(a.grid, t).terrain == was && n < 1000)
        {
            hit_cell(
                g,
                a.grid,
                t,
                Hit{DamageType::bash, 100, 0, false, false},
                0);
            ++n;
        }
        return n;
    };
    CHECK_EQ(hits_to_break(TileAbs{10, 10, 0}, thin), 15);
    CHECK_EQ(hits_to_break(TileAbs{11, 10, 0}, thick), 45);
    CHECK(
        g.cell(a.grid, TileAbs{10, 10, 0}).terrain
        == num("terrain", "rubble.concrete"));
}

void
pools_and_marks()
{
    Arena a;
    Game &g = *a.game;
    const Handle m = a.human(5, 5, 1);
    Pools &p = *g.store.get<Pools>(m);
    CHECK_EQ(p.hp.max, 22);
    CHECK_EQ(p.pdc.max, 44);
    // PDC empties before HP.
    hit_being(
        g,
        m,
        0,
        Hit{DamageType::bash, 10, 0, false, false},
        HitTier::hit,
        0);
    CHECK_EQ(p.pdc.cur, 34);
    CHECK_EQ(p.hp.cur, 22);
    // A ballistic hit reaches HP with PDC full; every HP
    // hit adds one Injured condition.
    hit_being(
        g,
        m,
        0,
        Hit{DamageType::ballistic, 3, 0, true, false},
        HitTier::hit,
        0);
    CHECK_EQ(p.hp.cur, 19);
    CHECK_EQ(p.pdc.cur, 34);
    CHECK_EQ(
        g.store.get<Conditions>(m)->stacks(
            Condition::injured),
        1);
    CHECK_EQ(
        g.store.get<Conditions>(m)->stacks(
            Condition::bleeding),
        1);
    hit_being(
        g,
        m,
        2,
        Hit{DamageType::bash, 2, 0, true, false},
        HitTier::hit,
        0);
    CHECK_EQ(
        g.store.get<Conditions>(m)->stacks(
            Condition::injured),
        2);
    // A wound when one hit's PDC damage passes the
    // threshold (5): the first hit's 10 made one, 5
    // doesn't, 6 does.
    CHECK_EQ(
        g.store.get<Conditions>(m)->stacks(
            Condition::wounded),
        1);
    hit_being(
        g,
        m,
        3,
        Hit{DamageType::bash, 5, 0, false, false},
        HitTier::hit,
        0);
    CHECK_EQ(
        g.store.get<Conditions>(m)->stacks(
            Condition::wounded),
        1);
    hit_being(
        g,
        m,
        3,
        Hit{DamageType::bash, 6, 0, false, false},
        HitTier::hit,
        0);
    CHECK_EQ(
        g.store.get<Conditions>(m)->stacks(
            Condition::wounded),
        2);

    // A bleed past empty PDC adds exactly one injury.
    p.pdc.cur = 0;
    const std::int32_t injured
        = g.store.get<Conditions>(m)->stacks(
            Condition::injured);
    for (int t = 0; t < 40; ++t)
    {
        g.turn = t;
        tick_conditions(g, m);
    }
    CHECK_EQ(
        g.store.get<Conditions>(m)->stacks(
            Condition::injured),
        injured + 1);
    CHECK_EQ(p.hp.cur, 19 - 2 - 4);
    CHECK_EQ(p.hp.cur, 13);
    // In the debug god mode a bleed takes nothing either.
    g.god = g.store.id(m);
    for (int t = 40; t < 60; ++t)
    {
        g.turn = t;
        tick_conditions(g, m);
    }
    CHECK_EQ(p.hp.cur, 13);
    g.god = 0;
    // First aid stops it by band.
    CHECK_EQ(treat(g, m, m, 5), 1);
    CHECK_EQ(
        g.store.get<Conditions>(m)->stacks(
            Condition::bleeding),
        0);

    // Every point the log holds is a point the pools lost.
    const Ledger l = ledger(g, g.store.id(m));
    CHECK_EQ(l.hp, std::int64_t{p.hp.max - p.hp.cur});
}

/// The event log keeps its newest events: a session of hours
/// would otherwise hold every event since the start. Readers
/// keep their place as a count from the first event.
void
log_is_bounded()
{
    Arena a;
    Game &g = *a.game;
    const Handle m = a.human(5, 5, 1);
    const WorldId me = g.store.id(m);
    const std::uint64_t first = g.log_end();
    const auto noted = [&](std::size_t n)
    {
        for (std::size_t i = 0; i < n; ++i)
        {
            g.note(Event{0, EventKind::damage, 0, me,
                         static_cast<std::int32_t>(DamageType::bash),
                         static_cast<std::int32_t>(i), PoolHit::hp, -1, {}});
        }
    };
    noted(Game::log_keep);
    end_turn(g);
    // Short of twice log_keep: nothing dropped.
    CHECK_EQ(g.log_dropped, std::uint64_t{0});
    noted(Game::log_keep * 2);
    end_turn(g);
    CHECK_EQ(g.log.size(), Game::log_keep);
    CHECK_EQ(g.log_end(), first + Game::log_keep * 3);
    // A reader whose events were dropped starts at the oldest
    // kept; the newest is the last noted.
    CHECK_EQ(g.log_from(first), g.log_dropped);
    CHECK_EQ(g.log_at(g.log_end() - 1).amount,
             static_cast<std::int32_t>(Game::log_keep * 2 - 1));
    CHECK_EQ(g.log_at(g.log_from(first)).whom, me);
}

void
armour()
{
    Arena a;
    Game &g = *a.game;
    const Handle m = a.human(5, 5, 1);
    const Handle vest = g.spawn_item(
        num("item", "vest.kevlar"),
        held(PlaceKind::worn, g.store.id(m)));
    Pools &p = *g.store.get<Pools>(m);
    Resist &vr = *g.store.get<Resist>(vest);
    CHECK_EQ(vr.sdc.cur, 30);
    // At effective DR 0 the vest's SDC takes it all.
    hit_being(
        g,
        m,
        0,
        Hit{DamageType::ballistic, 12, 1, true, false},
        HitTier::hit,
        0);
    CHECK_EQ(p.hp.cur, 22);
    CHECK_EQ(vr.sdc.cur, 18);
    hit_being(
        g,
        m,
        0,
        Hit{DamageType::ballistic, 12, 1, true, false},
        HitTier::hit,
        0);
    CHECK_EQ(vr.sdc.cur, 6);
    // Its SDC gone, the rest reaches the wearer.
    hit_being(
        g,
        m,
        0,
        Hit{DamageType::ballistic, 12, 1, true, false},
        HitTier::hit,
        0);
    CHECK(vr.broken);
    CHECK_EQ(p.hp.cur, 16);
    // Off the vest's cover (a leg), it never helps.
    hit_being(
        g,
        m,
        4,
        Hit{DamageType::ballistic, 3, 1, true, false},
        HitTier::hit,
        0);
    CHECK_EQ(p.hp.cur, 13);
    // An armour-piercing round past the cap exits.
    const Handle n = a.human(8, 5, 1);
    const Harm h = hit_being(
        g,
        n,
        0,
        Hit{DamageType::ballistic, 40, 5, true, false},
        HitTier::hit,
        0);
    CHECK(h.exit.amount == 20);
    CHECK(h.exit.pv == 2);
}

/// One melee exchange from scratch, with the same seed.
AttackResult
exchange(
    std::int32_t attacker_melee,
    std::int32_t defender_dodge,
    std::uint64_t seed,
    bool tire_attacker = false)
{
    Arena a(seed);
    Game &g = *a.game;
    const Handle x = a.human(5, 5, 1);
    const Handle y = a.human(6, 5, 2);
    g.store.get<Sheet>(x)->skills.set_level(
        skill::melee,
        attacker_melee);
    g.store.get<Sheet>(y)->skills.set_level(
        skill::dodge,
        defender_dodge);
    if (tire_attacker)
    {
        g.store.get<Pools>(x)->stamina.cur = 10;
    }
    return melee_attack(g, x, {}, y);
}

void
melee()
{
    // The same terms give the same outcome every time.
    const AttackResult first = exchange(4, 2, 99);
    for (int i = 0; i < 20; ++i)
    {
        CHECK_EQ(exchange(4, 2, 99).outcome, first.outcome);
    }
    // A total 3 or more ahead wins every exchange, with
    // no swing; tiring it turns that around.
    for (std::uint64_t s = 1; s <= 50; ++s)
    {
        const AttackResult r = exchange(5, 2, s);
        CHECK_EQ(r.outcome, r.attack - r.defence);
        CHECK(r.tier != HitTier::miss);
        const AttackResult t = exchange(5, 2, s, true);
        CHECK(t.attack < r.attack);
        CHECK(t.tier == HitTier::miss);
    }
    // Near-equals swing by one at most.
    for (std::uint64_t s = 1; s <= 50; ++s)
    {
        const AttackResult r = exchange(2, 2, s);
        CHECK(
            std::abs(r.outcome - (r.attack - r.defence))
            <= 1);
    }
    // Melee never shows a chance.
    CHECK_EQ(first.chance, -1);

    // Reactions: no points, no reaction; unaware, none.
    {
        Arena a;
        Game &g = *a.game;
        const Handle x = a.human(5, 5, 1);
        const Handle y = a.human(6, 5, 2);
        g.store.get<ActorState>(y)->points = 0;
        const AttackResult r = melee_attack(g, x, {}, y);
        CHECK(!r.reacted);
        CHECK_EQ(r.defence, -3);
    }
    {
        // Roll with it halves; counter takes the hit and
        // answers.
        Arena a;
        Game &g = *a.game;
        const Handle x = a.human(5, 5, 1);
        const Handle y = a.human(6, 5, 2);
        g.store.get<Sheet>(x)->skills.set_level(
            skill::melee,
            8);
        g.store.get<ActorState>(y)->stance = Reaction::roll;
        const AttackResult r = melee_attack(g, x, {}, y);
        CHECK(r.reaction == Reaction::roll);
        CHECK_EQ(g.store.get<ActorState>(y)->points, 90);
        g.store.get<ActorState>(y)->stance
            = Reaction::counter;
        a.ready(y);
        const std::int32_t xpdc
            = g.store.get<Pools>(x)->pdc.cur;
        const AttackResult c = melee_attack(g, x, {}, y);
        CHECK(c.countered);
        CHECK(g.store.get<Pools>(x)->pdc.cur <= xpdc);
        // The counter is a fist: 30 points (a placeholder).
        CHECK_EQ(g.store.get<ActorState>(y)->points, 70);
    }
    {
        // A critical melee hit reaches HP with PDC full.
        Arena a;
        Game &g = *a.game;
        const Handle x = a.human(5, 5, 1);
        const Handle y = a.human(6, 5, 2);
        g.store.get<Sheet>(x)->skills.set_level(
            skill::melee,
            10);
        g.store.get<ActorState>(y)->points = 0;
        const AttackResult r = melee_attack(g, x, {}, y);
        CHECK(r.tier == HitTier::critical);
        CHECK(r.harm.hp > 0);
        CHECK_EQ(r.harm.pdc, 0);
    }
    {
        // The player character and an NPC with the same
        // sheet get the same totals.
        Arena a;
        Game &g = *a.game;
        const Handle pc = a.human(5, 5, 1);
        const Handle npc = a.human(5, 7, 1);
        g.store.get<ActorState>(pc)->controller
            = Controller::player;
        const Handle y = a.human(6, 6, 2);
        g.store.get<ActorState>(y)->points = 0;
        const AttackResult r1 = melee_attack(g, pc, {}, y);
        const AttackResult r2 = melee_attack(g, npc, {}, y);
        CHECK_EQ(r1.attack, r2.attack);
    }
}

void
ranged()
{
    {
        // Within effective range: a pure function, no
        // chance shown.
        Arena a;
        Game &g = *a.game;
        const Handle x = a.human(5, 5, 1);
        const Handle y = a.human(20, 5, 2);
        const Handle gun = g.spawn_item(
            num("item", "pistol.9mm"),
            held(PlaceKind::wielded, g.store.id(x)));
        Item &gi = *g.store.get<Item>(gun);
        gi.ammo = num("item", "ammo.9mm");
        gi.charges = 15;
        g.store.get<Sheet>(x)->skills.set_level(
            skill::marksmanship,
            4);
        const auto r = ranged_attack(g, x, gun, y, 1);
        CHECK_EQ(r.size(), std::size_t{1});
        CHECK_EQ(r[0].chance, -1);
        CHECK_EQ(r[0].outcome, r[0].attack - r[0].defence);
        CHECK_EQ(gi.charges, 14u);
        // Recoil builds through a burst.
        const std::int32_t before
            = g.store.get<ActorState>(x)->recoil;
        const auto burst = ranged_attack(g, x, gun, y, 3);
        if (burst.size() == 3)
        {
            CHECK(burst[2].attack < burst[0].attack);
        }
        CHECK(g.store.get<ActorState>(x)->recoil > before);
    }
    {
        // Past effective range, the shown chance is the
        // measured rate, within 1 per cent over 100,000
        // shots.
        Random rng(1234);
        for (const auto [total, diff, k] :
             {std::tuple{4, 3, 2},
              std::tuple{2, 3, 3},
              std::tuple{6, 5, 5}})
        {
            const std::int32_t shown
                = hit_chance(total, diff, k);
            std::int64_t hits = 0;
            constexpr int n = 100000;
            for (int i = 0; i < n; ++i)
            {
                if (outcome_band(
                        total - diff + rng.between(-k, k))
                    > 0)
                {
                    ++hits;
                }
            }
            CHECK(std::abs(hits * 1000 / n - shown) <= 10);
        }
    }
    {
        // Taking cover: a trained defender beside a wall
        // ducks out of the line of fire.
        Arena a;
        Game &g = *a.game;
        const Handle x = a.human(5, 5, 1);
        const Handle y = a.human(15, 5, 2);
        g.set_cell(
            a.grid,
            TileAbs{14, 6, 0},
            num("terrain", "wall.concrete"));
        g.set_cell(
            a.grid,
            TileAbs{14, 4, 0},
            num("terrain", "wall.concrete"));
        g.set_cell(
            a.grid,
            TileAbs{15, 7, 0},
            num("terrain", "wall.concrete"));
        g.store.get<ActorState>(y)->stance
            = Reaction::cover;
        g.store.get<Sheet>(y)->skills.set_level(
            skill::dodge,
            2);
        const Handle gun = g.spawn_item(
            num("item", "pistol.9mm"),
            held(PlaceKind::wielded, g.store.id(x)));
        g.store.get<Item>(gun)->ammo
            = num("item", "ammo.9mm");
        g.store.get<Item>(gun)->charges = 5;
        const auto r = ranged_attack(g, x, gun, y, 1);
        CHECK(
            r.size() == 1
            && r[0].reaction == Reaction::cover);
        CHECK(g.store.place(y).cell != (TileAbs{15, 5, 0}));
        CHECK_EQ(g.store.get<Pools>(y)->hp.cur, 22);
    }
}

void
unaware()
{
    // A tired, dim defender far off doesn't know of the
    // attack and can't react.
    Arena a;
    Game &g = *a.game;
    const Handle x = a.human(5, 5, 1);
    const Handle y = a.human(30, 5, 2);
    Sheet &ys = *g.store.get<Sheet>(y);
    ys.current.set(Attr::iq, 4);
    g.store.get<Pools>(y)->focus.cur = 1;
    CHECK(g.awareness(y, x) == Game::Awareness::unaware);
    CHECK(g.awareness(x, y) == Game::Awareness::sees);
}

} // namespace

int
main()
{
    cat = &*colony("combat_test").catalog;
    penetration();
    objects_and_cells();
    pools_and_marks();
    log_is_bounded();
    armour();
    melee();
    ranged();
    unaware();
    return checks_done("combat_test");
}
