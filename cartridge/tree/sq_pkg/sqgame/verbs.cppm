// sqgame.verbs: the engine's fixed verbs, one action
// interface for the player character, NPCs and creatures
// (docs/specs/verbs.md).
//
// can() is the one precondition check; submit() checks,
// charges the act's action points whether it succeeds or
// fails, and applies its effects through the systems that
// own them. A refused act never runs and costs nothing.
// No bumping: a move is only ever a move.

export module sqgame.verbs;

import std;
import sqgame.catalog;
import sqgame.combat;
import sqgame.coords;
import sqgame.entities;
import sqgame.game;
import sqgame.lists;
import sqgame.map;
import sqgame.rules;
import sqgame.vessels;

export namespace sqgame
{

/// Why an act can't be done (an engine list; a universe
/// phrases the text).
enum class Reason : std::uint8_t
{
    none,
    incapacitated,
    not_enough_points,
    top_of_turn_only,
    cant_walk_there,
    someone_in_way,
    out_of_reach,
    cant_see_target,
    no_target,
    no_weapon,
    no_ammunition,
    no_free_hand,
    not_holding,
    too_heavy,
    pocket_full,
    doesnt_fit,
    layer_taken,
    not_a_door,
    no_seat,
    not_at_controls,
    not_in_vehicle,
    not_a_squad,
    nothing_to_reload,
    not_beside_corner,
    nothing_to_treat,
    door_closed,
};

template <>
struct Names<Reason>
{
    static constexpr std::array<std::string_view, 26> all{
        "",
        "can't act",
        "not enough action points",
        "only at the start of a turn",
        "can't walk there",
        "someone in the way",
        "out of reach",
        "can't see target",
        "no target",
        "no weapon",
        "no ammunition",
        "no free hand",
        "not holding it",
        "too heavy",
        "pocket full",
        "doesn't fit",
        "that layer is taken",
        "not a door",
        "no free seat",
        "not at the controls",
        "not in a vehicle",
        "not your squad",
        "nothing to reload",
        "not beside a corner",
        "nothing to treat",
        "the door is closed: open it first",
    };
};

/// One act (verbs.md, section 1).
struct Act
{
    Verb verb = Verb::wait;
    WorldId actor = 0;
    /// a being or a thing
    WorldId target = 0;
    /// a second thing: a container, an ammunition stack
    WorldId other = 0;
    /// a cell, for open, close and inspect
    TileAbs point;
    /// move: heading 0 to 7, 8 up, 9 down; fire: shots;
    /// drive: throttle; stance: a Reaction; order: a verb
    std::int32_t param = 0;
    /// drive: steering; move: 1 to run
    std::int32_t param2 = 0;
    Maneuver maneuver;
};

enum class CheckKind : std::uint8_t
{
    valid,
    blocked_by_state,
    blocked_by_need,
};

struct ActCheck
{
    CheckKind kind = CheckKind::valid;
    Reason reason = Reason::none;
    /// its action points
    std::int32_t cost = 0;
    /// it runs past the turn (an activity)
    bool activity = false;

    [[nodiscard]] bool
    ok() const noexcept
    {
        return kind == CheckKind::valid;
    }
};

struct Result
{
    bool done = false;
    /// refused: it never ran and cost nothing
    bool refused = false;
    Reason reason = Reason::none;
    std::int32_t cost = 0;
    /// inspect's description; peek's report
    std::string text;
    std::vector<WorldId> seen;
    /// attacks made
    std::vector<AttackResult> attacks;
};

/// The one precondition check.
[[nodiscard]] ActCheck
can(Game &g, const Act &a);

/// ActCheck, then run, the act.
Result
submit(Game &g, const Act &a);

/// The start of an actor's turn: its points renew to the
/// budget, less any debt (an activity's or a step's);
/// unspent points are lost (Jesse, Dec 23: "No carry over
/// points. only debit."); recoil
/// halves; a running activity takes its points.
void
begin_turn(Game &g, Handle h);

/// Cancel a running activity: what is done stays, the
/// points spent are lost.
void
cancel_activity(Game &g, Handle h);

/// What a step from the actor's place along heading `h`
/// reaches: the place, its cost, or why not.
struct Step
{
    std::optional<Location> to;
    std::int32_t cost = 0;
    Reason reason = Reason::none;
};

[[nodiscard]] Step
step_to(Game &g, Handle actor, std::int32_t h, bool run);

} // namespace sqgame

namespace sqgame
{

namespace
{

ActCheck
refuse(CheckKind k, Reason r)
{
    ActCheck c;
    c.kind = k;
    c.reason = r;
    return c;
}

/// Hands it has: parts that manipulate, not severed or
/// broken.
std::int32_t
hands(const Game &g, Handle h)
{
    const BodyPlan *plan = g.plan_of(h);
    const Body *b = g.store.get<Body>(h);
    if (plan == nullptr || b == nullptr)
    {
        return 0;
    }
    std::int32_t n = 0;
    for (std::size_t i = 0; i < plan->parts.size(); ++i)
    {
        if (plan->parts[i].does(BodyFunction::manipulate)
            && !b->is(i, TissueState::severed)
            && !b->is(i, TissueState::bone_broken))
        {
            ++n;
        }
    }
    return n;
}

std::int32_t
hands_used(const Game &g, Handle h)
{
    std::int32_t n = 0;
    for (const Held &x : g.store.held_by(h))
    {
        if (x.how == PlaceKind::wielded)
        {
            const ItemType *t = g.item_of(x.what);
            n += t ? std::max(1, t->hands) : 1;
        }
    }
    return n;
}

bool
holds(const Game &g, Handle actor, Handle item)
{
    return g.store.alive(item)
           && g.store.outermost(item) == actor
           && item != actor;
}

/// A cell on `grid` is free for a footprint of `side`
/// with its reference at `at` (ignoring `self`).
bool
fits(
    const Game &g,
    std::uint32_t grid,
    TileAbs at,
    std::int32_t side,
    Handle self,
    bool tiny)
{
    for (std::int32_t y = 0; y < side; ++y)
    {
        for (std::int32_t x = 0; x < side; ++x)
        {
            const TileAbs c{at.x + x, at.y + y, at.z};
            if (g.move_cost(grid, c) <= 0)
            {
                return false;
            }
            std::int32_t tinies = 0;
            for (const Handle o : g.store.at(grid, c))
            {
                if (o == self)
                {
                    continue;
                }
                const Footprint *f
                    = g.store.get<Footprint>(o);
                if (f && f->blocks && !tiny)
                {
                    return false;
                }
                if (f && f->size == SizeClass::tiny
                    && g.is_living(o))
                {
                    ++tinies;
                }
            }
            if (tiny && tinies >= 4)
            {
                return false;
            }
        }
    }
    return true;
}

std::int32_t
step_points(const Game &g, Handle actor, bool run)
{
    const Derived d = g.derived(actor);
    return step_cost(d.ap, run ? d.run_mm : d.walk_mm);
}

/// Things a container holds, and their totals.
struct Fill
{
    std::int64_t volume = 0;
    std::int64_t weight = 0;
};

Fill
fill_of(const Game &g, Handle container)
{
    Fill f;
    for (const Held &x : g.store.held_by(container))
    {
        f.volume += g.volume_ml(x.what);
        f.weight += g.mass_g(x.what);
    }
    return f;
}

/// Room for `item` in some pocket of `container`.
bool
room_for(const Game &g, Handle container, Handle item)
{
    const ItemType *ct = g.item_of(container);
    const ItemType *it = g.item_of(item);
    if (ct == nullptr || it == nullptr
        || ct->pockets.empty())
    {
        return false;
    }
    const Fill f = fill_of(g, container);
    for (const PocketSpec &p : ct->pockets)
    {
        if (p.type != PocketType::container)
        {
            continue;
        }
        if (p.max_length_mm > 0
            && it->length_mm > p.max_length_mm)
        {
            continue;
        }
        if (p.max_volume_ml > 0
            && f.volume + g.volume_ml(item)
                   > p.max_volume_ml)
        {
            continue;
        }
        if (p.max_weight_g > 0
            && f.weight + g.mass_g(item) > p.max_weight_g)
        {
            continue;
        }
        return true;
    }
    return false;
}

Handle
find_vehicle_on(const Game &g, std::uint32_t grid)
{
    const auto it = g.vessels.find(grid);
    return it == g.vessels.end()
               ? Handle{}
               : g.store.find(it->second.vehicle);
}

bool
has_part(
    const Game &g,
    std::uint32_t grid,
    TileAbs c,
    PartRole role)
{
    for (const Handle p : parts_at(g, grid, c))
    {
        const ItemType *t = g.item_of(p);
        const Resist *r = g.store.get<Resist>(p);
        if (t && t->part && t->part->role == role
            && !(r && r->broken))
        {
            return true;
        }
    }
    return false;
}

bool
occupied(
    const Game &g,
    std::uint32_t grid,
    TileAbs c,
    Handle self)
{
    for (const Handle o : g.store.at(grid, c))
    {
        const Footprint *f = g.store.get<Footprint>(o);
        if (o != self && f && f->blocks)
        {
            return true;
        }
    }
    return false;
}

} // namespace

namespace
{

Step
step_raw(Game &g, Handle actor, std::int32_t h, bool run);

} // namespace

Step
step_to(Game &g, Handle actor, std::int32_t h, bool run)
{
    Step s = step_raw(g, actor, h, run);
    // Diagonals alternate: the first of a walk costs as a
    // straight step, the next double, and so on (Jesse,
    // Dec 23: "like a tabletop", "do alternating").
    const ActorState *st = g.store.get<ActorState>(actor);
    if (s.to && h >= 0 && h < 8 && (h & 1) != 0 && st
        && st->diagonal_used)
    {
        s.cost = s.cost * 2;
    }
    return s;
}

namespace
{

Step
step_raw(Game &g, Handle actor, std::int32_t h, bool run)
{
    Step s;
    const Location here = g.store.place(actor);
    if (here.kind != PlaceKind::grid)
    {
        s.reason = Reason::cant_walk_there;
        return s;
    }
    const Footprint *f = g.store.get<Footprint>(actor);
    const std::int32_t side = f ? f->side : 1;
    const bool tiny = f && f->size == SizeClass::tiny;
    const std::int32_t base = step_points(g, actor, run);
    Location to = here;
    if (h == 8 || h == 9)
    {
        // Up or down only where it stands on stairs
        // (verbs.md, section 4).
        const TileAbs t{
            here.cell.x,
            here.cell.y,
            static_cast<std::int8_t>(
                here.cell.z + (h == 8 ? 1 : -1))};
        const Cell c = g.cell(here.grid, here.cell);
        const Cell below = g.cell(here.grid, t);
        const bool up_ok = h == 8 && g.terrain_of(c).climbs
                           && g.move_cost(here.grid, t) > 0;
        const bool down_ok
            = h == 9 && g.terrain_of(below).climbs;
        if (!up_ok && !down_ok)
        {
            s.reason = Reason::cant_walk_there;
            return s;
        }
        to.cell = t;
        s.to = to;
        s.cost = base * 2;
        return s;
    }
    to.cell = here.cell
              + headings[static_cast<std::size_t>(h & 7)];
    const std::int32_t mc = g.move_cost(here.grid, to.cell);
    // Test play's walk_through: walls and closed doors are
    // no obstacle, beings still are (test-play.md, section 6).
    if (mc <= 0 && g.walk_through != 0
        && g.store.id(actor) == g.walk_through
        && !g.vessels.contains(here.grid))
    {
        bool blocked = false;
        for (std::int32_t y = 0; y < side; ++y)
        {
            for (std::int32_t x = 0; x < side; ++x)
            {
                blocked = blocked
                          || occupied(
                              g,
                              here.grid,
                              TileAbs{
                                  to.cell.x + x,
                                  to.cell.y + y,
                                  to.cell.z},
                              actor);
            }
        }
        if (blocked)
        {
            s.reason = Reason::someone_in_way;
            return s;
        }
        s.to = to;
        s.cost = base;
        return s;
    }
    if (mc <= 0
        || (g.vessels.contains(here.grid)
            && !built(g, here.grid, to.cell)))
    {
        // Off the grid through an opening: crossing.
        if (auto across
            = crossing(g, here.grid, here.cell, h))
        {
            if (!fits(
                    g,
                    across->grid,
                    across->cell,
                    side,
                    actor,
                    tiny))
            {
                s.reason = Reason::someone_in_way;
                return s;
            }
            s.to = across;
            s.cost = base;
            return s;
        }
        // A closed door is opened on purpose, never by walking
        // into it (Jesse: "no bumping"): said so.
        s.reason = g.terrain_of(g.cell(here.grid, to.cell)).opens_to != 0
                       ? Reason::door_closed
                       : Reason::cant_walk_there;
        return s;
    }
    if (auto over = vessel_over(g, here.grid, to.cell))
    {
        // Into a vessel from its parent: crossing.
        if (auto across
            = crossing(g, here.grid, here.cell, h))
        {
            s.to = across;
            s.cost = base;
            return s;
        }
        s.reason = Reason::cant_walk_there;
        return s;
    }
    if (!fits(g, here.grid, to.cell, side, actor, tiny))
    {
        // Moving into a being: blocked, never an attack.
        bool being = false;
        for (std::int32_t y = 0; y < side; ++y)
        {
            for (std::int32_t x = 0; x < side; ++x)
            {
                being = being
                        || occupied(
                            g,
                            here.grid,
                            TileAbs{
                                to.cell.x + x,
                                to.cell.y + y,
                                to.cell.z},
                            actor);
            }
        }
        // Squeezing: a large mover through a gap one size
        // smaller, at double cost.
        if (!being && f && f->size == SizeClass::large
            && fits(
                g,
                here.grid,
                to.cell,
                side - 1,
                actor,
                false))
        {
            s.to = to;
            s.cost = base * 2 * mc / 100;
            return s;
        }
        s.reason = being ? Reason::someone_in_way
                         : Reason::cant_walk_there;
        return s;
    }
    s.to = to;
    s.cost = base * mc / 100;
    return s;
}

} // namespace

namespace
{

/// The cost and checks every act shares: alive, able,
/// the points. A step may start with any points left and
/// run into debt (Jesse, Dec 23: "Yes, step debt"), so a
/// walker averages its real speed on whole cells.
ActCheck
with_points(const Game &g, Handle actor, std::int32_t cost,
            bool step = false)
{
    ActCheck c;
    c.cost = cost;
    const ActorState *a = g.store.get<ActorState>(actor);
    if (a == nullptr)
    {
        return refuse(
            CheckKind::blocked_by_state,
            Reason::incapacitated);
    }
    if (step)
    {
        if (a->points <= 0)
        {
            return refuse(
                CheckKind::blocked_by_need,
                Reason::not_enough_points);
        }
        return c;
    }
    const std::int32_t budget = g.budget(actor);
    if (cost > budget)
    {
        // Longer than a whole budget: an activity, started
        // only at the top of a turn.
        if (a->points < budget)
        {
            return refuse(
                CheckKind::blocked_by_need,
                Reason::top_of_turn_only);
        }
        c.activity = true;
        return c;
    }
    if (a->points < cost)
    {
        return refuse(
            CheckKind::blocked_by_need,
            Reason::not_enough_points);
    }
    return c;
}

} // namespace

namespace
{

/// Picking an item up, in action points (verbs.md): CDDA's
/// handling cost (Character::item_handling_cost: a base, its
/// volume, a hand's encumbrance; Pickup::cost_to_move_item:
/// more with no free hand) for our one-second turn, with its
/// mass too. Jesse, 2026-12-24: "picking up an item should
/// take reasonable time based on its size, weight, and maybe
/// flags like slippery, extremely small, etc. So picking up a
/// pipe should take less than turn." Placeholders, as every
/// cost: a pipe (800 ml, 1.5 kg) is 67.
[[nodiscard]] std::int32_t
pick_up_points(const ItemType &t, bool hands_full)
{
    std::int32_t p = 20 + static_cast<std::int32_t>(std::min<std::int64_t>(80, t.volume_ml / 25))
                     + static_cast<std::int32_t>(std::min<std::int64_t>(80, t.mass_g / 100));
    if (t.slippery)
    {
        p *= 2;
    }
    if (t.tiny)
    {
        p += 20;
    }
    if (hands_full)
    {
        p += 15;
    }
    return p;
}

/// Putting a piece of armour on, in action points: CDDA's
/// Character::item_wear_cost (its handling, then by layer:
/// skin-tight 3/2, outer 2/3, strapped 1/2, then by its
/// encumbrance past 10), with its mass, so a full suit is an
/// activity of several turns ("Putting on a full riot suit
/// should be more an activity then an action, taking several
/// turns"). Taking it off is half.
[[nodiscard]] std::int32_t
wear_points(const ItemType &t)
{
    std::int32_t p = 50 + static_cast<std::int32_t>(std::min<std::int64_t>(300, t.volume_ml / 20))
                     + static_cast<std::int32_t>(std::min<std::int64_t>(300, t.mass_g / 50));
    if (t.armour)
    {
        switch (t.armour->layer)
        {
            case WornLayer::skin_tight:
                p = p * 3 / 2;
                break;
            case WornLayer::outer:
                p = p * 2 / 3;
                break;
            case WornLayer::strapped:
                p /= 2;
                break;
            case WornLayer::normal:
                break;
        }
        p = p * std::max(10, t.armour->encumbrance) / 10;
    }
    return p;
}

} // namespace

ActCheck
can(Game &g, const Act &a)
{
    const Handle actor = g.store.find(a.actor);
    if (!actor || !g.can_act(actor))
    {
        return refuse(
            CheckKind::blocked_by_state,
            Reason::incapacitated);
    }
    const ActorState *st = g.store.get<ActorState>(actor);
    if (st && st->activity && a.verb != Verb::wait)
    {
        return refuse(
            CheckKind::blocked_by_state,
            Reason::top_of_turn_only);
    }
    const Handle target
        = a.target ? g.store.find(a.target) : Handle{};
    const Location here = g.store.place(actor);
    switch (a.verb)
    {
        case Verb::move:
        {
            const Step s
                = step_to(g, actor, a.param, a.param2 != 0);
            if (!s.to)
            {
                return refuse(
                    CheckKind::blocked_by_need,
                    s.reason);
            }
            return with_points(g, actor, s.cost, true);
        }
        case Verb::wait:
        {
            ActCheck c;
            c.cost = std::max(0, st ? st->points : 0);
            return c;
        }
        case Verb::attack:
        {
            const Handle w = g.wielded(actor);
            const MeleeSpec *m = melee_of(
                g,
                actor,
                w,
                a.maneuver.kind == ManeuverKind::power,
                a.maneuver.natural);
            if (m == nullptr)
            {
                return refuse(
                    CheckKind::blocked_by_need,
                    Reason::no_weapon);
            }
            if (!target || !g.is_living(target))
            {
                // A smash: an object, or a cell's furniture
                // or terrain, in reach on the actor's own
                // storey (Jesse, 2026-12-23: "i should be
                // allowed to target arbitrary object or
                // tiles").
                TileAbs at = a.point;
                if (target)
                {
                    const Location &tp = g.store.place(target);
                    if (tp.kind != PlaceKind::grid
                        || tp.grid != here.grid)
                    {
                        return refuse(
                            CheckKind::blocked_by_need,
                            Reason::out_of_reach);
                    }
                    at = tp.cell;
                }
                else if (a.point == TileAbs{})
                {
                    return refuse(
                        CheckKind::blocked_by_need,
                        Reason::no_target);
                }
                if (here.kind != PlaceKind::grid
                    || at.z != here.cell.z
                    || at == here.cell
                    || Game::steps(at, here.cell) > m->reach)
                {
                    return refuse(
                        CheckKind::blocked_by_need,
                        Reason::out_of_reach);
                }
                return with_points(g, actor, m->ap_cost);
            }
            if (g.awareness(actor, target)
                < Game::Awareness::knows_where)
            {
                return refuse(
                    CheckKind::blocked_by_need,
                    Reason::cant_see_target);
            }
            if (g.distance(actor, target) > m->reach)
            {
                return refuse(
                    CheckKind::blocked_by_need,
                    Reason::out_of_reach);
            }
            return with_points(g, actor, m->ap_cost);
        }
        case Verb::fire:
        {
            const Handle gun = g.wielded(actor);
            const ItemType *t = g.item_of(gun);
            if (t == nullptr || !t->ranged)
            {
                return refuse(
                    CheckKind::blocked_by_need,
                    Reason::no_weapon);
            }
            if (g.store.get<Item>(gun)->charges == 0)
            {
                return refuse(
                    CheckKind::blocked_by_need,
                    Reason::no_ammunition);
            }
            if (!target || !g.is_living(target))
            {
                return refuse(
                    CheckKind::blocked_by_need,
                    Reason::no_target);
            }
            if (g.awareness(actor, target)
                < Game::Awareness::sees)
            {
                return refuse(
                    CheckKind::blocked_by_need,
                    Reason::cant_see_target);
            }
            if (g.distance(actor, target)
                > t->ranged->range_max)
            {
                return refuse(
                    CheckKind::blocked_by_need,
                    Reason::out_of_reach);
            }
            return with_points(
                g,
                actor,
                t->ranged->ap_cost * std::max(1, a.param));
        }
        case Verb::throw_:
        {
            const Handle it = g.store.find(a.other);
            if (!holds(g, actor, it))
            {
                return refuse(
                    CheckKind::blocked_by_need,
                    Reason::not_holding);
            }
            if (!target
                || g.awareness(actor, target)
                       < Game::Awareness::sees)
            {
                return refuse(
                    CheckKind::blocked_by_need,
                    Reason::cant_see_target);
            }
            return with_points(g, actor, 100);
        }
        case Verb::aim:
        {
            const ItemType *t = g.item_of(g.wielded(actor));
            if (t == nullptr || !t->ranged)
            {
                return refuse(
                    CheckKind::blocked_by_need,
                    Reason::no_weapon);
            }
            if (!target
                || g.awareness(actor, target)
                       < Game::Awareness::sees)
            {
                return refuse(
                    CheckKind::blocked_by_need,
                    Reason::cant_see_target);
            }
            return with_points(g, actor, 25);
        }
        case Verb::reload:
        {
            const Handle gun
                = target ? target : g.wielded(actor);
            const ItemType *t = g.item_of(gun);
            if (t == nullptr || !t->ranged
                || t->ranged->magazine == 0
                || !holds(g, actor, gun))
            {
                return refuse(
                    CheckKind::blocked_by_need,
                    Reason::nothing_to_reload);
            }
            if (g.store.get<Item>(gun)->charges
                >= static_cast<std::uint32_t>(
                    t->ranged->magazine))
            {
                return refuse(
                    CheckKind::blocked_by_need,
                    Reason::nothing_to_reload);
            }
            bool ammo = false;
            for (const Held &x : g.store.held_by(actor))
            {
                const ItemType *at = g.item_of(x.what);
                ammo = ammo
                       || (at && at->ammo
                           && at->ammo->ammo_type
                                  == t->ranged->ammo_type);
            }
            if (!ammo)
            {
                return refuse(
                    CheckKind::blocked_by_need,
                    Reason::no_ammunition);
            }
            return with_points(g, actor, 100);
        }
        case Verb::unload:
        {
            const Handle gun
                = target ? target : g.wielded(actor);
            if (!holds(g, actor, gun)
                || g.store.get<Item>(gun)->charges == 0)
            {
                return refuse(
                    CheckKind::blocked_by_need,
                    Reason::nothing_to_reload);
            }
            return with_points(g, actor, 50);
        }
        case Verb::wield:
        {
            const ItemType *t = g.item_of(target);
            if (t == nullptr || !holds(g, actor, target))
            {
                return refuse(
                    CheckKind::blocked_by_need,
                    Reason::not_holding);
            }
            if (hands(g, actor) - hands_used(g, actor)
                < std::max(1, t->hands))
            {
                return refuse(
                    CheckKind::blocked_by_need,
                    Reason::no_free_hand);
            }
            return with_points(g, actor, 50);
        }
        case Verb::unwield:
            if (!g.wielded(actor))
            {
                return refuse(
                    CheckKind::blocked_by_need,
                    Reason::not_holding);
            }
            return with_points(g, actor, 25);
        case Verb::wear:
        {
            const ItemType *t = g.item_of(target);
            if (t == nullptr || !t->armour
                || !holds(g, actor, target))
            {
                return refuse(
                    CheckKind::blocked_by_need,
                    Reason::not_holding);
            }
            const BodyPlan *plan = g.plan_of(actor);
            for (const std::string &p : t->armour->covers)
            {
                if (plan == nullptr || plan->part(p) < 0)
                {
                    return refuse(
                        CheckKind::blocked_by_need,
                        Reason::doesnt_fit);
                }
            }
            for (const Held &x : g.store.held_by(actor))
            {
                const ItemType *o = g.item_of(x.what);
                if (x.how == PlaceKind::worn && o
                    && o->armour
                    && o->armour->layer == t->armour->layer)
                {
                    for (const std::string &p :
                         t->armour->covers)
                    {
                        if (std::ranges::find(
                                o->armour->covers,
                                p)
                            != o->armour->covers.end())
                        {
                            return refuse(
                                CheckKind::blocked_by_need,
                                Reason::layer_taken);
                        }
                    }
                }
            }
            return with_points(g, actor, wear_points(*t));
        }
        case Verb::take_off:
        {
            const auto held_it = std::ranges::find_if(
                g.store.held_by(actor),
                [&](const Held &x)
                {
                    return x.what == target
                           && x.how == PlaceKind::worn;
                });
            if (held_it == g.store.held_by(actor).end())
            {
                return refuse(
                    CheckKind::blocked_by_need,
                    Reason::not_holding);
            }
            const ItemType *t = g.item_of(target);
            return with_points(g, actor, t ? wear_points(*t) / 2 : 100);
        }
        case Verb::pick_up:
        {
            if (!target
                || g.store.place(target).kind
                       != PlaceKind::grid
                || g.item_of(target) == nullptr)
            {
                return refuse(
                    CheckKind::blocked_by_need,
                    Reason::no_target);
            }
            const Location &tp = g.store.place(target);
            if (tp.grid != here.grid
                || Game::steps(tp.cell, here.cell) > 1
                || tp.cell.z != here.cell.z)
            {
                return refuse(
                    CheckKind::blocked_by_need,
                    Reason::out_of_reach);
            }
            if (g.carried_g(actor) + g.mass_g(target)
                > 2
                      * std::int64_t{
                          g.derived(actor).carry_g})
            {
                return refuse(
                    CheckKind::blocked_by_need,
                    Reason::too_heavy);
            }
            if (a.other != 0)
            {
                const Handle bag = g.store.find(a.other);
                if (!holds(g, actor, bag)
                    || !room_for(g, bag, target))
                {
                    return refuse(
                        CheckKind::blocked_by_need,
                        Reason::pocket_full);
                }
            }
            return with_points(
                g,
                actor,
                pick_up_points(*g.item_of(target), g.wielded(actor) != Handle{}));
        }
        case Verb::drop:
            if (!holds(g, actor, target))
            {
                return refuse(
                    CheckKind::blocked_by_need,
                    Reason::not_holding);
            }
            return with_points(g, actor, 25);
        case Verb::put:
        {
            const Handle bag = g.store.find(a.other);
            if (!holds(g, actor, target)
                || !g.store.alive(bag))
            {
                return refuse(
                    CheckKind::blocked_by_need,
                    Reason::not_holding);
            }
            if (!holds(g, actor, bag)
                && !(
                    g.store.place(bag).kind
                        == PlaceKind::grid
                    && Game::steps(
                           g.store.place(bag).cell,
                           here.cell)
                           <= 1))
            {
                return refuse(
                    CheckKind::blocked_by_need,
                    Reason::out_of_reach);
            }
            if (target == bag)
            {
                return refuse(
                    CheckKind::blocked_by_need,
                    Reason::doesnt_fit);
            }
            // No cycles: the bag can't be inside the thing.
            for (Handle at = bag; g.store.alive(at);)
            {
                if (at == target)
                {
                    return refuse(
                        CheckKind::blocked_by_need,
                        Reason::doesnt_fit);
                }
                const Location &p = g.store.place(at);
                if (p.kind != PlaceKind::carried
                    && p.kind != PlaceKind::worn
                    && p.kind != PlaceKind::wielded)
                {
                    break;
                }
                at = g.store.find(p.holder);
            }
            if (!room_for(g, bag, target))
            {
                return refuse(
                    CheckKind::blocked_by_need,
                    Reason::pocket_full);
            }
            return with_points(g, actor, 50);
        }
        case Verb::take:
        {
            if (!target
                || g.store.place(target).kind
                       != PlaceKind::carried)
            {
                return refuse(
                    CheckKind::blocked_by_need,
                    Reason::no_target);
            }
            const Handle bag = g.store.find(
                g.store.place(target).holder);
            const bool near
                = holds(g, actor, bag)
                  || (g.store.place(g.store.outermost(bag))
                              .kind
                          == PlaceKind::grid
                      && Game::steps(
                             g.store
                                 .place(
                                     g.store.outermost(bag))
                                 .cell,
                             here.cell)
                             <= 1);
            if (!near)
            {
                return refuse(
                    CheckKind::blocked_by_need,
                    Reason::out_of_reach);
            }
            return with_points(g, actor, 50);
        }
        case Verb::open:
        case Verb::close:
        {
            if (here.kind != PlaceKind::grid
                || Game::steps(a.point, here.cell) != 1
                || a.point.z != here.cell.z)
            {
                return refuse(
                    CheckKind::blocked_by_need,
                    Reason::out_of_reach);
            }
            const TileResist &t
                = g.terrain_of(g.cell(here.grid, a.point));
            const bool ok = a.verb == Verb::open
                                ? t.opens_to != 0
                                : t.closes_to != 0;
            if (!ok)
            {
                return refuse(
                    CheckKind::blocked_by_need,
                    Reason::not_a_door);
            }
            if (a.verb == Verb::close
                && occupied(g, here.grid, a.point, {}))
            {
                return refuse(
                    CheckKind::blocked_by_need,
                    Reason::someone_in_way);
            }
            return with_points(g, actor, 100);
        }
        case Verb::stance:
            return with_points(g, actor, 0);
        case Verb::inspect:
        {
            if (target)
            {
                if (g.awareness(actor, target)
                        < Game::Awareness::sees
                    && !holds(g, actor, target))
                {
                    const Location &tp
                        = g.store.place(target);
                    const bool part_here
                        = tp.kind == PlaceKind::installed
                          && tp.grid == here.grid;
                    if (!part_here)
                    {
                        return refuse(
                            CheckKind::blocked_by_need,
                            Reason::cant_see_target);
                    }
                }
            }
            else if (!g.line_of_sight(
                         here.grid,
                         here.cell,
                         a.point))
            {
                return refuse(
                    CheckKind::blocked_by_need,
                    Reason::cant_see_target);
            }
            // A look is free; param 1, inspecting its features,
            // a close look, costs 100 points (Jesse,
            // 2026-12-24: "inspect features (another inspection
            // action but one with an ap cost)"; a placeholder).
            return with_points(g, actor, a.param == 1 ? 100 : 0);
        }
        case Verb::peek:
        {
            const TileAbs next
                = here.cell
                  + headings[static_cast<std::size_t>(
                      a.param & 7)];
            if (g.move_cost(here.grid, next) <= 0)
            {
                return refuse(
                    CheckKind::blocked_by_need,
                    Reason::not_beside_corner);
            }
            return with_points(g, actor, 25);
        }
        case Verb::board:
        {
            const Handle v = target;
            const Vehicle *vc = g.store.get<Vehicle>(v);
            if (vc == nullptr)
            {
                return refuse(
                    CheckKind::blocked_by_need,
                    Reason::no_target);
            }
            const Grid *vg = g.map.grid(vc->grid);
            bool near = false;
            bool free = false;
            for (const Handle p : g.store.with<Item>())
            {
                const Location &pl = g.store.place(p);
                const ItemType *t = g.item_of(p);
                if (pl.kind == PlaceKind::installed
                    && pl.grid == vc->grid && t && t->part
                    && t->part->role == PartRole::seat)
                {
                    free = free
                           || !occupied(
                               g,
                               vc->grid,
                               pl.cell,
                               actor);
                    near = near
                           || (vg->placement.parent
                                   == here.grid
                               && Game::steps(
                                      to_parent(
                                          *vg,
                                          pl.cell),
                                      here.cell)
                                      <= 2);
                }
            }
            if (!near)
            {
                return refuse(
                    CheckKind::blocked_by_need,
                    Reason::out_of_reach);
            }
            if (!free)
            {
                return refuse(
                    CheckKind::blocked_by_need,
                    Reason::no_seat);
            }
            return with_points(g, actor, 100);
        }
        case Verb::leave:
        {
            if (!g.vessels.contains(here.grid))
            {
                return refuse(
                    CheckKind::blocked_by_need,
                    Reason::not_in_vehicle);
            }
            const Grid *vg = g.map.grid(here.grid);
            const TileAbs at = to_parent(*vg, here.cell);
            for (int h = 0; h < 8; ++h)
            {
                const TileAbs c
                    = at
                      + headings[static_cast<std::size_t>(
                          h)];
                if (g.move_cost(vg->placement.parent, c) > 0
                    && !vessel_over(
                        g,
                        vg->placement.parent,
                        c)
                    && !occupied(
                        g,
                        vg->placement.parent,
                        c,
                        actor))
                {
                    return with_points(g, actor, 100);
                }
            }
            return refuse(
                CheckKind::blocked_by_need,
                Reason::someone_in_way);
        }
        case Verb::drive:
            if (!g.vessels.contains(here.grid)
                || !has_part(
                    g,
                    here.grid,
                    here.cell,
                    PartRole::controls))
            {
                return refuse(
                    CheckKind::blocked_by_need,
                    Reason::not_at_controls);
            }
            return with_points(g, actor, 100);
        case Verb::first_aid:
        {
            if (!target || !g.is_living(target))
            {
                return refuse(
                    CheckKind::blocked_by_need,
                    Reason::no_target);
            }
            if (target != actor
                && g.distance(actor, target) > 1)
            {
                return refuse(
                    CheckKind::blocked_by_need,
                    Reason::out_of_reach);
            }
            if (hands(g, actor) == 0)
            {
                return refuse(
                    CheckKind::blocked_by_state,
                    Reason::no_free_hand);
            }
            {
                // Nothing to treat: no bleeding, no
                // untreated wound.
                const Conditions *tc
                    = g.store.get<Conditions>(target);
                const Body *tb = g.store.get<Body>(target);
                const bool wounds
                    = tb
                      && std::ranges::any_of(
                          tb->marks,
                          [](const Mark &m)
                          {
                              return m.wound && !m.treated;
                          });
                if ((tc == nullptr
                     || tc->stacks(Condition::bleeding)
                            == 0)
                    && !wounds)
                {
                    return refuse(
                        CheckKind::blocked_by_need,
                        Reason::nothing_to_treat);
                }
            }
            return with_points(g, actor, 300);
        }
        case Verb::order:
        {
            const ActorState *ts
                = g.store.get<ActorState>(target);
            if (ts == nullptr || ts->leader != a.actor)
            {
                return refuse(
                    CheckKind::blocked_by_need,
                    Reason::not_a_squad);
            }
            return with_points(g, actor, 25);
        }
    }
    return refuse(
        CheckKind::blocked_by_need,
        Reason::no_target);
}

namespace
{

void
practise(
    Game &g,
    Handle h,
    SkillId s,
    std::uint8_t spec,
    std::int32_t outcome,
    std::int32_t difficulty)
{
    if (Sheet *sh = g.store.get<Sheet>(h))
    {
        sh->skills.practise(
            s,
            spec,
            practice_xp(outcome, difficulty),
            g.day());
    }
}

std::string
describe(
    Game &g,
    Handle actor,
    Handle target,
    TileAbs point)
{
    std::string out;
    const Sheet *me = g.store.get<Sheet>(actor);
    if (!target)
    {
        const Location &here = g.store.place(actor);
        const Cell c = g.cell(here.grid, point);
        const TileResist &t = g.terrain_of(c);
        out = t.id;
        if (!t.description.empty())
        {
            out += ": " + t.description;
        }
        return out;
    }
    if (const Species *sp = g.species_of(target))
    {
        out = sp->name;
        if (!sp->description.empty())
        {
            out += ": " + sp->description;
        }
        // A medic sees wounds (ours: first aid 2).
        if (me && me->skills.level(skill::first_aid) >= 2)
        {
            if (const Conditions *c
                = g.store.get<Conditions>(target))
            {
                out += std::format(
                    "; injured {}, bleeding {}",
                    c->stacks(Condition::injured),
                    c->stacks(Condition::bleeding));
            }
        }
        return out;
    }
    if (const ItemType *t = g.item_of(target))
    {
        out = t->name;
        if (!t->description.empty())
        {
            out += ": " + t->description;
        }
        // A mechanic (ours: driving or piloting 3) sees a
        // part's condition.
        const Resist *r = g.store.get<Resist>(target);
        if (t->part && r && me
            && std::max(
                   me->skills.level(skill::driving),
                   me->skills.level(skill::piloting))
                   >= 3)
        {
            out += std::format(
                "; condition {} of {}{}",
                r->sdc.cur,
                r->sdc.max,
                r->broken ? ", broken" : "");
        }
    }
    return out;
}

/// Put armour on, or take it off: at once, or at an
/// activity's end.
void
finish_worn(Game &g, Handle actor, Verb verb, WorldId what)
{
    const Handle target = g.store.find(what);
    if (!target)
    {
        return;
    }
    const WorldId id = g.store.id(actor);
    g.store.move(
        target,
        held(verb == Verb::wear ? PlaceKind::worn : PlaceKind::carried, id));
}

/// Finish a first aid activity.
void
finish_first_aid(Game &g, Handle actor, WorldId patient)
{
    const Handle p = g.store.find(patient);
    const Sheet *s = g.store.get<Sheet>(actor);
    if (!p || s == nullptr)
    {
        return;
    }
    bool kit = false;
    for (const Held &x : g.store.held_by(actor))
    {
        const ItemType *t = g.item_of(x.what);
        kit = kit
              || (t && t->id.ends_with("kit.first_aid"));
    }
    const std::int32_t total
        = s->current.modifier(Attr::iq)
          + s->skills.level(skill::first_aid)
          - (kit ? 0 : 4);
    // Stopping bleeding is a trivial task (ours).
    const std::int32_t outcome
        = total - difficulty::trivial;
    treat(g, actor, p, outcome);
    practise(
        g,
        actor,
        skill::first_aid,
        0,
        outcome,
        difficulty::trivial);
}

} // namespace

Result
submit(Game &g, const Act &a)
{
    Result r;
    const ActCheck c = can(g, a);
    const Handle actor = g.store.find(a.actor);
    if (!c.ok())
    {
        r.refused = true;
        r.reason = c.reason;
        g.note(
            Event{
                0,
                EventKind::refused,
                a.actor,
                a.target,
                static_cast<std::int32_t>(a.verb),
                static_cast<std::int32_t>(c.reason),
                PoolHit::none,
                -1,
                std::string(name_of(c.reason))});
        return r;
    }
    ActorState *st = g.store.get<ActorState>(actor);
    r.cost = c.cost;
    if (a.verb != Verb::move && st)
    {
        // Any other act ends a walk's diagonal count.
        st->diagonal_used = false;
    }
    g.note(
        Event{
            0,
            EventKind::act,
            a.actor,
            a.target,
            static_cast<std::int32_t>(a.verb),
            c.cost,
            PoolHit::none,
            -1,
            {}});
    // Putting armour on or off past a turn's points: an
    // activity, done when its points are spent (Jesse,
    // 2026-12-24).
    const bool long_act = c.activity && (a.verb == Verb::wear || a.verb == Verb::take_off);
    // The act's points, whether it succeeds or fails.
    if (a.verb != Verb::first_aid && !long_act)
    {
        st->points -= c.cost;
    }
    const Handle target
        = a.target ? g.store.find(a.target) : Handle{};
    const Location here = g.store.place(actor);
    r.done = true;
    switch (a.verb)
    {
        case Verb::move:
        {
            const Step s
                = step_to(g, actor, a.param, a.param2 != 0);
            g.store.move(actor, *s.to);
            st->moved_this_turn = true;
            if (a.param >= 0 && a.param < 8
                && (a.param & 1) != 0)
            {
                st->diagonal_used = !st->diagonal_used;
            }
            if (s.to->grid != here.grid)
            {
                g.note(
                    Event{
                        0,
                        EventKind::crossed,
                        a.actor,
                        0,
                        static_cast<std::int32_t>(
                            here.grid),
                        static_cast<std::int32_t>(
                            s.to->grid),
                        PoolHit::none,
                        -1,
                        {}});
            }
            if (a.param2 != 0)
            {
                g.spend_pool(
                    actor,
                    false,
                    g.tuning.run_stamina);
            }
            break;
        }
        case Verb::wait:
            break;
        case Verb::attack:
            if (!target || !g.is_living(target))
            {
                const TileAbs at
                    = target ? g.store.place(target).cell
                             : a.point;
                const std::string name
                    = target ? (g.item_of(target)
                                    ? g.item_of(target)->name
                                    : std::string("thing"))
                      : g.cell(here.grid, at).furniture != 0
                          ? g.catalog
                                .furniture(
                                    g.cell(here.grid, at)
                                        .furniture)
                                .name
                          : g.terrain_of(g.cell(here.grid, at))
                                .name;
                const Smash sm = smash(
                    g,
                    actor,
                    g.wielded(actor),
                    target,
                    here.grid,
                    at,
                    a.maneuver);
                r.done = sm.made;
                r.text = !sm.made ? std::string()
                         : sm.broke
                             ? std::format("You smash the {}: it breaks.", name)
                         : sm.taken > 0
                             ? std::format("You smash the {}.", name)
                             : std::format(
                                   "You smash the {}: it holds.",
                                   name);
                break;
            }
            r.attacks.push_back(melee_attack(
                g,
                actor,
                g.wielded(actor),
                target,
                a.maneuver));
            r.done = r.attacks.back().tier != HitTier::miss;
            break;
        case Verb::fire:
            r.attacks = ranged_attack(
                g,
                actor,
                g.wielded(actor),
                target,
                std::max(1, a.param));
            // A hit may have moved the component tables.
            g.store.get<ActorState>(actor)->aim = 0;
            break;
        case Verb::throw_:
        {
            const Handle it = g.store.find(a.other);
            const Sheet *s = g.store.get<Sheet>(actor);
            const std::int32_t d
                = g.distance(actor, target);
            const std::int32_t total
                = s->current.modifier(Attr::dexterity)
                  + s->skills.level(skill::throwing);
            const std::int32_t diff = d / 5;
            const std::int32_t outcome = total - diff;
            const HitTier tier
                = tier_of(outcome_band(outcome));
            if (tier != HitTier::miss)
            {
                const std::int32_t dmg
                    = static_cast<std::int32_t>(
                        g.mass_g(it) / 200);
                hit_being(
                    g,
                    target,
                    pick_part(g, target),
                    Hit{DamageType::bash,
                        scaled(dmg, tier),
                        0,
                        false,
                        false},
                    tier,
                    a.actor);
            }
            g.store.move(
                it,
                g.store.place(g.store.outermost(target)));
            practise(
                g,
                actor,
                skill::throwing,
                0,
                outcome,
                diff);
            r.done = tier != HitTier::miss;
            break;
        }
        case Verb::aim:
        {
            const ItemType *t = g.item_of(g.wielded(actor));
            if (st->aim_at != a.target)
            {
                st->aim = 0;
                st->aim_at = a.target;
            }
            st->aim
                = std::min(st->aim + 1, t->ranged->aim_max);
            break;
        }
        case Verb::reload:
        {
            const Handle gun
                = target ? target : g.wielded(actor);
            const ItemType *t = g.item_of(gun);
            // A pointer fetched again after each destroy: the
            // item table swap-removes, so a spent stack's
            // destroy can move the gun's Item.
            Item *gi = g.store.get<Item>(gun);
            for (const Held &x : std::vector<Held>(
                     g.store.held_by(actor).begin(),
                     g.store.held_by(actor).end()))
            {
                const ItemType *at = g.item_of(x.what);
                if (!(at && at->ammo
                      && at->ammo->ammo_type
                             == t->ranged->ammo_type))
                {
                    continue;
                }
                Item &ammo = *g.store.get<Item>(x.what);
                if (gi->ammo != 0 && gi->ammo != ammo.kind
                    && gi->charges > 0)
                {
                    continue;
                }
                const std::uint32_t want
                    = static_cast<std::uint32_t>(
                          t->ranged->magazine)
                      - gi->charges;
                const std::uint32_t n
                    = std::min(want, ammo.count);
                gi->ammo = ammo.kind;
                gi->charges += n;
                ammo.count -= n;
                if (ammo.count == 0)
                {
                    g.store.destroy(x.what);
                    gi = g.store.get<Item>(gun);
                }
                if (gi->charges
                    >= static_cast<std::uint32_t>(
                        t->ranged->magazine))
                {
                    break;
                }
            }
            break;
        }
        case Verb::unload:
        {
            const Handle gun
                = target ? target : g.wielded(actor);
            // What the gun holds, read before the spawn, which
            // can move the item table under a reference.
            const Item gi = *g.store.get<Item>(gun);
            g.spawn_item(
                gi.ammo,
                held(PlaceKind::carried, a.actor),
                gi.charges);
            g.store.get<Item>(gun)->charges = 0;
            break;
        }
        case Verb::wield:
            g.store.move(
                target,
                held(PlaceKind::wielded, a.actor));
            break;
        case Verb::unwield:
            g.store.move(
                g.wielded(actor),
                held(PlaceKind::carried, a.actor));
            break;
        case Verb::wear:
        case Verb::take_off:
            if (long_act)
            {
                Activity act;
                act.verb = a.verb;
                act.target = a.target;
                act.remaining = c.cost - std::max(0, st->points);
                st->points = std::min(st->points, 0);
                st->activity = act;
                r.done = false;
                break;
            }
            finish_worn(g, actor, a.verb, a.target);
            break;
        case Verb::pick_up:
            g.store.move(
                target,
                held(
                    PlaceKind::carried,
                    a.other != 0 ? a.other : a.actor));
            break;
        case Verb::drop:
            g.store.move(
                target,
                g.store.place(g.store.outermost(actor)));
            break;
        case Verb::put:
            g.store.move(
                target,
                held(PlaceKind::carried, a.other));
            break;
        case Verb::take:
            g.store.move(
                target,
                held(PlaceKind::carried, a.actor));
            break;
        case Verb::open:
        case Verb::close:
        {
            const Cell cell = g.cell(here.grid, a.point);
            const TileResist &t = g.terrain_of(cell);
            g.set_cell(
                here.grid,
                a.point,
                a.verb == Verb::open ? t.opens_to
                                     : t.closes_to,
                cell.furniture);
            break;
        }
        case Verb::stance:
            st->stance = static_cast<Reaction>(
                std::clamp(a.param, 0, 4));
            break;
        case Verb::inspect:
            r.text = describe(g, actor, target, a.point);
            break;
        case Verb::peek:
        {
            const TileAbs from
                = here.cell
                  + headings[static_cast<std::size_t>(
                      a.param & 7)];
            const std::int32_t sight
                = g.senses(actor).first;
            for (const Handle o : g.store.with<Pools>())
            {
                const Location &op = g.store.place(o);
                if (o == actor || op.kind != PlaceKind::grid
                    || op.grid != here.grid)
                {
                    continue;
                }
                if (Game::steps(from, op.cell) <= sight
                    && g.line_of_sight(
                        here.grid,
                        from,
                        op.cell))
                {
                    r.seen.push_back(g.store.id(o));
                }
            }
            std::ranges::sort(r.seen);
            break;
        }
        case Verb::board:
        {
            const Vehicle *vc
                = g.store.get<Vehicle>(target);
            for (const Handle p : g.store.with<Item>())
            {
                const Location &pl = g.store.place(p);
                const ItemType *t = g.item_of(p);
                if (pl.kind == PlaceKind::installed
                    && pl.grid == vc->grid && t && t->part
                    && t->part->role == PartRole::seat
                    && !occupied(
                        g,
                        vc->grid,
                        pl.cell,
                        actor))
                {
                    g.store.move(
                        actor,
                        on_grid(vc->grid, pl.cell));
                    break;
                }
            }
            break;
        }
        case Verb::leave:
        {
            const Grid *vg = g.map.grid(here.grid);
            const TileAbs at = to_parent(*vg, here.cell);
            if (Vehicle *v = g.store.get<Vehicle>(
                    find_vehicle_on(g, here.grid));
                v && v->driver == a.actor)
            {
                v->driver = 0;
            }
            for (int h = 0; h < 8; ++h)
            {
                const TileAbs out
                    = at
                      + headings[static_cast<std::size_t>(
                          h)];
                if (g.move_cost(vg->placement.parent, out)
                        > 0
                    && !vessel_over(
                        g,
                        vg->placement.parent,
                        out)
                    && !occupied(
                        g,
                        vg->placement.parent,
                        out,
                        actor))
                {
                    g.store.move(
                        actor,
                        on_grid(vg->placement.parent, out));
                    break;
                }
            }
            break;
        }
        case Verb::drive:
        {
            Vehicle *v = g.store.get<Vehicle>(
                find_vehicle_on(g, here.grid));
            v->driver = a.actor;
            v->throttle = std::clamp(a.param, -1, 1);
            v->steer = std::clamp(a.param2, -3, 3);
            break;
        }
        case Verb::first_aid:
        {
            // An activity: it runs until its points are
            // spent, then treats.
            Activity act;
            act.verb = Verb::first_aid;
            act.target = a.target;
            act.remaining
                = c.cost - std::max(0, st->points);
            st->points = std::min(st->points, 0);
            if (act.remaining <= 0)
            {
                st->points = -act.remaining;
                finish_first_aid(g, actor, a.target);
            }
            else
            {
                st->activity = act;
                r.done = false;
            }
            break;
        }
        case Verb::order:
        {
            Mind *m = g.store.get<Mind>(target);
            if (m != nullptr)
            {
                m->order = std::pair{
                    static_cast<Verb>(std::clamp(
                        a.param,
                        0,
                        static_cast<std::int32_t>(
                            verb_count)
                            - 1)),
                    a.other};
            }
            break;
        }
    }
    return r;
}

void
begin_turn(Game &g, Handle h)
{
    ActorState *st = g.store.get<ActorState>(h);
    if (st == nullptr)
    {
        return;
    }
    const std::int32_t budget = g.budget(h);
    st->budget = budget;
    // Debt comes off; unspent points don't carry.
    st->points = budget + std::min(st->points, 0);
    st->recoil /= 2;
    if (!st->moved_this_turn)
    {
        st->diagonal_used = false;
    }
    st->moved_this_turn = false;
    st->reaction_term = 0;
    if (st->activity)
    {
        Activity &act = *st->activity;
        const std::int32_t spend = std::max(0, st->points);
        if (spend >= act.remaining)
        {
            st->points -= act.remaining;
            const Activity done = act;
            st->activity.reset();
            if (done.verb == Verb::first_aid)
            {
                finish_first_aid(g, h, done.target);
            }
            else if (done.verb == Verb::wear || done.verb == Verb::take_off)
            {
                finish_worn(g, h, done.verb, done.target);
            }
        }
        else
        {
            act.remaining -= spend;
            st->points -= spend;
        }
    }
}

void
cancel_activity(Game &g, Handle h)
{
    if (ActorState *st = g.store.get<ActorState>(h))
    {
        st->activity.reset();
    }
}

} // namespace sqgame
