// The game loop (player-app.md, sections 2a, 4 to 6 and
// 10): the test compound outside the frontier fort loads
// from the test campaign with a hostile creature; the
// model waits for the player character's acts and no turn
// passes meanwhile; stairs change storey; walks follow
// routes through known cells and stop for every
// interruption; ten acts, a save and a load give the same
// world, clock and entities; a save made with another
// campaign version is refused with its reason.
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

std::uint32_t
num(std::string_view kind, std::string_view id)
{
    return col->catalog->number(kind, std::string(id));
}

/// The compound's corner (the site's "at").
constexpr TileAbs corner{2000, 1500, 0};

TileAbs
at(std::int32_t x, std::int32_t y, std::int8_t z = 0)
{
    return TileAbs{corner.x + x, corner.y + y, z};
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

Act
move(std::int32_t h)
{
    Act a;
    a.verb = Verb::move;
    a.param = h;
    return a;
}

void
compound()
{
    auto s = fresh();
    Game &g = s->game();
    const Handle pc = s->player();
    CHECK(g.store.alive(pc));
    CHECK(
        g.store.get<ActorState>(pc)->controller
        == Controller::player);
    CHECK(s->where().cell == at(8, 7, 0));
    // The hound in the yard is hostile.
    std::int32_t hostiles = 0;
    for (const Handle h : g.store.with<ActorState>())
    {
        if (h != pc && g.hostile(pc, h))
        {
            ++hostiles;
        }
    }
    CHECK_EQ(hostiles, 1);
    // Three storeys and two cellar levels, with stairs.
    const std::uint32_t grid = s->where().grid;
    CHECK_EQ(
        g.cell(grid, at(13, 5, 0)).terrain,
        std::uint16_t(
            num("terrain", "universe.colony:stairs.up")));
    CHECK_EQ(
        g.cell(grid, at(13, 8, -1)).terrain,
        std::uint16_t(
            num("terrain", "universe.colony:stairs.up")));
    CHECK_EQ(
        g.cell(grid, at(6, 5, -2)).terrain,
        std::uint16_t(
            num("terrain", "universe.colony:stairs.up")));
    CHECK_EQ(
        g.cell(grid, at(13, 7, 2)).terrain,
        std::uint16_t(
            num("terrain", "universe.colony:stairs.top")));
    CHECK_EQ(
        g.cell(grid, at(0, 0, 0)).terrain,
        std::uint16_t(
            num("terrain",
                "campaign.first-landing:wall.fort")));
    // Its things: a jacket worn, a pipe in hand.
    CHECK(g.wielded(pc) != Handle{});
    // The model waits: no turn passes while it does.
    CHECK(s->waiting());
    const std::int64_t t = g.turn;
    CHECK_EQ(s->run(), 0);
    CHECK_EQ(s->run(5), 0);
    CHECK_EQ(g.turn, t);
    // The view shows the room lit, and the player.
    const View v = s->view();
    CHECK(!v.entities.empty());
    CHECK(v.cell(20, 12).seen() == Visibility::visible);
}

void
acts_and_turns()
{
    auto s = fresh();
    Game &g = s->game();
    const std::int64_t t = g.turn;
    // West to the room's wall: three steps, then refused.
    std::int32_t steps = 0;
    Answer last;
    for (int i = 0; i < 6; ++i)
    {
        last = s->act(move(6));
        if (!last.done)
        {
            break;
        }
        ++steps;
        s->run();
    }
    CHECK_EQ(steps, 3);
    CHECK(last.reason == Reason::cant_walk_there);
    // A refused act costs nothing and passes no time.
    const auto points
        = g.store.get<ActorState>(s->player())->points;
    const std::int64_t t1 = g.turn;
    CHECK(!s->act(move(6)).done);
    CHECK_EQ(
        g.store.get<ActorState>(s->player())->points,
        points);
    CHECK_EQ(g.turn, t1);
    // Steps passed turns only as points ran out.
    CHECK(g.turn >= t + 1);
    CHECK(g.turn <= t + 3);
    // Wait ends the turn.
    const std::int64_t t2 = g.turn;
    Act w;
    w.verb = Verb::wait;
    CHECK(s->act(w).done);
    CHECK(s->run() >= 1);
    CHECK_EQ(g.turn, t2 + 1);
    CHECK(s->waiting());
}

void
stairs()
{
    auto s = fresh();
    // Through the open door at (11, 6) to beside the
    // stairs.
    CHECK(s->walk_to(at(12, 5, 0)));
    std::int32_t guard = 0;
    while (s->doing() != Doing::nothing && guard++ < 100)
    {
        s->run(1);
    }
    CHECK(s->where().cell == at(12, 5, 0));
    CHECK(s->waiting());
    // A step onto stairs goes on up.
    CHECK(s->act(move(2)).done);
    s->run();
    CHECK(s->where().cell == at(13, 5, 1));
    // Off the stairwell's top and back onto it: down again.
    CHECK(s->act(move(4)).done);
    s->run();
    CHECK(s->where().cell == at(13, 6, 1));
    CHECK(s->act(move(0)).done);
    s->run();
    CHECK(s->where().cell == at(13, 5, 0));
    CHECK(s->waiting());
}

void
doors_on_every_storey()
{
    // The open doors at (11, 6) stand one above another on
    // the three storeys: each closes from beside it, and only
    // its own storey's door is offered.
    auto s = fresh();
    Game &g = s->game();
    const Handle pc = s->player();
    const std::uint32_t grid = s->where().grid;
    const auto closed = std::uint16_t(
        num("terrain", "universe.colony:door.wood"));
    const ActionInfo *close = action("close");
    CHECK(close != nullptr);
    // The pipe in one hand, so no door shifts it from both
    // and runs a turn into debt (items.md version 2, section
    // 6): this test is about storeys.
    if (const Handle pipe = g.wielded(pc))
    {
        g.store.get<Item>(pipe)->second = 255;
    }
    for (const std::int8_t z : {std::int8_t{0}, std::int8_t{1}, std::int8_t{2}})
    {
        CHECK(g.store.move(pc, on_grid(grid, at(10, 6, z)))
              == MoveError::none);
        s->run();
        const auto cs = choices(*s, *close);
        CHECK_EQ(cs.size(), std::size_t{1});
        if (cs.empty())
        {
            continue;
        }
        CHECK(cs[0].cell == at(11, 6, z));
        CHECK(cs[0].valid);
        const Answer a = perform(*s, *close, cs[0]);
        CHECK(a.done);
        s->run();
        CHECK_EQ(g.cell(grid, at(11, 6, z)).terrain, closed);
    }
}

void
attack_and_smash()
{
    // Attack offers no being out of reach (the hound is out
    // in the yard), and offers the cells around to smash.
    auto s = fresh();
    Game &g = s->game();
    const Handle pc = s->player();
    const std::uint32_t grid = s->where().grid;
    const ActionInfo *attack = action("attack");
    CHECK(attack != nullptr);
    const auto cs = choices(*s, *attack);
    CHECK(cs.size() >= 8);
    for (const TargetChoice &c : cs)
    {
        CHECK(c.cell.z == s->where().cell.z);
        CHECK(Game::steps(c.cell, s->where().cell) <= 1);
        if (c.what != 0)
        {
            CHECK(!g.is_living(g.store.find(c.what)));
        }
    }
    // Smash a glass jar on the floor beside: it breaks. And
    // smash the wooden table: under damage.md's rule a pipe's
    // 8 bash against wood's DR 1 does a tenth, nothing, so it
    // holds (tuned in play).
    CHECK(g.store.move(pc, on_grid(grid, at(8, 6, 0)))
          == MoveError::none);
    s->run();
    const Handle jar = g.spawn_item(
        num("item", "universe.colony:jar"),
        on_grid(grid, at(9, 6, 0)));
    CHECK(g.store.alive(jar));
    auto ready = [&]
    {
        std::int32_t guard = 0;
        while ((!s->waiting() || s->doing() != Doing::nothing)
               && guard++ < 100)
        {
            s->run(1);
        }
        if (g.store.get<ActorState>(pc)->points
            < g.budget(pc))
        {
            Act w;
            w.verb = Verb::wait;
            CHECK(s->act(w).done);
            s->run();
        }
    };
    ready();
    Act hit_jar;
    hit_jar.verb = Verb::attack;
    hit_jar.target = g.store.id(jar);
    const Answer j = s->act(hit_jar);
    CHECK(j.done);
    CHECK(g.store.get<Resist>(jar)->broken);
    ready();
    Act hit_table;
    hit_table.verb = Verb::attack;
    hit_table.point = at(8, 5, 0);
    const Answer t = s->act(hit_table);
    CHECK(t.done);
    CHECK(g.cell(grid, at(8, 5, 0)).furniture != 0);
    // A power attack (triple stamina, double damage): the
    // pipe's 16 against DR 1 does 1 a blow, so the table's
    // 10 SDC give way (Jesse, 2026-12-23).
    const auto table = g.cell(grid, at(8, 5, 0)).furniture;
    bool broke = false;
    for (int i = 0; i < 60 && !broke; ++i)
    {
        ready();
        Act p;
        p.verb = Verb::attack;
        p.point = at(8, 5, 0);
        p.maneuver.kind = ManeuverKind::power;
        const Answer r = s->act(p);
        CHECK(r.done);
        if (!r.done)
        {
            std::println("power smash refused: {}", name_of(r.reason));
            break;
        }
        s->run();
        // Catch breath: a few turns' waiting.
        for (int k = 0; k < 6; ++k)
        {
            ready();
            Act w;
            w.verb = Verb::wait;
            static_cast<void>(s->act(w));
            s->run();
        }
        broke = g.cell(grid, at(8, 5, 0)).furniture != table;
    }
    CHECK(broke);
    // Unarmed, the power attack is the kick.
    const MeleeSpec *kick = melee_of(g, pc, Handle{}, true);
    CHECK(kick != nullptr && kick->name == "kick");
    CHECK(melee_of(g, pc, Handle{}, false)->name == "fist");
    // Out of reach, or on another storey: refused.
    Act far;
    far.verb = Verb::attack;
    far.point = at(8, 3, 0);
    CHECK(!s->act(far).done);
    Act up;
    up.verb = Verb::attack;
    up.point = at(8, 5, 1);
    CHECK(!s->act(up).done);
}

void
walks_and_interruptions()
{
    // A route through known cells walks there as an
    // activity, a turn at a time.
    {
        auto s = fresh();
        CHECK(!s->route_to(at(9, 4, 0)).cells.empty());
        // Never through unknown cells: the yard is behind
        // the building's walls, unseen.
        CHECK(s->route_to(at(28, 16, 0)).cells.empty());
        CHECK(!s->walk_to(at(28, 16, 0)));
        // The route never steps onto stairs unless asked.
        const Route r = s->route_to(at(14, 6, 0));
        CHECK(!r.cells.empty());
        for (const TileAbs t : r.cells)
        {
            CHECK(!(t == at(13, 5, 0)));
            CHECK(!(t == at(13, 8, 0)));
        }
        CHECK(s->walk_to(at(5, 4, 0)));
        CHECK(s->doing() == Doing::walking);
        std::int32_t turns = 0;
        while (s->doing() != Doing::nothing && turns < 50)
        {
            turns += s->run(1);
        }
        CHECK(s->where().cell == at(5, 4, 0));
        CHECK(s->last_interrupt() == Interrupt::finished);
        CHECK(s->waiting());
        CHECK(turns >= 2);
    }
    // Asked: a tap stops it.
    {
        auto s = fresh();
        CHECK(s->walk_to(at(5, 4, 0)));
        s->run(1);
        s->stop();
        CHECK(s->last_interrupt() == Interrupt::asked);
        CHECK(s->doing() == Doing::nothing);
        s->run();
        CHECK(s->waiting());
    }
    // Blocked: a door shut across the route.
    {
        auto s = fresh();
        Game &g = s->game();
        const std::uint32_t grid = s->where().grid;
        CHECK(s->walk_to(at(14, 6, 0)));
        g.set_cell(
            grid,
            at(11, 6, 0),
            num("terrain", "universe.colony:door.wood"));
        std::int32_t guard = 0;
        while (s->doing() != Doing::nothing && guard++ < 50)
        {
            s->run(1);
        }
        CHECK(s->last_interrupt() == Interrupt::blocked);
        CHECK(s->waiting());
    }
    // A hostile comes into sight.
    {
        auto s = fresh();
        Game &g = s->game();
        const std::uint32_t grid = s->where().grid;
        CHECK(s->walk_to(at(5, 4, 0)));
        s->run(1);
        (void)g.spawn(
            num("species", "universe.colony:hound"),
            on_grid(grid, at(7, 8, 0)),
            2);
        std::int32_t guard = 0;
        while (s->doing() != Doing::nothing && guard++ < 50)
        {
            s->run(1);
        }
        CHECK(
            s->last_interrupt() == Interrupt::hostile_seen);
    }
    // Hurt: damage taken while resting.
    {
        auto s = fresh();
        Game &g = s->game();
        s->rest(20);
        s->run(1);
        g.note(
            Event{
                0,
                EventKind::damage,
                0,
                s->player_id(),
                0,
                3,
                PoolHit::hp,
                -1,
                {}});
        s->run(1);
        CHECK(s->last_interrupt() == Interrupt::hurt);
        CHECK(s->doing() == Doing::nothing);
    }
    // A rest runs out by itself.
    {
        auto s = fresh();
        const std::int64_t t = s->game().turn;
        s->rest(3);
        std::int32_t guard = 0;
        while (s->doing() != Doing::nothing && guard++ < 50)
        {
            s->run(1);
        }
        CHECK(s->last_interrupt() == Interrupt::finished);
        CHECK(s->game().turn >= t + 3);
    }
}

std::vector<std::byte>
fingerprint(Session &s)
{
    std::vector<std::byte> b = s.game().store.write();
    const auto add = [&](std::int64_t v)
    {
        for (int i = 0; i < 8; ++i)
        {
            b.push_back(
                static_cast<std::byte>(
                    (v >> (8 * i)) & 0xff));
        }
    };
    add(s.game().turn);
    add(static_cast<std::int64_t>(
        s.game().rng.raw().first));
    add(static_cast<std::int64_t>(s.memory().count()));
    return b;
}

void
save_and_load()
{
    auto s = fresh();
    // Ten acts.
    const std::array<std::int32_t, 10>
        steps{2, 2, 4, 4, 6, 0, 0, 2, 6, 4};
    std::int32_t done = 0;
    for (const std::int32_t h : steps)
    {
        done += s->act(move(h)).done ? 1 : 0;
        s->run();
    }
    CHECK(done >= 8);
    SaveOptions o;
    o.staging = work / "journal";
    std::vector<const Cartridge *> made{
        &*col->universe,
        &*col->campaign};
    auto save
        = Save::create(work / "slot.sq", made, "slot", o);
    CHECK(save.has_value());
    if (!save.has_value())
    {
        std::println(std::cerr, "{}", save.error());
        return;
    }
    // The attack window's order and hidden lines go with it.
    s->attack_view.order = {"Kick", "Fist"};
    s->attack_view.hidden = {"Power fist"};
    const auto before = fingerprint(*s);
    const Memory memory = s->memory();
    const Location where = s->where();
    const auto took = std::chrono::steady_clock::now();
    CHECK(s->write(*save).has_value());
    CHECK(save->commit_now().has_value());
    const auto save_us = std::chrono::duration_cast<
        std::chrono::microseconds>(
        std::chrono::steady_clock::now() - took);
    CHECK(save->close().has_value());
    // The installed cartridges take it.
    CHECK(check_save(work / "slot.sq", made).has_value());
    const auto load_start
        = std::chrono::steady_clock::now();
    auto opened = Save::open(work / "slot.sq", o);
    CHECK(opened.has_value());
    auto back = Session::load(*col->catalog, *opened);
    const auto load_us = std::chrono::duration_cast<
        std::chrono::microseconds>(
        std::chrono::steady_clock::now() - load_start);
    CHECK(back.has_value());
    if (!back.has_value())
    {
        std::println(std::cerr, "{}", back.error());
        return;
    }
    Session &b = **back;
    CHECK(fingerprint(b) == before);
    CHECK(b.memory() == memory);
    CHECK(b.where().cell == where.cell);
    CHECK(!difference(s->world(), b.world()));
    // The life's numbers too (entities/life.bin).
    CHECK_EQ(b.life().born_turn, s->life().born_turn);
    CHECK_EQ(b.life().steps, s->life().steps);
    CHECK(b.life().steps >= 8);
    CHECK((b.attack_view.order == std::vector<std::string>{"Kick", "Fist"}));
    CHECK((b.attack_view.hidden == std::vector<std::string>{"Power fist"}));
    // It plays on from where it was.
    b.set_window(41, 25);
    b.run();
    CHECK(b.waiting());
    const View v = b.view();
    CHECK(!v.entities.empty());
    std::println(
        "session_test: saving took {} us, loading {} us; "
        "the save is {} bytes",
        save_us.count(),
        load_us.count(),
        std::filesystem::file_size(work / "slot.sq"));
    // Another campaign version: refused, with the reason.
    const auto other = pack_files(
        "campaign.newer",
        {{"SQ-INF/manifest.json",
          manifest(
              "campaign",
              "campaign.first-landing",
              "0.2.0",
              R"({"id": "universe.colony", "version": ">=1.0.0 <2.0.0"})")}});
    auto newer = Cartridge::open(other);
    CHECK(newer.has_value());
    std::vector<const Cartridge *> installed{
        &*col->universe,
        &*newer};
    const auto refused
        = check_save(work / "slot.sq", installed);
    CHECK(!refused.has_value());
    if (!refused.has_value())
    {
        std::println(
            "session_test: refused as it should be: {}",
            refused.error());
        CHECK(
            refused.error().find("campaign.first-landing")
            != std::string::npos);
    }
}

void
life_is_counted()
{
    // The player character's life in numbers (death.md,
    // section 2): a hound killed, then one that kills it.
    auto s = fresh();
    Game &g = s->game();
    const Handle pc = s->player();
    const std::uint32_t grid = s->where().grid;
    CHECK(g.store.move(pc, on_grid(grid, at(8, 6, 0)))
          == MoveError::none);
    s->run();
    CHECK_EQ(s->life().born_turn, g.turn);
    CHECK_EQ(s->life().died_turn, std::int64_t{-1});
    const Handle weak = g.spawn(
        num("species", "universe.colony:hound"),
        on_grid(grid, at(9, 6, 0)),
        2);
    g.store.get<Pools>(weak)->hp.cur = 1;
    g.store.get<Pools>(weak)->pdc.cur = 0;
    for (int i = 0; i < 40 && g.is_living(weak); ++i)
    {
        std::int32_t guard = 0;
        while (!s->waiting() && guard++ < 100)
        {
            s->run(1);
        }
        Act hit;
        hit.verb = Verb::attack;
        hit.target = g.store.id(weak);
        if (!s->act(hit).done)
        {
            Act w;
            w.verb = Verb::wait;
            static_cast<void>(s->act(w));
        }
        s->run();
    }
    CHECK(!g.is_living(weak));
    const auto hound = static_cast<std::uint32_t>(
        num("species", "universe.colony:hound"));
    CHECK_EQ(s->life().total_kills(), 1u);
    CHECK_EQ(s->life().kills.at(hound), 1u);
    CHECK(s->life().attacks >= 1 && s->life().hits >= 1);
    CHECK(s->life().damage_dealt > 0);
    // A pack: it waits until it dies.
    for (std::int32_t i = 0; i < 4; ++i)
    {
        static_cast<void>(g.spawn(
            num("species", "universe.colony:hound"),
            on_grid(grid, at(7 + (i % 2) * 2, 5 + (i / 2) * 2, 0)),
            2));
    }
    for (int i = 0; i < 3000 && !s->dead(); ++i)
    {
        Act w;
        w.verb = Verb::wait;
        static_cast<void>(s->act(w));
        s->run();
    }
    CHECK(s->dead());
    const LifeStats &l = s->life();
    CHECK(l.died_turn >= l.born_turn);
    CHECK(l.hit_by > 0 && l.damage_taken > 0);
    // A hound's blow or the bleed it left.
    CHECK(l.killer_species == hound || l.last_damage_note == "bleed");
    // The record goes into the save and comes back.
    const LifeStats back = LifeStats::read(l.write());
    CHECK_EQ(back.died_turn, l.died_turn);
    CHECK_EQ(back.damage_taken, l.damage_taken);
    CHECK_EQ(back.total_kills(), 1u);
    CHECK_EQ(back.last_damage_note, l.last_damage_note);
    CHECK_EQ(LifeStats::read({}).died_turn, std::int64_t{-1});
}

void
timing()
{
    // A turn of the compound, with a crowd of 200 hounds
    // and humans in the yard and beyond (player-app.md,
    // section 9: a turn's time).
    auto s = fresh();
    Game &g = s->game();
    const std::uint32_t grid = s->where().grid;
    // A field of soil east of the compound for them.
    const auto soil
        = num("terrain", "universe.colony:soil");
    for (std::int32_t y = 0; y < 60; ++y)
    {
        for (std::int32_t x = 40; x < 140; ++x)
        {
            g.set_cell(grid, at(x, y, 0), soil);
        }
    }
    for (std::int32_t i = 0; i < 200; ++i)
    {
        (void)g.spawn(
            num("species",
                i % 2 ? "universe.colony:hound"
                      : "universe.colony:human"),
            on_grid(
                grid,
                at(40 + (i * 7) % 100, (i * 13) % 60, 0)),
            static_cast<std::uint16_t>(3 + i % 2),
            i % 2 == 0);
    }
    Act w;
    w.verb = Verb::wait;
    const auto start = std::chrono::steady_clock::now();
    const std::int32_t turns = 20;
    for (std::int32_t i = 0; i < turns; ++i)
    {
        (void)s->act(w);
        s->run();
    }
    const auto us = std::chrono::duration_cast<
        std::chrono::microseconds>(
        std::chrono::steady_clock::now() - start);
    std::println(
        "session_test: a turn with 200 more beings took {} "
        "us on average",
        us.count() / turns);
    const auto vs = std::chrono::steady_clock::now();
    s->set_window(83, 42);
    const View v = s->view();
    const auto vus = std::chrono::duration_cast<
        std::chrono::microseconds>(
        std::chrono::steady_clock::now() - vs);
    std::println(
        "session_test: an 83 by 42 view took {} us and is "
        "{} bytes",
        vus.count(),
        view_bytes(v));
}

} // namespace

int
main()
{
    col = &colony("session_test");
    compound();
    acts_and_turns();
    stairs();
    doors_on_every_storey();
    attack_and_smash();
    walks_and_interruptions();
    save_and_load();
    life_is_counted();
    timing();
    return checks_done("session_test");
}
