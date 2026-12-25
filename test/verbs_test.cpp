// Verbs and items (verbs.md and items.md, sections 6 and
// 8): the same check for the player and an NPC, costs
// whether an act succeeds or fails, activities and debt,
// walking speed, no bumping, stairs, doors, pockets,
// stacks, reloading, wearing and wielding, inspect.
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

    Arena()
    {
        Grid &g = *map.make_grid(
                          *cat->content().find(
                              "world",
                              "universe.colony:station"),
                          cat->content())
                       .value();
        grid = g.number();
        game.emplace(*cat, map, 11);
        const auto floor = num("terrain", "floor.concrete");
        for (std::int8_t z = 0; z <= 1; ++z)
        {
            for (std::int32_t y = 0; y < 40; ++y)
            {
                for (std::int32_t x = 0; x < 40; ++x)
                {
                    game->set_cell(
                        grid,
                        TileAbs{x, y, z},
                        floor);
                }
            }
        }
    }

    Handle
    human(
        std::int32_t x,
        std::int32_t y,
        std::uint16_t faction,
        Controller c = Controller::mind)
    {
        const Handle h = game->spawn(
            num("species", "human"),
            on_grid(grid, TileAbs{x, y, 0}),
            faction,
            true);
        game->store.get<ActorState>(h)->controller = c;
        begin_turn(*game, h);
        return h;
    }

    Act
    act(Verb v, Handle who, Handle target = {})
    {
        Act a;
        a.verb = v;
        a.actor = game->store.id(who);
        a.target = target ? game->store.id(target) : 0;
        return a;
    }
};

void
same_for_everyone()
{
    // The player character and an NPC with the same sheet
    // get the same check and reason, for every verb.
    Arena a;
    Game &g = *a.game;
    const Handle pc = a.human(5, 5, 1, Controller::player);
    const Handle npc = a.human(5, 9, 1, Controller::mind);
    for (std::size_t v = 0; v < verb_count; ++v)
    {
        Act x = a.act(static_cast<Verb>(v), pc);
        Act y = a.act(static_cast<Verb>(v), npc);
        x.point = TileAbs{6, 5, 0};
        y.point = TileAbs{6, 9, 0};
        const ActCheck cx = can(g, x);
        const ActCheck cy = can(g, y);
        CHECK(cx.kind == cy.kind);
        CHECK(cx.reason == cy.reason);
        CHECK_EQ(cx.cost, cy.cost);
    }
}

void
costs_and_debt()
{
    Arena a;
    Game &g = *a.game;
    const Handle m = a.human(5, 5, 1);
    // Tables are dense and move as entities come: look
    // the actor up each time.
    auto st = [&]() -> ActorState &
    {
        return *g.store.get<ActorState>(m);
    };
    // A refused act costs nothing; a failed one costs its
    // points.
    st().points = 0;
    Act step = a.act(Verb::move, m);
    step.param = 2;
    const Result r = submit(g, step);
    CHECK(r.refused);
    CHECK(r.reason == Reason::not_enough_points);
    CHECK_EQ(st().points, 0);
    // A step starts with any points left and runs into
    // debt (Jesse, Dec 23: "Yes, step debt").
    st().points = 30;
    CHECK(!submit(g, step).refused);
    CHECK_EQ(st().points, 30 - 71);
    begin_turn(g, m);
    CHECK_EQ(st().points, 100 - 41);
    st().points = 100;
    const Handle foe = a.human(6, 5, 2);
    g.store.get<ActorState>(foe)->stance = Reaction::dodge;
    g.store.get<Sheet>(foe)->skills.set_level(
        skill::dodge,
        10);
    const Result miss
        = submit(g, a.act(Verb::attack, m, foe));
    CHECK(!miss.refused);
    CHECK(!miss.done);
    // A fist's 30 points (a placeholder), spent on a miss.
    CHECK_EQ(st().points, 70);

    // A being with 90 points a turn swings a 100-point
    // weapon from the top of its turn and starts the next
    // turn 10 short.
    Sheet &sh = *g.store.get<Sheet>(m);
    sh.current.set(Attr::speed, 9);
    begin_turn(g, m);
    CHECK_EQ(st().points, 90);
    const Handle pipe = g.spawn_item(
        num("item", "pipe"),
        held(PlaceKind::carried, g.store.id(m)));
    submit(g, a.act(Verb::wield, m, pipe));
    begin_turn(g, m);
    st().points = 90;
    const Result swing
        = submit(g, a.act(Verb::attack, m, foe));
    CHECK(!swing.refused);
    CHECK_EQ(st().points, -20);
    begin_turn(g, m);
    CHECK_EQ(st().points, 70);
    // Not from the middle of a turn.
    st().points = 80;
    CHECK(
        can(g, a.act(Verb::attack, m, foe)).reason
        == Reason::top_of_turn_only);
    sh.current.set(Attr::speed, 10);

    // A 300-point first aid started at the top of a
    // 100-point turn runs three turns; cancelled, it
    // keeps nothing and refunds nothing.
    g.store.get<Conditions>(m)->add(Condition::bleeding, 2);
    g.spawn_item(
        num("item", "kit.first_aid"),
        held(PlaceKind::carried, g.store.id(m)));
    begin_turn(g, m);
    st().points = 100;
    const Result aid
        = submit(g, a.act(Verb::first_aid, m, m));
    CHECK(!aid.refused);
    CHECK(st().activity.has_value());
    begin_turn(g, m);
    CHECK(st().activity.has_value());
    CHECK_EQ(
        g.store.get<Conditions>(m)->stacks(
            Condition::bleeding),
        2);
    begin_turn(g, m);
    CHECK(!st().activity.has_value());
    CHECK(
        g.store.get<Conditions>(m)->stacks(
            Condition::bleeding)
        < 2);
    begin_turn(g, m);
    CHECK(!submit(g, a.act(Verb::first_aid, m, m)).refused);
    CHECK(st().activity.has_value());
    cancel_activity(g, m);
    CHECK(!st().activity.has_value());
    CHECK_EQ(st().points, 0);
}

void
walking()
{
    // An average person's walking step is 71 points. A step
    // may start with any points left and run into debt
    // (Jesse, Dec 23: "Yes, step debt"), so over time the
    // walker averages its real 1.4 m a turn: 100 turns give
    // about 141 steps. Unspent points still never carry.
    Arena a;
    Game &g = *a.game;
    const Handle m = a.human(2, 20, 1);
    g.store.get<ActorState>(m)->points = 0;
    int steps = 0;
    int first_turns = 0;
    for (int t = 0; t < 100; ++t)
    {
        begin_turn(g, m);
        CHECK(g.store.get<ActorState>(m)->points <= 100);
        for (;;)
        {
            Act s = a.act(Verb::move, m);
            s.param = 2;
            if (steps % 2 == 1)
            {
                s.param = 6;
            }
            if (submit(g, s).refused)
            {
                break;
            }
            ++steps;
        }
        if (t == 4)
        {
            first_turns = steps;
        }
    }
    // 2, 1, 2, 1, 2 steps in the first five turns.
    CHECK_EQ(first_turns, 8);
    CHECK(steps >= 140 && steps <= 142);
    // A step needs some points left: none at zero or below.
    ActorState *st = g.store.get<ActorState>(m);
    st->points = 0;
    Act s = a.act(Verb::move, m);
    s.param = 2;
    CHECK(can(g, s).reason == Reason::not_enough_points);
}

void
diagonals_alternate()
{
    // Diagonals alternate normal and double cost, the
    // tabletop rule (Jesse, Dec 23: "do alternating").
    // Straight steps keep the count; any other act or a
    // turn without a step resets it (ours).
    Arena a;
    Game &g = *a.game;
    const Handle m = a.human(10, 10, 1);
    auto st = [&]() -> ActorState &
    {
        return *g.store.get<ActorState>(m);
    };
    auto step = [&](std::int32_t h)
    {
        st().points = 1000;
        Act s = a.act(Verb::move, m);
        s.param = h;
        return submit(g, s).cost;
    };
    CHECK_EQ(step(3), 71);
    CHECK_EQ(step(3), 142);
    CHECK_EQ(step(1), 71);
    CHECK_EQ(step(2), 71);
    // A straight step between keeps the count.
    CHECK_EQ(step(5), 142);
    CHECK_EQ(step(7), 71);
    // Another act resets it.
    st().points = 1000;
    CHECK(!submit(g, a.act(Verb::wait, m)).refused);
    CHECK_EQ(step(1), 71);
    // A turn without a step resets it.
    begin_turn(g, m);
    begin_turn(g, m);
    CHECK_EQ(step(1), 71);
    CHECK_EQ(step(5), 142);
    // The flag is on the entity, so a save keeps it.
    CHECK(st().diagonal_used == false);
    CHECK_EQ(step(1), 71);
    CHECK(st().diagonal_used);
}

void
no_bumping()
{
    Arena a;
    Game &g = *a.game;
    const Handle m = a.human(5, 5, 1);
    const Handle foe = a.human(6, 5, 2);
    Act s = a.act(Verb::move, m);
    s.param = 2;
    const std::int32_t hp
        = g.store.get<Pools>(foe)->pdc.cur;
    const Result r = submit(g, s);
    CHECK(r.refused);
    CHECK(r.reason == Reason::someone_in_way);
    CHECK_EQ(g.store.get<Pools>(foe)->pdc.cur, hp);
    CHECK_EQ(g.store.get<ActorState>(m)->points, 100);

    // Stairs change storey on purpose.
    g.set_cell(
        a.grid,
        TileAbs{5, 6, 0},
        num("terrain", "stairs.up"));
    Act down = a.act(Verb::move, m);
    down.param = 4;
    CHECK(!submit(g, down).refused);
    Act up = a.act(Verb::move, m);
    up.param = 8;
    begin_turn(g, m);
    CHECK(!submit(g, up).refused);
    CHECK_EQ(g.store.place(m).cell.z, 1);

    // A closed door blocks until opened on purpose, and says
    // so.
    const Handle n = a.human(10, 10, 1);
    g.set_cell(
        a.grid,
        TileAbs{11, 10, 0},
        num("terrain", "door.hull"));
    Act through = a.act(Verb::move, n);
    through.param = 2;
    CHECK(can(g, through).reason == Reason::door_closed);
    Act open = a.act(Verb::open, n);
    open.point = TileAbs{11, 10, 0};
    const Result opened = submit(g, open);
    CHECK(!opened.refused);
    if (opened.refused)
    {
        std::println(
            std::cerr,
            "open refused: {}",
            name_of(opened.reason));
    }
    begin_turn(g, n);
    CHECK(!submit(g, through).refused);
    CHECK_EQ(g.store.place(n).cell.x, 11);
}

void
footprint_moves()
{
    Arena a;
    Game &g = *a.game;
    // A large (2 by 2) grazer can't enter a 1-cell
    // corridor but squeezes through a 1-cell door at
    // double cost.
    const auto wall = num("terrain", "wall.concrete");
    for (std::int32_t y = 0; y < 40; ++y)
    {
        if (y != 21)
        {
            g.set_cell(a.grid, TileAbs{20, y, 0}, wall);
        }
    }
    const Handle big = g.spawn(
        num("species", "grazer"),
        on_grid(a.grid, TileAbs{18, 21, 0}),
        3);
    begin_turn(g, big);
    const Step walk = step_to(g, big, 6, false);
    CHECK(walk.to.has_value());
    const Step squeeze = step_to(g, big, 2, false);
    CHECK(squeeze.to.has_value());
    CHECK_EQ(squeeze.cost, 2 * walk.cost);
    // An explosion covering it hits it once: the index
    // lists it in each cell, but it is one entity.
    std::set<std::uint32_t> hit;
    for (const TileAbs c : g.store.cells_of(big))
    {
        for (const Handle h : g.store.at(a.grid, c))
        {
            hit.insert(h.slot);
        }
    }
    CHECK_EQ(hit.size(), std::size_t{1});
}

void
items()
{
    Arena a;
    Game &g = *a.game;
    const Handle m = a.human(5, 5, 1);
    const WorldId me = g.store.id(m);
    // A 400 mm rod refuses a bag whose length limit is
    // 300; a 3 l bag refuses 4 l of things.
    const Handle bag = g.spawn_item(
        num("item", "bag.small"),
        held(PlaceKind::carried, me));
    const Handle rod = g.spawn_item(
        num("item", "rod"),
        held(PlaceKind::carried, me));
    Act put = a.act(Verb::put, m, rod);
    put.other = g.store.id(bag);
    CHECK(can(g, put).reason == Reason::pocket_full);
    const Handle bricks = g.spawn_item(
        num("item", "brick"),
        held(PlaceKind::carried, me),
        4);
    Act put2 = a.act(Verb::put, m, bricks);
    put2.other = g.store.id(bag);
    CHECK(can(g, put2).reason == Reason::pocket_full);
    // A soft bag grows with its contents; a rigid jar
    // doesn't.
    const Handle brick = g.spawn_item(
        num("item", "brick"),
        held(PlaceKind::carried, me));
    const std::int64_t empty = g.volume_ml(bag);
    Act put3 = a.act(Verb::put, m, brick);
    put3.other = g.store.id(bag);
    CHECK(!submit(g, put3).refused);
    CHECK_EQ(g.volume_ml(bag), empty + 1000);
    const Handle jar = g.spawn_item(
        num("item", "jar"),
        held(PlaceKind::carried, me));
    const Handle pouch = g.spawn_item(
        num("item", "pouch"),
        held(PlaceKind::carried, g.store.id(jar)));
    CHECK_EQ(g.volume_ml(jar), 1100);
    static_cast<void>(pouch);
    // No cycles through put.
    begin_turn(g, m);
    const Handle inner = g.spawn_item(
        num("item", "pouch"),
        held(PlaceKind::carried, g.store.id(bag)));
    Act loop = a.act(Verb::put, m, bag);
    loop.other = g.store.id(inner);
    CHECK(!can(g, loop).ok());

    // Stacks: damaging one of ten leaves nine.
    const Handle stack = g.spawn_item(
        num("item", "brick"),
        on_grid(a.grid, TileAbs{6, 5, 0}),
        10);
    g.store.get<Item>(stack)->count -= 1;
    // A spawn may move the items: no reference held across it.
    const Handle apart = g.spawn_item(
        g.store.get<Item>(stack)->kind, g.store.place(stack), 1);
    const Item &si = *g.store.get<Item>(stack);
    hit_object(
        g,
        apart,
        Hit{DamageType::bash, 50, 0, false, false},
        0);
    CHECK_EQ(si.count, 9u);
    CHECK(
        g.store.get<Resist>(apart)->sdc.cur
        < g.store.get<Resist>(stack)->sdc.cur);

    // Reloading moves rounds from an ammo stack, and the
    // gun fires that ammunition's damage.
    begin_turn(g, m);
    // Somewhere for unloaded rounds to go (items.md version
    // 2: every item in one place; a pocket, else a hand, else
    // the ground).
    static_cast<void>(g.spawn_item(num("item", "bag.small"), held(PlaceKind::worn, me)));
    const Handle gun = g.spawn_item(
        num("item", "pistol.9mm"),
        held(PlaceKind::carried, me));
    const Handle ammo = g.spawn_item(
        num("item", "ammo.9mm"),
        held(PlaceKind::carried, me),
        20);
    CHECK(!submit(g, a.act(Verb::wield, m, gun)).refused);
    // Wielding took part of the turn; reload next turn.
    begin_turn(g, m);
    CHECK(!submit(g, a.act(Verb::reload, m)).refused);
    CHECK_EQ(g.store.get<Item>(gun)->charges, 15u);
    CHECK_EQ(g.store.get<Item>(ammo)->count, 5u);
    CHECK_EQ(
        g.store.get<Item>(gun)->ammo,
        num("item", "ammo.9mm"));

    // Unloaded and reloaded again and again: each unload
    // spawns a stack and each reload may use one up, so the
    // item table grows and swap-removes under the gun (its
    // Item held across a spawn or a destroy was freed memory;
    // found Dec 24 under AddressSanitizer).
    for (int i = 0; i < 200; ++i)
    {
        // One more item each round, so some unload's spawn
        // lands when the table is full and it grows.
        static_cast<void>(g.spawn_item(
            num("item", "brick"), held(PlaceKind::carried, me), 1));
        begin_turn(g, m);
        CHECK(!submit(g, a.act(Verb::unload, m)).refused);
        CHECK_EQ(g.store.get<Item>(gun)->charges, 0u);
        begin_turn(g, m);
        CHECK(!submit(g, a.act(Verb::reload, m)).refused);
        CHECK_EQ(g.store.get<Item>(gun)->charges, 15u);
    }
    // A gun newer than its ammunition is last in the table:
    // using the stack up destroys it, and the swap-remove
    // moves the gun's Item into the stack's place.
    {
        static_cast<void>(g.spawn_item(
            num("item", "ammo.9mm"), held(PlaceKind::carried, me), 15));
        begin_turn(g, m);
        CHECK(!submit(g, a.act(Verb::unwield, m)).refused);
        const Handle second = g.spawn_item(
            num("item", "pistol.9mm"), held(PlaceKind::carried, me));
        begin_turn(g, m);
        CHECK(!submit(g, a.act(Verb::wield, m, second)).refused);
        begin_turn(g, m);
        CHECK(!submit(g, a.act(Verb::reload, m)).refused);
        CHECK_EQ(g.store.get<Item>(second)->charges, 15u);
    }

    // Armour made for a biped refuses a quadruped; a
    // two-handed weapon refuses one working arm.
    const Handle dog = g.spawn(
        num("species", "hound"),
        on_grid(a.grid, TileAbs{8, 8, 0}),
        1,
        true);
    begin_turn(g, dog);
    const Handle vest = g.spawn_item(
        num("item", "jacket.padded"),
        held(PlaceKind::carried, g.store.id(dog)));
    CHECK(
        can(g, a.act(Verb::wear, dog, vest)).reason
        == Reason::doesnt_fit);
    const Handle n = a.human(12, 12, 1);
    g.store.get<Body>(n)->set(2, TissueState::severed);
    const Handle pipe = g.spawn_item(
        num("item", "pipe"),
        held(PlaceKind::carried, g.store.id(n)));
    // Version 2: a two-handed item can be held in the
    // primary alone (two-handed in one), not in both.
    Act both = a.act(Verb::wield, n, pipe);
    both.param2 = 2;
    CHECK(can(g, both).reason == Reason::no_free_hand);
    CHECK(can(g, a.act(Verb::wield, n, pipe)).ok());
    g.store.get<Body>(n)->set(3, TissueState::severed);
    CHECK(
        can(g, a.act(Verb::wield, n, pipe)).reason
        == Reason::no_free_hand);
    const Handle vest2 = g.spawn_item(
        num("item", "vest.kevlar"),
        held(PlaceKind::carried, g.store.id(n)));
    CHECK(!submit(g, a.act(Verb::wear, n, vest2)).refused);
    begin_turn(g, n);
    const Handle vest3 = g.spawn_item(
        num("item", "vest.kevlar"),
        held(PlaceKind::carried, g.store.id(n)));
    CHECK(
        can(g, a.act(Verb::wear, n, vest3)).reason
        == Reason::layer_taken);

    // Costs by the item (Jesse, 2026-12-24, CDDA's way):
    // picking up a pipe takes less than a turn; a jacket put
    // on is an activity over turns, worn when it ends.
    {
        const Handle p = a.human(20, 20, 1);
        const Handle floor_pipe = g.spawn_item(
            num("item", "pipe"),
            on_grid(a.grid, TileAbs{20, 20, 0}));
        const ActCheck up = can(g, a.act(Verb::pick_up, p, floor_pipe));
        CHECK(up.ok());
        CHECK_EQ(up.cost, 67);
        CHECK(up.cost < g.budget(p));
        const Handle jacket = g.spawn_item(
            num("item", "jacket.padded"),
            held(PlaceKind::carried, g.store.id(p)));
        const ActCheck on = can(g, a.act(Verb::wear, p, jacket));
        CHECK(on.ok() && on.activity);
        CHECK(on.cost > g.budget(p));
        const Result started = submit(g, a.act(Verb::wear, p, jacket));
        CHECK(!started.refused && !started.done);
        const auto worn = [&]
        {
            for (const Held &x : g.store.held_by(p))
            {
                if (x.what == jacket)
                {
                    return x.how == PlaceKind::worn;
                }
            }
            return false;
        };
        CHECK(!worn());
        for (int turn = 0; turn < 5 && !worn(); ++turn)
        {
            begin_turn(g, p);
        }
        CHECK(worn());
        // Off again, at the top of a turn: half as long.
        begin_turn(g, p);
        CHECK(can(g, a.act(Verb::take_off, p, jacket)).cost == on.cost / 2);
    }
}

void
looking()
{
    Arena a;
    Game &g = *a.game;
    const Handle m = a.human(5, 5, 1);
    const Handle dog = g.spawn(
        num("species", "hound"),
        on_grid(a.grid, TileAbs{8, 5, 0}),
        2);
    const Result r
        = submit(g, a.act(Verb::inspect, m, dog));
    CHECK(r.text.starts_with("feral hound"));
    CHECK_EQ(r.cost, 0);
    // Inspecting its features is a close look: 100 points (a
    // placeholder; Jesse, 2026-12-24).
    {
        Act close = a.act(Verb::inspect, m, dog);
        close.param = 1;
        const Result c = submit(g, close);
        CHECK(c.text.starts_with("feral hound"));
        CHECK_EQ(c.cost, 100);
        begin_turn(g, m);
    }
    // A medic sees wounds; an untrained eye doesn't.
    g.store.get<Sheet>(m)->skills.set_level(
        skill::first_aid,
        3);
    CHECK(
        submit(g, a.act(Verb::inspect, m, dog))
            .text.find("bleeding")
        != std::string::npos);
    const Handle n = a.human(5, 7, 1);
    CHECK(
        submit(g, a.act(Verb::inspect, n, dog))
            .text.find("bleeding")
        == std::string::npos);

    // Peek round a corner: the wall hides a being from
    // here, the next cell sees it.
    const auto wall = num("terrain", "wall.concrete");
    for (std::int32_t y = 15; y <= 20; ++y)
    {
        g.set_cell(a.grid, TileAbs{20, y, 0}, wall);
    }
    const Handle watcher = a.human(19, 16, 1);
    const Handle hidden = a.human(25, 9, 2);
    CHECK(
        g.awareness(watcher, hidden)
        != Game::Awareness::sees);
    Act peek = a.act(Verb::peek, watcher);
    peek.param = 0;
    const Result p = submit(g, peek);
    CHECK(!p.refused);
    CHECK_EQ(p.cost, 25);
    CHECK(
        std::ranges::find(p.seen, g.store.id(hidden))
        != p.seen.end());
    CHECK_EQ(g.store.place(watcher).cell.y, 16);
}

void
unknown_verb()
{
    // Loading data that names a verb the engine doesn't
    // have fails with the file and line: covered by
    // catalog_test (an offer naming "dance").
    CHECK(!parse<Verb>("dance").has_value());
    CHECK(parse<Verb>("throw") == Verb::throw_);
}

} // namespace

int
main()
{
    cat = &*colony("verbs_test").catalog;
    same_for_everyone();
    costs_and_debt();
    walking();
    diagonals_alternate();
    no_bumping();
    footprint_moves();
    items();
    looking();
    unknown_verb();
    return checks_done("verbs_test");
}
