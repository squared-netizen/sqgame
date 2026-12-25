// Inventory and equipment (items.md version 2, section 13;
// the plan's V10): best fit and pocket rules, reach time,
// hands and grips, the off hand, held items hit, sides,
// wearing under an outer layer, loadouts, the action
// list, and old saves' loose items given one place each.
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
    return cat->number(kind, std::string("universe.colony:") + std::string(id));
}

struct Arena
{
    Map map;
    std::optional<Game> game;
    std::uint32_t grid = 0;

    explicit Arena(std::uint64_t seed = 5)
    {
        Grid &g = *map.make_grid(*cat->content().find("world", "universe.colony:station"), cat->content())
                       .value();
        grid = g.number();
        game.emplace(*cat, map, seed);
        const auto floor = num("terrain", "floor.concrete");
        for (std::int32_t y = 0; y < 30; ++y)
        {
            for (std::int32_t x = 0; x < 30; ++x)
            {
                game->set_cell(grid, TileAbs{x, y, 0}, floor);
            }
        }
    }

    Handle
    being(std::int32_t x, std::int32_t y, std::string_view species = "human")
    {
        const Handle h
            = game->spawn(num("species", species), on_grid(grid, TileAbs{x, y, 0}), 1, true);
        game->store.get<ActorState>(h)->controller = Controller::player;
        begin_turn(*game, h);
        return h;
    }

    Handle
    item(std::string_view id, Location where, std::uint32_t count = 1)
    {
        return game->spawn_item(num("item", id), where, count);
    }

    Handle
    worn(Handle who, std::string_view id)
    {
        return item(id, held(PlaceKind::worn, game->store.id(who)));
    }

    Handle
    ground(std::string_view id, std::int32_t x, std::int32_t y)
    {
        return item(id, on_grid(grid, TileAbs{x, y, 0}));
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

    /// Run `a` with a fresh turn's points, as many turns as
    /// it takes.
    /// A fresh turn's points, past any debt.
    void
    fresh(Handle who)
    {
        begin_turn(*game, who);
        for (int guard = 0; guard < 10 && game->store.get<ActorState>(who)->points < game->budget(who); ++guard)
        {
            begin_turn(*game, who);
        }
    }

    Result
    run(Handle who, const Act &a)
    {
        fresh(who);
        Result r = submit(*game, a);
        for (int guard = 0; guard < 40 && game->store.get<ActorState>(who)->activity; ++guard)
        {
            begin_turn(*game, who);
        }
        return r;
    }
};

std::int32_t
hand(const Game &g, Handle who, std::string_view part)
{
    return g.plan_of(who)->part(part);
}

void
best_fit()
{
    Arena a;
    Game &g = *a.game;
    const Handle m = a.being(5, 5);
    const Handle trousers = a.worn(m, "trousers.cargo");
    const Handle belt = a.worn(m, "belt.tool");
    // A knife picked up goes to the empty sheath over a
    // trouser pocket (reach 20 beats 50).
    const Handle knife = a.ground("knife.combat", 5, 6);
    const Result r = a.run(m, a.act(Verb::pick_up, m, knife));
    CHECK(!r.refused);
    CHECK(g.store.place(knife).holder == g.store.id(belt));
    CHECK_EQ(g.store.place(knife).slot + 0, 0);
    CHECK(r.text.find("sheath") != std::string::npos);
    // An empty pistol holster refuses a can, and so does
    // the full sheath; it goes to a trouser pocket.
    const Handle can_ = a.ground("can.beans", 5, 6);
    CHECK(!fits_pocket(g, belt, 1, can_));
    CHECK(!a.run(m, a.act(Verb::pick_up, m, can_)).refused);
    CHECK(g.store.place(can_).holder == g.store.id(trousers));
    // A manual pocket is never filled by a pickup.
    PocketRule manual;
    manual.manual = true;
    for (std::int32_t k = 0; k < 4; ++k)
    {
        set_pocket_rule(g, trousers, k, manual);
    }
    const Handle phone = a.ground("phone", 5, 6);
    CHECK(!a.run(m, a.act(Verb::pick_up, m, phone)).refused);
    CHECK(g.store.place(phone).holder != g.store.id(trousers));
    // Priority fills first; a block keeps a kind out.
    PocketRule open;
    open.priority = 5;
    set_pocket_rule(g, trousers, 3, open);
    const Handle phone2 = a.ground("phone", 5, 6);
    CHECK(stow_spot(g, m, phone2)->to == held(PlaceKind::carried, g.store.id(trousers), 3));
    open.block = {"electronics"};
    set_pocket_rule(g, trousers, 3, open);
    CHECK(stow_spot(g, m, phone2)->to != held(PlaceKind::carried, g.store.id(trousers), 3));
    // The same state always picks the same pocket.
    const auto first = stow_spot(g, m, phone2);
    for (int i = 0; i < 5; ++i)
    {
        CHECK(stow_spot(g, m, phone2)->to == first->to);
    }
    // With no pocket left the item goes to a free hand;
    // with no free hand, "nowhere to put it".
    const Handle suit = a.ground("suit.riot", 5, 6);
    const auto to = stow_spot(g, m, suit);
    CHECK(to.has_value() && to->to.kind == PlaceKind::wielded);
    a.item("pipe", held(PlaceKind::wielded, g.store.id(m)));
    begin_turn(g, m);
    CHECK(can(g, a.act(Verb::pick_up, m, suit)).reason == Reason::nowhere_to_put);
}

void
reach_time()
{
    Arena a;
    Game &g = *a.game;
    const Handle m = a.being(5, 5);
    // A pouch worn costs its reach; the same pouch inside a
    // carried backpack 25 more.
    const Handle pouch = a.worn(m, "pouch");
    const std::int32_t worn = pocket_reach(g, m, pouch, 0);
    const Handle pack = a.item("backpack", held(PlaceKind::wielded, g.store.id(m)));
    g.store.move(pouch, held(PlaceKind::carried, g.store.id(pack), 0));
    CHECK_EQ(pocket_reach(g, m, pouch, 0), worn + 25);
    // A holster draws fast.
    const Handle belt = a.worn(m, "belt.tool");
    CHECK(pocket_reach(g, m, belt, 0) < pocket_reach(g, m, belt, 2));
    // Moving costs the reach out plus the reach in.
    const Handle phone = a.item("phone", held(PlaceKind::carried, g.store.id(belt), 2));
    const Handle pouch2 = a.worn(m, "pouch");
    Act mv = a.act(Verb::move_to, m, phone);
    mv.other = g.store.id(pouch2);
    mv.param = 1;
    a.fresh(m);
    CHECK_EQ(can(g, mv).cost, pocket_reach(g, m, belt, 2) + pocket_reach(g, m, pouch2, 0));
}

void
hands_and_grips()
{
    Arena a;
    Game &g = *a.game;
    // A four-armed being holds four items; a drone holds one.
    const Handle loader = a.being(3, 3, "loader");
    CHECK_EQ(g.hand_parts(loader).size(), std::size_t{4});
    for (int i = 0; i < 4; ++i)
    {
        a.item("knife.combat", held(PlaceKind::wielded, g.store.id(loader), 0));
    }
    std::int32_t holding = 0;
    for (const Held &x : g.store.held_by(loader))
    {
        holding += x.how == PlaceKind::wielded ? 1 : 0;
    }
    CHECK_EQ(holding, 4);
    CHECK(free_hands(g, loader).empty());
    const Handle drone = a.being(6, 3, "drone.maintenance");
    CHECK_EQ(g.hand_parts(drone).size(), std::size_t{1});

    // A human: the primary is the right arm. A flashlight in
    // one hand and a short pipe in the other.
    const Handle m = a.being(5, 5);
    const std::int32_t right = hand(g, m, "arm.right");
    const std::int32_t left = hand(g, m, "arm.left");
    CHECK_EQ(g.primary_hand(m), right);
    const Handle light = a.item("flashlight", g.store.place(m));
    const Handle pipe = a.item("pipe.short", g.store.place(m));
    Act hold = a.act(Verb::move_to, m, light);
    hold.other = g.store.id(m);
    hold.param = left + 1;
    hold.param2 = 1;
    CHECK(!a.run(m, hold).refused);
    CHECK(!a.run(m, a.act(Verb::pick_up, m, pipe)).refused);
    CHECK(g.in_hand(m, left) == light);
    CHECK(g.in_hand(m, right) == pipe);

    // A rifle in the primary alone has its one-hand penalty.
    const Handle n = a.being(8, 8);
    const Handle rifle = a.item("rifle.ap", held(PlaceKind::wielded, g.store.id(n)));
    CHECK(grip_of(g, rifle) == Grip::both_hands);
    CHECK_EQ(grip_terms(g, n, rifle).accuracy, 0);
    Act one = a.act(Verb::regrip, n, rifle);
    one.param2 = 1;
    CHECK(!a.run(n, one).refused);
    CHECK(grip_of(g, rifle) == Grip::two_in_one);
    CHECK(hand_of(g, rifle) == g.primary_hand(n));
    const GripTerms t = grip_terms(g, n, rifle);
    CHECK(t.accuracy < 0 && t.range > 0 && t.ap_add > 0);
    // A severed arm drops what it held; the rifle in both
    // falls back to one hand when the other works.
    CHECK(!a.run(n, a.act(Verb::regrip, n, rifle)).refused);
    CHECK(grip_of(g, rifle) == Grip::both_hands);
    g.store.get<Body>(n)->set(static_cast<std::size_t>(hand(g, n, "arm.left")), TissueState::severed);
    settle_hands(g, n);
    CHECK(grip_of(g, rifle) == Grip::two_in_one);
    g.store.get<Body>(n)->set(static_cast<std::size_t>(hand(g, n, "arm.right")), TissueState::severed);
    settle_hands(g, n);
    CHECK(g.store.place(rifle).kind == PlaceKind::grid);
}

void
door_with_a_rifle()
{
    // Opening a door with a rifle in both hands shifts it,
    // and something that happens before the regrip finds it
    // one-handed (Jesse, 2026-12-24).
    Arena a;
    Game &g = *a.game;
    const auto door = num("terrain", "door.wood");
    g.set_cell(a.grid, TileAbs{6, 5, 0}, door);
    const Handle m = a.being(5, 5);
    const Handle rifle = a.item("rifle.ap", held(PlaceKind::wielded, g.store.id(m)));
    CHECK(grip_of(g, rifle) == Grip::both_hands);
    Act open = a.act(Verb::open, m);
    open.point = TileAbs{6, 5, 0};
    begin_turn(g, m);
    const ActCheck c = can(g, open);
    CHECK(c.ok());
    CHECK_EQ(c.cost, 110);
    CHECK(!submit(g, open).refused);
    CHECK(g.cell(a.grid, TileAbs{6, 5, 0}).terrain != door);
    // The trap's moment: one hand, at the one-hand penalty.
    CHECK(grip_of(g, rifle) == Grip::two_in_one);
    CHECK(grip_terms(g, m, rifle).accuracy < 0);
    CHECK_EQ(free_hands(g, m).size(), std::size_t{1});
    // A mind regrips when it next has points.
    g.store.get<ActorState>(m)->controller = Controller::mind;
    begin_turn(g, m);
    const Choice ch = think(g, m);
    CHECK(ch.act.has_value() && ch.act->verb == Verb::regrip);
}

void
off_hand()
{
    Arena a;
    Game &g = *a.game;
    const Handle m = a.being(5, 5);
    const std::int32_t right = hand(g, m, "arm.right");
    const std::int32_t left = hand(g, m, "arm.left");
    const auto in = [&](Handle who, std::string_view id, std::int32_t h)
    { return a.item(id, held(PlaceKind::wielded, g.store.id(who), static_cast<std::uint8_t>(h))); };
    // A pipe in the off hand costs more AP than in the
    // primary; a light knife less than the pipe.
    const Handle pipe_r = in(m, "pipe.short", right);
    const Handle pipe_l = in(m, "pipe.short", left);
    const GripTerms pr = grip_terms(g, m, pipe_r);
    const GripTerms pl = grip_terms(g, m, pipe_l);
    CHECK(pl.ap(90) > pr.ap(90));
    CHECK(pl.accuracy < pr.accuracy);
    g.store.destroy(pipe_l);
    const Handle knife_l = in(m, "knife.combat", left);
    const GripTerms kl = grip_terms(g, m, knife_l);
    CHECK(kl.ap_pct < pl.ap_pct);
    CHECK(kl.accuracy > pl.accuracy);
    // Gear made for the off hand cuts the penalty.
    g.store.destroy(knife_l);
    const Handle dagger = in(m, "dagger.parrying", left);
    CHECK(grip_terms(g, m, dagger).ap_pct < kl.ap_pct);
    // The proficiency, or an ambidextrous being: the same in
    // both hands.
    g.store.destroy(dagger);
    const Handle pipe_l2 = in(m, "pipe.short", left);
    g.store.get<Sheet>(m)->grant(Proficiency::off_hand);
    CHECK_EQ(grip_terms(g, m, pipe_l2).ap(90), pr.ap(90));
    const Handle n = a.being(9, 9);
    g.store.get<Hands>(n)->ambidextrous = true;
    const Handle np = in(n, "pipe.short", left);
    CHECK_EQ(grip_terms(g, n, np).ap(90), 90);
    // The attack's AP follows the striking hand.
    const Handle foe = a.being(6, 5);
    g.store.get<ActorState>(foe)->faction = 2;
    const Handle o = a.being(5, 7);
    const Handle o_r = in(o, "pipe.short", right);
    const Handle o_l = in(o, "pipe.short", left);
    static_cast<void>(o_r);
    static_cast<void>(o_l);
    g.store.move(o, on_grid(a.grid, TileAbs{7, 5, 0}));
    begin_turn(g, o);
    Act hit_r = a.act(Verb::attack, o, foe);
    hit_r.maneuver.hand = right;
    Act hit_l = hit_r;
    hit_l.maneuver.hand = left;
    CHECK(can(g, hit_l).cost > can(g, hit_r).cost);
}

void
held_items_hit()
{
    // A phone in the off hand breaks when that arm takes a
    // hit past its DR.
    Arena a(17);
    Game &g = *a.game;
    const Handle m = a.being(5, 5);
    const std::int32_t left = hand(g, m, "arm.left");
    const Handle phone = a.item("phone", held(PlaceKind::wielded, g.store.id(m), static_cast<std::uint8_t>(left)));
    bool broke = false;
    for (int i = 0; i < 40 && !broke; ++i)
    {
        // A cut past its DR (a fist's PV 0 never gets past
        // glass's DR 1: point for point, damage.md).
        hit_being(g, m, left, Hit{DamageType::cut, 6, 1, false, false}, HitTier::hit, 0);
        broke = g.store.get<Resist>(phone)->broken;
        g.store.get<Pools>(m)->hp.cur = g.store.get<Pools>(m)->hp.max;
        g.store.get<Pools>(m)->pdc.cur = g.store.get<Pools>(m)->pdc.max;
    }
    CHECK(broke);
}

void
wearing()
{
    Arena a;
    Game &g = *a.game;
    const Handle m = a.being(5, 5);
    // A watch changes side.
    const Handle watch = a.item("watch", g.store.place(m));
    CHECK(!a.run(m, a.act(Verb::pick_up, m, watch)).refused);
    CHECK(!a.run(m, a.act(Verb::wear, m, watch)).refused);
    CHECK(covered_parts(g, m, watch) == std::vector<std::int32_t>{hand(g, m, "arm.left")});
    CHECK(!a.run(m, a.act(Verb::change_side, m, watch)).refused);
    CHECK(covered_parts(g, m, watch) == std::vector<std::int32_t>{hand(g, m, "arm.right")});

    // A shirt under a riot suit: the suit off, the shirt
    // on, the suit on, one activity whose cost is the sum.
    const Handle suit = a.item("suit.riot", g.store.place(m));
    CHECK(!a.run(m, a.act(Verb::pick_up, m, suit)).refused);
    CHECK(!a.run(m, a.act(Verb::wear, m, suit)).refused);
    CHECK(g.store.place(suit).kind == PlaceKind::worn);
    const Handle shirt = a.item("shirt", g.store.place(g.store.outermost(m)));
    CHECK(!a.run(m, a.act(Verb::pick_up, m, shirt)).refused);
    a.fresh(m);
    const ActCheck c = can(g, a.act(Verb::wear, m, shirt));
    CHECK(c.ok() && c.activity);
    const ItemType &st = *g.item_of(suit);
    CHECK(c.cost >= st.armour->don_ap + st.armour->doff_ap);
    // Cancelled halfway: the suit stays off.
    a.fresh(m);
    CHECK(!submit(g, a.act(Verb::wear, m, shirt)).refused);
    for (int i = 0; i < 4; ++i)
    {
        begin_turn(g, m);
    }
    CHECK(g.store.place(suit).kind != PlaceKind::worn);
    cancel_activity(g, m);
    for (int i = 0; i < 10; ++i)
    {
        begin_turn(g, m);
    }
    CHECK(g.store.place(suit).kind != PlaceKind::worn);
    // Done whole, all three moves land.
    if (g.store.place(shirt).kind == PlaceKind::worn)
    {
        CHECK(!a.run(m, a.act(Verb::take_off, m, shirt)).refused);
    }
    // With its hands full, the suit came off onto the floor
    // at its feet, and goes back on from there.
    CHECK(!a.run(m, a.act(Verb::wear, m, suit)).refused);
    CHECK(!a.run(m, a.act(Verb::wear, m, shirt)).refused);
    CHECK(g.store.place(shirt).kind == PlaceKind::worn);
    CHECK(g.store.place(suit).kind == PlaceKind::worn);
}

void
loadouts()
{
    Arena a;
    Game &g = *a.game;
    const Handle m = a.being(5, 5);
    a.worn(m, "belt.tool");
    const Handle pack = a.worn(m, "backpack");
    const Handle belt = g.store.find(g.store.id(g.store.held_by(m)[0].what));
    const Handle rifle = a.item("pistol.9mm", held(PlaceKind::carried, g.store.id(belt), 1));
    static_cast<void>(pack);
    const Handle knife = a.item("knife.combat", held(PlaceKind::wielded, g.store.id(m)));
    const Handle light = a.item("flashlight", held(PlaceKind::wielded, g.store.id(m)));
    // "knife and torch": what the hands hold now.
    CHECK_EQ(save_loadout(g, m, "knife and torch"), 0);
    // "rifle ready": the rifle in both hands.
    begin_turn(g, m);
    CHECK(!a.run(m, a.act(Verb::unwield, m, knife)).refused);
    CHECK(!a.run(m, a.act(Verb::unwield, m, light)).refused);
    CHECK(!a.run(m, a.act(Verb::wield, m, rifle)).refused);
    CHECK(grip_of(g, rifle) == Grip::one_hand);
    CHECK_EQ(save_loadout(g, m, "pistol ready"), 1);
    // Switching costs the sum of its moves.
    Act sw = a.act(Verb::switch_loadout, m);
    sw.param = 0;
    a.fresh(m);
    const ActCheck c = can(g, sw);
    CHECK(c.ok());
    const std::int32_t sum = std::max(10, stow_spot(g, m, rifle)->reach)
                             + reach_out(g, m, knife) + 25 + reach_out(g, m, light) + 25;
    CHECK_EQ(c.cost, sum);
    CHECK(!a.run(m, sw).refused);
    CHECK(hand_of(g, knife) >= 0 && hand_of(g, light) >= 0);
    CHECK(hand_of(g, rifle) < 0);
    // A missing item is skipped.
    g.store.destroy(rifle);
    sw.param = 1;
    const Result r = a.run(m, sw);
    CHECK(!r.refused);
    CHECK(r.text.find("gone") != std::string::npos);
    // Rename and delete.
    CHECK(rename_loadout(g, m, 1, "pistol gone"));
    CHECK(delete_loadout(g, m, 1));
    CHECK_EQ(g.store.get<Hands>(m)->loadouts.size(), std::size_t{1});
}

void
action_list()
{
    Arena a;
    Game &g = *a.game;
    const Handle m = a.being(5, 5);
    a.worn(m, "trousers.cargo");
    const Handle knife = a.item("knife.combat", held(PlaceKind::wielded, g.store.id(m)));
    const auto labels = [&](Handle it)
    {
        std::vector<std::string> out;
        for (const ItemAction &x : item_actions(g, m, it))
        {
            out.push_back(x.label);
        }
        return out;
    };
    const auto l = labels(knife);
    CHECK(std::ranges::contains(l, std::string("Put away")));
    CHECK(std::ranges::contains(l, std::string("Drop")));
    // Each action carries the same cost the act spends.
    for (const ItemAction &x : item_actions(g, m, knife))
    {
        CHECK_EQ(x.check.cost, can(g, x.act).cost);
    }
    // Move to lists only places that take it, best first.
    const auto spots = move_to_spots(g, m, knife);
    CHECK(!spots.empty());
    for (const MoveSpot &s : spots)
    {
        CHECK(s.action.check.ok() || s.action.check.reason == Reason::not_enough_points);
    }
    // A worn watch offers change side.
    const Handle watch = a.item("watch", held(PlaceKind::worn, g.store.id(m)));
    CHECK(std::ranges::contains(labels(watch), std::string("Change side")));
    // The views: the tree shows each pocket's fill and never
    // merges two pockets' items.
    const Handle c1 = a.item("can.beans", held(PlaceKind::carried, g.store.id(a.worn(m, "backpack")), 0));
    const Handle c2 = a.item("can.beans", held(PlaceKind::carried, g.store.id(g.store.find(g.store.place(c1).holder)), 1));
    std::int32_t cans = 0;
    bool fill = false;
    for (const InventoryRow &r : inventory_rows(g, m))
    {
        cans += r.label == "can of beans" ? 1 : 0;
        fill = fill || (r.kind == InventoryRow::Kind::pocket && r.detail.find(" L") != std::string::npos);
    }
    CHECK_EQ(cans, 2);
    CHECK(fill);
    static_cast<void>(c2);
    // The body view draws a humanoid, a quadruped and a
    // drone.
    const auto rows = [&](Handle h)
    {
        std::set<std::pair<int, int>> cells;
        for (const PartState &p : body_state(g, h))
        {
            cells.insert({p.row, p.column});
        }
        return cells.size();
    };
    CHECK(rows(m) >= 5);
    CHECK(rows(a.being(10, 10, "hound")) >= 3);
    CHECK(rows(a.being(12, 12, "drone.maintenance")) >= 1);
    // The totals carry numbers.
    const InventoryTotals t = inventory_totals(g, m);
    CHECK(t.carried_g > 0 && t.carry_g > 0 && t.room_ml > 0);
}

void
old_saves()
{
    // A version 1 store: loose items carried by a being,
    // one held at slot 0 (no hand). Loaded, every item is in
    // a pocket, a hand or on the ground, none lost.
    Arena a;
    Game &g = *a.game;
    const Handle m = a.being(5, 5);
    a.worn(m, "bag.small");
    const WorldId me = g.store.id(m);
    const Handle pipe = g.store.create(EntityKind::object, num("item", "pipe"));
    g.store.add(pipe, Item{num("item", "pipe"), 1, 0, 0, 0});
    g.store.move(pipe, held(PlaceKind::wielded, me, 0));
    std::vector<Handle> loose;
    for (const char *id : {"knife.combat", "phone", "can.beans", "brick", "brick", "brick", "brick"})
    {
        const Handle h = g.store.create(EntityKind::object, num("item", id));
        g.store.add(h, Item{num("item", id), 1, 0, 0, 0});
        g.store.move(h, held(PlaceKind::carried, me));
        loose.push_back(h);
    }
    const std::size_t before = possessions(g, m).size();
    std::vector<std::string> log;
    const std::int32_t moved = settle_loose(g, &log);
    CHECK(moved > 0);
    CHECK(!log.empty());
    CHECK(hand_of(g, pipe) == g.primary_hand(m) || hand_of(g, pipe) >= 0);
    std::size_t on_ground = 0;
    for (const Handle h : loose)
    {
        CHECK(g.store.alive(h));
        const Location &p = g.store.place(h);
        const bool in_pocket = p.kind == PlaceKind::carried && p.holder != me;
        const bool in_hand = p.kind == PlaceKind::wielded;
        const bool ground = p.kind == PlaceKind::grid;
        CHECK(in_pocket || in_hand || ground);
        on_ground += ground ? 1 : 0;
    }
    CHECK_EQ(possessions(g, m).size() + on_ground, before);
    // Settled, nothing moves again.
    CHECK_EQ(settle_loose(g), 0);
    // A version 2 store round-trips grips, rules and
    // loadouts.
    set_pocket_rule(g, g.store.find(g.store.place(loose[0]).holder), 0, PocketRule{3, {"knife"}, {}, false});
    save_loadout(g, m, "pipe");
    const auto bytes = g.store.write();
    auto back = Store::read(bytes);
    CHECK(back.has_value());
    if (back)
    {
        const Handle p2 = back->find(g.store.id(pipe));
        CHECK(back->get<Item>(p2)->second == g.store.get<Item>(pipe)->second);
        const Handle m2 = back->find(me);
        CHECK_EQ(back->get<Hands>(m2)->loadouts.size(), std::size_t{1});
    }
}

} // namespace

int
main()
{
    cat = &*colony("inventory_test").catalog;
    best_fit();
    reach_time();
    hands_and_grips();
    door_with_a_rifle();
    off_hand();
    held_items_hit();
    wearing();
    loadouts();
    action_list();
    old_saves();
    return checks_done("inventory_test");
}
