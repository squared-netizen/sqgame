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
import sqgame.inventory;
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
    nowhere_to_put,
    needs_primary,
    not_sided,
    no_loadout,
};

template <>
struct Names<Reason>
{
    static constexpr std::array<std::string_view, 30> all{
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
        "nowhere to put it",
        "a two-handed item in one hand: only the primary hand",
        "not worn on a side",
        "no such loadout",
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

/// Putting it on and taking it off: the item's own time
/// when its record gives one (items.md version 2, section
/// 8), else the engine's from its size, mass and layer.
[[nodiscard]] std::int32_t
don_points(const ItemType &t)
{
    return t.armour && t.armour->don_ap > 0 ? t.armour->don_ap : wear_points(t);
}

[[nodiscard]] std::int32_t
doff_points(const ItemType &t)
{
    return t.armour && t.armour->doff_ap > 0 ? t.armour->doff_ap : wear_points(t) / 2;
}

/// Ours, placeholders: grasping an item (on top of its
/// reach), shifting a grip, turning a sided item round.
constexpr std::int32_t grasp_ap = 25;
constexpr std::int32_t shift_ap = 10;
constexpr std::int32_t regrip_ap = 10;
constexpr std::int32_t change_side_ap = 25;

/// An act that needs a free hand while both hands hold one
/// two-handed item first shifts it to one hand (items.md
/// version 2, section 6; Jesse, 2026-12-24: "some items
/// need to be wielded in two hands, but could be moved to
/// an offhand while the agents opens a door"). The item to
/// shift, or none.
[[nodiscard]] Handle
shift_for_hand(const Game &g, Handle actor)
{
    if (!free_hands(g, actor).empty())
    {
        return {};
    }
    for (const Held &x : g.store.held_by(actor))
    {
        const ItemType *t = g.item_of(x.what);
        const Item *i = g.store.get<Item>(x.what);
        if (x.how == PlaceKind::wielded && t && t->hands >= 2 && i && i->second != 255)
        {
            return x.what;
        }
    }
    return {};
}

/// The shift's points on top of an act that can be done:
/// like a step's, they may run into debt, paid next turn
/// (ours), so a door still opens in a turn.
[[nodiscard]] ActCheck
with_shift(const Game &g, Handle actor, ActCheck c)
{
    if (c.ok() && shift_for_hand(g, actor))
    {
        c.cost += shift_ap;
    }
    return c;
}

/// Shift it to the hand that works as the primary.
void
shift_to_one_hand(Game &g, Handle actor, Handle item)
{
    Item *i = g.store.get<Item>(item);
    if (i == nullptr || i->second == 255)
    {
        return;
    }
    const std::uint8_t keep
        = is_primary(g, actor, g.store.place(item).slot) ? g.store.place(item).slot : i->second;
    g.store.move(item, held(PlaceKind::wielded, g.store.id(actor), keep));
    g.store.get<Item>(item)->second = 255;
}

/// Where a wield puts it: a hand, a second hand, its cost.
struct WieldPlan
{
    Reason reason = Reason::none;
    std::int32_t hand = -1;
    std::uint8_t second = 255;
    std::int32_t cost = 0;
};

/// `want`: the hand (-1: the primary if free, else any);
/// `grip`: 0 the item's own (both hands for a two-handed
/// one when two are free), 1 one hand, 2 both hands.
[[nodiscard]] WieldPlan
wield_plan(
    const Game &g,
    Handle actor,
    Handle item,
    std::int32_t want,
    std::int32_t grip)
{
    WieldPlan out;
    const ItemType *t = g.item_of(item);
    if (t == nullptr || !holds(g, actor, item))
    {
        out.reason = Reason::not_holding;
        return out;
    }
    const std::vector<std::int32_t> hands = g.hand_parts(actor);
    if (hands.empty())
    {
        out.reason = Reason::no_free_hand;
        return out;
    }
    const bool already = g.store.place(item).kind == PlaceKind::wielded
                         && g.store.place(item).holder == g.store.id(actor);
    // Free: holds nothing, or holds this item.
    std::vector<std::int32_t> free;
    for (const std::int32_t h : hands)
    {
        const Handle in = g.in_hand(actor, h);
        if (!in || in == item)
        {
            free.push_back(h);
        }
    }
    std::ranges::stable_sort(free, {}, [&](std::int32_t h) { return is_primary(g, actor, h) ? 0 : 1; });
    const bool two = t->hands >= 2;
    if (want >= 0)
    {
        if (std::ranges::find(free, want) == free.end())
        {
            out.reason = Reason::no_free_hand;
            return out;
        }
        out.hand = want;
    }
    else if (!free.empty())
    {
        out.hand = free.front();
    }
    else
    {
        out.reason = Reason::no_free_hand;
        return out;
    }
    const bool both = grip == 2 || (grip == 0 && two);
    if (both)
    {
        for (const std::int32_t h : free)
        {
            if (h != out.hand)
            {
                out.second = static_cast<std::uint8_t>(h);
                break;
            }
        }
        if (out.second == 255 && (grip == 2 || !two))
        {
            out.reason = Reason::no_free_hand;
            return out;
        }
    }
    if (two && out.second == 255 && !is_primary(g, actor, out.hand))
    {
        // Jesse, 2026-12-24: "be used with only the primary".
        out.reason = Reason::needs_primary;
        return out;
    }
    out.cost = already ? regrip_ap : reach_out(g, actor, item) + grasp_ap;
    return out;
}

/// The moves of putting on `item` on side `side`, with
/// what is worn over it taken off first and put back on
/// after (items.md version 2, section 8; Jesse,
/// 2026-12-24: "Game handles it").
struct WearPlan
{
    Reason reason = Reason::none;
    std::vector<PlanStep> steps;
    std::int32_t cost = 0;
};

/// At the actor's own feet: a layer taken off with nowhere
/// to put it lies there, and goes back on from there.
[[nodiscard]] bool
at_feet(const Game &g, Handle actor, Handle item)
{
    const Location &p = g.store.place(item);
    const Location &me = g.store.place(g.store.outermost(actor));
    return g.store.alive(item) && p.kind == PlaceKind::grid && me.kind == PlaceKind::grid
           && p.grid == me.grid && p.cell == me.cell;
}

[[nodiscard]] WearPlan
wear_plan(const Game &g, Handle actor, Handle item, std::int32_t side)
{
    WearPlan out;
    const ItemType *t = g.item_of(item);
    if (t == nullptr || !t->armour || !(holds(g, actor, item) || at_feet(g, actor, item))
        || g.store.place(item).kind == PlaceKind::worn)
    {
        out.reason = Reason::not_holding;
        return out;
    }
    const BodyPlan *plan = g.plan_of(actor);
    if (side != 0 && !t->armour->sided)
    {
        out.reason = Reason::not_sided;
        return out;
    }
    std::vector<std::int32_t> parts;
    for (const std::string &p : t->armour->covers)
    {
        std::int32_t k = plan == nullptr ? -1 : plan->part(p);
        if (k >= 0 && side == 1)
        {
            k = plan->parts[static_cast<std::size_t>(k)].pair;
        }
        if (k < 0)
        {
            out.reason = Reason::doesnt_fit;
            return out;
        }
        parts.push_back(k);
    }
    std::vector<std::pair<WornLayer, Handle>> over;
    for (const Held &x : g.store.held_by(actor))
    {
        const ItemType *o = g.item_of(x.what);
        if (x.how != PlaceKind::worn || o == nullptr || !o->armour)
        {
            continue;
        }
        const std::vector<std::int32_t> theirs = covered_parts(g, actor, x.what);
        const bool shared = std::ranges::any_of(parts, [&](std::int32_t k) { return std::ranges::contains(theirs, k); });
        if (!shared)
        {
            continue;
        }
        if (o->armour->layer == t->armour->layer)
        {
            out.reason = Reason::layer_taken;
            return out;
        }
        if (o->armour->layer > t->armour->layer)
        {
            over.emplace_back(o->armour->layer, x.what);
        }
    }
    // Outermost off first, back on innermost first.
    std::ranges::sort(over, std::greater<>{}, [](const auto &p) { return p.first; });
    const WorldId me = g.store.id(actor);
    out.cost = at_feet(g, actor, item) ? handling_ap(*t, false) : reach_out(g, actor, item);
    for (const auto &[layer, o] : over)
    {
        PlanStep st;
        st.verb = Verb::take_off;
        st.item = g.store.id(o);
        st.cost = doff_points(*g.item_of(o));
        out.steps.push_back(st);
    }
    PlanStep on;
    on.verb = Verb::wear;
    on.item = g.store.id(item);
    on.to = held(PlaceKind::worn, me, static_cast<std::uint8_t>(side));
    on.cost = don_points(*t) + out.cost;
    out.steps.push_back(on);
    for (auto it = over.rbegin(); it != over.rend(); ++it)
    {
        PlanStep st;
        st.verb = Verb::wear;
        st.item = g.store.id(it->second);
        st.to = g.store.place(it->second);
        st.cost = don_points(*g.item_of(it->second));
        out.steps.push_back(st);
    }
    out.cost = 0;
    for (const PlanStep &st : out.steps)
    {
        out.cost += st.cost;
    }
    return out;
}

/// Where a taken-off or put-away item goes: the best
/// pocket, else a free hand, else the ground (ours).
[[nodiscard]] Location
away_place(const Game &g, Handle actor, Handle item)
{
    if (const std::optional<Spot> s = stow_spot(g, actor, item))
    {
        return s->to;
    }
    return g.store.place(g.store.outermost(actor));
}

/// The moves of a loadout's switch (items.md version 2,
/// section 9): what the hands hold now and the loadout
/// doesn't goes away, then each of its items to its hand.
struct LoadoutPlan
{
    Reason reason = Reason::none;
    std::vector<PlanStep> steps;
    std::int32_t cost = 0;
    /// items gone, skipped
    std::vector<WorldId> missing;
};

[[nodiscard]] LoadoutPlan
loadout_plan(const Game &g, Handle actor, std::int32_t index)
{
    LoadoutPlan out;
    const Hands *hs = g.store.get<Hands>(actor);
    if (hs == nullptr || index < 0 || static_cast<std::size_t>(index) >= hs->loadouts.size())
    {
        out.reason = Reason::no_loadout;
        return out;
    }
    const Loadout &l = hs->loadouts[static_cast<std::size_t>(index)];
    const WorldId me = g.store.id(actor);
    const auto wanted = [&](WorldId id)
    { return std::ranges::any_of(l.hands, [&](const LoadoutHand &e) { return e.item == id; }); };
    for (const Held &x : g.store.held_by(actor))
    {
        if (x.how != PlaceKind::wielded || wanted(g.store.id(x.what)))
        {
            continue;
        }
        PlanStep st;
        st.verb = Verb::unwield;
        st.item = g.store.id(x.what);
        std::optional<Location> to;
        for (const LoadoutHome &home : l.put_away)
        {
            const Handle c = g.store.find(home.holder);
            if (home.item == st.item && c && fits_pocket(g, c, home.pocket, x.what))
            {
                to = held(PlaceKind::carried, home.holder, home.pocket);
            }
        }
        if (!to)
        {
            const std::vector<Spot> spots = spots_for(g, actor, x.what, true, false);
            if (spots.empty())
            {
                out.reason = Reason::nowhere_to_put;
                return out;
            }
            to = spots.front().to;
        }
        st.to = *to;
        st.cost = std::max(regrip_ap, reach_in(g, actor, *to));
        out.steps.push_back(st);
    }
    const std::vector<std::int32_t> hands = g.hand_parts(actor);
    for (const LoadoutHand &e : l.hands)
    {
        const Handle it = g.store.find(e.item);
        if (!it || !holds(g, actor, it) || !std::ranges::contains(hands, e.hand))
        {
            out.missing.push_back(e.item);
            continue;
        }
        const Item *i = g.store.get<Item>(it);
        std::uint8_t second = 255;
        if (e.both)
        {
            for (const std::int32_t h : hands)
            {
                if (h != e.hand && !std::ranges::any_of(l.hands, [&](const LoadoutHand &o) { return o.hand == h; }))
                {
                    second = static_cast<std::uint8_t>(h);
                    break;
                }
            }
        }
        const Location &p = g.store.place(it);
        if (p.kind == PlaceKind::wielded && p.slot == e.hand && i->second == second)
        {
            continue;
        }
        PlanStep st;
        st.verb = Verb::wield;
        st.item = e.item;
        st.to = held(PlaceKind::wielded, me, e.hand);
        st.second = second;
        st.cost = p.kind == PlaceKind::wielded ? regrip_ap : reach_out(g, actor, it) + grasp_ap;
        out.steps.push_back(st);
    }
    for (const PlanStep &st : out.steps)
    {
        out.cost += st.cost;
    }
    return out;
}

/// Do one planned move; false when it can't be done now
/// (the item gone, its place taken), and it is skipped.
bool
apply_step(Game &g, Handle actor, const PlanStep &st)
{
    const Handle it = g.store.find(st.item);
    if (!it || !(holds(g, actor, it) || (st.verb == Verb::wear && at_feet(g, actor, it))))
    {
        return false;
    }
    switch (st.verb)
    {
        case Verb::take_off:
            g.store.move(it, away_place(g, actor, it));
            return true;
        case Verb::wear:
            g.store.move(it, st.to);
            return true;
        case Verb::wield:
        {
            const Handle in = g.in_hand(actor, st.to.slot);
            if (in && in != it)
            {
                return false;
            }
            g.store.move(it, st.to);
            if (Item *i = g.store.get<Item>(it))
            {
                i->second = st.second;
            }
            return true;
        }
        default:
        {
            if (st.to.kind == PlaceKind::carried)
            {
                const Handle c = g.store.find(st.to.holder);
                if (!c || !fits_pocket(g, c, st.to.slot, it))
                {
                    g.store.move(it, away_place(g, actor, it));
                    return true;
                }
            }
            g.store.move(it, st.to);
            return true;
        }
    }
}

/// The plan's moves whose points have been spent.
void
advance_plan(Game &g, Handle actor, Activity &act)
{
    std::int32_t total = 0;
    for (const PlanStep &st : act.plan)
    {
        total += st.cost;
    }
    const std::int32_t spent = total - act.remaining;
    std::int32_t upto = 0;
    for (std::size_t k = 0; k < act.plan.size(); ++k)
    {
        upto += act.plan[k].cost;
        if (k >= act.done && upto <= spent)
        {
            apply_step(g, actor, act.plan[k]);
            act.done = static_cast<std::uint8_t>(k + 1);
        }
    }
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
            // The striking hand's weapon, or its own blow
            // (items.md version 2, section 6).
            const Handle w = a.maneuver.hand >= 0
                                 ? g.in_hand(actor, a.maneuver.hand)
                                 : g.wielded(actor);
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
            const ItemType *wt = g.item_of(w);
            const GripTerms terms = wt && wt->melee && m == &*wt->melee
                                        ? grip_terms(g, actor, w)
                                        : GripTerms{};
            const std::int32_t reach = std::max(1, m->reach - terms.reach);
            const std::int32_t cost = terms.ap(m->ap_cost);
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
                    || Game::steps(at, here.cell) > reach)
                {
                    return refuse(
                        CheckKind::blocked_by_need,
                        Reason::out_of_reach);
                }
                return with_points(g, actor, cost);
            }
            if (g.awareness(actor, target)
                < Game::Awareness::knows_where)
            {
                return refuse(
                    CheckKind::blocked_by_need,
                    Reason::cant_see_target);
            }
            if (g.distance(actor, target) > reach)
            {
                return refuse(
                    CheckKind::blocked_by_need,
                    Reason::out_of_reach);
            }
            return with_points(g, actor, cost);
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
                grip_terms(g, actor, gun).ap(t->ranged->ap_cost) * std::max(1, a.param));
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
            for (const auto &[h, depth] : possessions(g, actor))
            {
                const Held x{h, PlaceKind::carried, 0};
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
            // param: the hand + 1 (0: the primary if free);
            // param2: the grip (0 the item's own, 1 one hand,
            // 2 both hands).
            const WieldPlan w = wield_plan(g, actor, target, a.param - 1, a.param2);
            if (w.reason != Reason::none)
            {
                return refuse(CheckKind::blocked_by_need, w.reason);
            }
            return with_points(g, actor, w.cost);
        }
        case Verb::unwield:
        {
            // Put away: the best pocket (items.md version 2,
            // section 4), never another hand.
            const Handle it = target ? target : g.wielded(actor);
            if (!it || g.store.place(it).kind != PlaceKind::wielded
                || g.store.place(it).holder != a.actor)
            {
                return refuse(CheckKind::blocked_by_need, Reason::not_holding);
            }
            const std::vector<Spot> spots = spots_for(g, actor, it, true, false);
            if (spots.empty())
            {
                return refuse(CheckKind::blocked_by_need, Reason::nowhere_to_put);
            }
            return with_points(g, actor, std::max(regrip_ap, spots.front().reach));
        }
        case Verb::wear:
        {
            const WearPlan w = wear_plan(g, actor, target, a.param);
            if (w.reason != Reason::none)
            {
                return refuse(CheckKind::blocked_by_need, w.reason);
            }
            return with_points(g, actor, w.cost);
        }
        case Verb::take_off:
        {
            if (!target || g.store.place(target).kind != PlaceKind::worn
                || g.store.place(target).holder != a.actor)
            {
                return refuse(CheckKind::blocked_by_need, Reason::not_holding);
            }
            const ItemType *t = g.item_of(target);
            const std::optional<Spot> to = stow_spot(g, actor, target);
            return with_points(g, actor, (t ? doff_points(*t) : 100) + (to ? to->reach : 0));
        }
        case Verb::change_side:
        {
            const ItemType *t = g.item_of(target);
            if (!target || g.store.place(target).kind != PlaceKind::worn
                || g.store.place(target).holder != a.actor || t == nullptr || !t->armour)
            {
                return refuse(CheckKind::blocked_by_need, Reason::not_holding);
            }
            if (!t->armour->sided)
            {
                return refuse(CheckKind::blocked_by_need, Reason::not_sided);
            }
            const BodyPlan *plan = g.plan_of(actor);
            const bool other = g.store.place(target).slot == 0;
            for (const std::string &c : t->armour->covers)
            {
                const std::int32_t k = plan ? plan->part(c) : -1;
                if (k < 0 || (other && plan->parts[static_cast<std::size_t>(k)].pair < 0))
                {
                    return refuse(CheckKind::blocked_by_need, Reason::doesnt_fit);
                }
            }
            return with_points(g, actor, change_side_ap);
        }
        case Verb::regrip:
        {
            // Into both hands (param2 0 or 2), or down to one
            // (param2 1).
            if (!target || g.store.place(target).kind != PlaceKind::wielded
                || g.store.place(target).holder != a.actor)
            {
                return refuse(CheckKind::blocked_by_need, Reason::not_holding);
            }
            const Item *i = g.store.get<Item>(target);
            if (a.param2 == 1)
            {
                if (i->second == 255)
                {
                    return refuse(CheckKind::blocked_by_need, Reason::not_holding);
                }
                const ItemType *t = g.item_of(target);
                if (t && t->hands >= 2 && !is_primary(g, actor, g.store.place(target).slot)
                    && !is_primary(g, actor, i->second))
                {
                    return refuse(CheckKind::blocked_by_need, Reason::needs_primary);
                }
                return with_points(g, actor, regrip_ap);
            }
            if (i->second != 255)
            {
                return refuse(CheckKind::blocked_by_need, Reason::not_holding);
            }
            if (free_hands(g, actor).empty())
            {
                return refuse(CheckKind::blocked_by_need, Reason::no_free_hand);
            }
            return with_points(g, actor, regrip_ap);
        }
        case Verb::switch_loadout:
        {
            const LoadoutPlan l = loadout_plan(g, actor, a.param);
            if (l.reason != Reason::none)
            {
                return refuse(CheckKind::blocked_by_need, l.reason);
            }
            return with_points(g, actor, std::max(1, l.cost));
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
            // Where it goes: the pocket named (other, param:
            // the pocket + 1, 0 the first that fits), else
            // best fit, else a free hand (items.md version 2,
            // section 4; Jesse, 2026-12-24: "Best fit").
            std::int32_t reach = 0;
            if (a.other != 0)
            {
                const Handle bag = g.store.find(a.other);
                const ItemType *bt = g.item_of(bag);
                std::int32_t pocket = a.param - 1;
                if (pocket < 0 && bt)
                {
                    for (std::size_t k = 0; k < bt->pockets.size() && pocket < 0; ++k)
                    {
                        if (fits_pocket(g, bag, static_cast<std::int32_t>(k), target))
                        {
                            pocket = static_cast<std::int32_t>(k);
                        }
                    }
                }
                if (!holds(g, actor, bag) || !fits_pocket(g, bag, pocket, target))
                {
                    return refuse(
                        CheckKind::blocked_by_need,
                        Reason::pocket_full);
                }
                reach = pocket_reach(g, actor, bag, pocket);
            }
            else
            {
                const std::optional<Spot> to = stow_spot(g, actor, target);
                if (!to)
                {
                    return refuse(CheckKind::blocked_by_need, Reason::nowhere_to_put);
                }
                reach = to->reach;
            }
            return with_shift(
                g,
                actor,
                // Hands full costs more, unless the shift frees
                // one (its own points, then).
                with_points(
                    g,
                    actor,
                    handling_ap(*g.item_of(target), free_hands(g, actor).empty() && !shift_for_hand(g, actor))
                        + reach));
        }
        case Verb::drop:
            if (!holds(g, actor, target))
            {
                return refuse(
                    CheckKind::blocked_by_need,
                    Reason::not_holding);
            }
            return with_points(g, actor, 25 + reach_out(g, actor, target));
        case Verb::put:
        case Verb::move_to:
        {
            // put: into a container (other), pocket param - 1
            // (0: the first that fits); move_to: to a holder's
            // pocket or, with param2 1, a hand (param - 1). The
            // player's own act: limits, not rules.
            const Handle into = g.store.find(a.other);
            const bool from_ground
                = a.verb == Verb::move_to && target
                  && g.store.place(target).kind == PlaceKind::grid;
            if (!target || !g.store.alive(into)
                || (!holds(g, actor, target) && !from_ground))
            {
                return refuse(
                    CheckKind::blocked_by_need,
                    Reason::not_holding);
            }
            std::int32_t extra = 0;
            if (from_ground)
            {
                const Location &tp = g.store.place(target);
                if (tp.grid != here.grid || tp.cell.z != here.cell.z
                    || Game::steps(tp.cell, here.cell) > 1)
                {
                    return refuse(CheckKind::blocked_by_need, Reason::out_of_reach);
                }
                extra = handling_ap(*g.item_of(target), free_hands(g, actor).empty());
            }
            if (a.verb == Verb::move_to && a.param2 == 1)
            {
                if (into != actor)
                {
                    return refuse(CheckKind::blocked_by_need, Reason::out_of_reach);
                }
                if (from_ground)
                {
                    const std::vector<std::int32_t> f = free_hands(g, actor);
                    const std::int32_t want = a.param - 1;
                    if (f.empty() || (want >= 0 && !std::ranges::contains(f, want)))
                    {
                        return refuse(CheckKind::blocked_by_need, Reason::no_free_hand);
                    }
                    return with_points(g, actor, extra);
                }
                const WieldPlan w = wield_plan(g, actor, target, a.param - 1, 1);
                if (w.reason != Reason::none)
                {
                    return refuse(CheckKind::blocked_by_need, w.reason);
                }
                return with_points(g, actor, w.cost);
            }
            const bool near_bag
                = holds(g, actor, into)
                  || (g.store.place(g.store.outermost(into)).kind == PlaceKind::grid
                      && g.store.place(g.store.outermost(into)).grid == here.grid
                      && Game::steps(g.store.place(g.store.outermost(into)).cell, here.cell) <= 1);
            if (!near_bag)
            {
                return refuse(
                    CheckKind::blocked_by_need,
                    Reason::out_of_reach);
            }
            const ItemType *bt = g.item_of(into);
            if (bt == nullptr || bt->pockets.empty() || target == into)
            {
                return refuse(CheckKind::blocked_by_need, Reason::doesnt_fit);
            }
            std::int32_t pocket = a.param - 1;
            for (std::size_t k = 0; k < bt->pockets.size() && pocket < 0; ++k)
            {
                if (fits_pocket(g, into, static_cast<std::int32_t>(k), target))
                {
                    pocket = static_cast<std::int32_t>(k);
                }
            }
            if (pocket < 0)
            {
                return refuse(CheckKind::blocked_by_need, Reason::pocket_full);
            }
            if (!fits_pocket(g, into, pocket, target))
            {
                // A cycle or a limit.
                return refuse(
                    CheckKind::blocked_by_need,
                    pocket_fill(g, into, pocket).items > 0 ? Reason::pocket_full : Reason::doesnt_fit);
            }
            const std::int32_t in = holds(g, actor, into) ? pocket_reach(g, actor, into, pocket) : 25;
            return with_points(g, actor, extra + reach_out(g, actor, target) + in);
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
            const bool mine = holds(g, actor, bag);
            const bool near
                = mine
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
            // Out to the best pocket that isn't the one it is
            // in, else a free hand.
            const std::optional<Spot> to = stow_spot(g, actor, target, g.store.place(target));
            if (!to)
            {
                return refuse(CheckKind::blocked_by_need, Reason::nowhere_to_put);
            }
            const std::int32_t out = mine ? reach_out(g, actor, target) : 25;
            return with_shift(g, actor, with_points(g, actor, out + to->reach));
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
            // A rifle in both hands shifts to one first.
            return with_shift(g, actor, with_points(g, actor, 100));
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
            if (g.hand_parts(actor).empty())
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
        verb == Verb::wear ? held(PlaceKind::worn, id) : away_place(g, actor, target));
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
    const bool long_act = c.activity
                          && (a.verb == Verb::wear || a.verb == Verb::take_off
                              || a.verb == Verb::switch_loadout);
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
        {
            const Handle weapon = a.maneuver.hand >= 0
                                      ? g.in_hand(actor, a.maneuver.hand)
                                      : g.wielded(actor);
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
                    weapon,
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
                weapon,
                target,
                a.maneuver));
            r.done = r.attacks.back().tier != HitTier::miss;
            break;
        }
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
            // Ammunition anywhere on the actor, in any pocket.
            std::vector<Held> stacks;
            for (const auto &[h, depth] : possessions(g, actor))
            {
                stacks.push_back(Held{h, PlaceKind::carried, 0});
            }
            for (const Held &x : stacks)
            {
                if (!g.store.alive(x.what))
                {
                    continue;
                }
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
            // The rounds out to a pocket by best fit, else a
            // hand, else the ground.
            const Location ground = g.store.place(g.store.outermost(actor));
            const Handle rounds = g.spawn_item(gi.ammo, ground, gi.charges);
            g.store.move(rounds, away_place(g, actor, rounds));
            g.store.get<Item>(gun)->charges = 0;
            break;
        }
        case Verb::wield:
        {
            const WieldPlan w = wield_plan(g, actor, target, a.param - 1, a.param2);
            g.store.move(target, held(PlaceKind::wielded, a.actor, static_cast<std::uint8_t>(w.hand)));
            g.store.get<Item>(target)->second = w.second;
            break;
        }
        case Verb::unwield:
        {
            const Handle it = target ? target : g.wielded(actor);
            const std::vector<Spot> spots = spots_for(g, actor, it, true, false);
            g.store.move(it, spots.front().to);
            r.text = std::format("You put the {} in {}.", g.item_of(it)->name,
                                 place_name(g, actor, spots.front().to));
            break;
        }
        case Verb::regrip:
        {
            Item *i = g.store.get<Item>(target);
            if (a.param2 == 1)
            {
                shift_to_one_hand(g, actor, target);
            }
            else
            {
                i->second = static_cast<std::uint8_t>(free_hands(g, actor).front());
            }
            break;
        }
        case Verb::change_side:
        {
            Location p = g.store.place(target);
            p.slot = p.slot == 0 ? 1 : 0;
            g.store.move(target, p);
            break;
        }
        case Verb::wear:
        case Verb::take_off:
        case Verb::switch_loadout:
        {
            // A plan of moves: at once when the points are
            // there, else an activity done as they are spent.
            std::vector<PlanStep> plan;
            if (a.verb == Verb::wear)
            {
                plan = wear_plan(g, actor, target, a.param).steps;
            }
            else if (a.verb == Verb::take_off)
            {
                PlanStep off;
                off.verb = Verb::take_off;
                off.item = a.target;
                off.cost = c.cost;
                plan.push_back(off);
            }
            else
            {
                const LoadoutPlan l = loadout_plan(g, actor, a.param);
                plan = l.steps;
                for (const WorldId gone : l.missing)
                {
                    r.text += std::format("{}#{} is gone: skipped.", r.text.empty() ? "" : " ", gone);
                }
            }
            if (long_act)
            {
                Activity act;
                act.verb = a.verb;
                act.target = a.target;
                act.remaining = c.cost - std::max(0, st->points);
                act.plan = std::move(plan);
                st->points = std::min(st->points, 0);
                advance_plan(g, actor, act);
                st->activity = std::move(act);
                r.done = false;
                break;
            }
            for (const PlanStep &step : plan)
            {
                apply_step(g, actor, step);
            }
            break;
        }
        case Verb::pick_up:
        {
            if (const Handle sh = shift_for_hand(g, actor))
            {
                shift_to_one_hand(g, actor, sh);
            }
            Location to;
            if (a.other != 0)
            {
                const Handle bag = g.store.find(a.other);
                const ItemType *bt = g.item_of(bag);
                std::int32_t pocket = a.param - 1;
                for (std::size_t k = 0; bt && k < bt->pockets.size() && pocket < 0; ++k)
                {
                    if (fits_pocket(g, bag, static_cast<std::int32_t>(k), target))
                    {
                        pocket = static_cast<std::int32_t>(k);
                    }
                }
                to = held(PlaceKind::carried, a.other, static_cast<std::uint8_t>(pocket));
            }
            else
            {
                to = stow_spot(g, actor, target)->to;
            }
            g.store.move(target, to);
            r.text = std::format("You put the {} in {}.", g.item_of(target)->name,
                                 place_name(g, actor, to));
            break;
        }
        case Verb::drop:
            g.store.move(
                target,
                g.store.place(g.store.outermost(actor)));
            break;
        case Verb::put:
        case Verb::move_to:
        {
            const Handle into = g.store.find(a.other);
            if (a.verb == Verb::move_to && a.param2 == 1)
            {
                if (g.store.place(target).kind == PlaceKind::grid)
                {
                    const std::vector<std::int32_t> f = free_hands(g, actor);
                    const std::int32_t hand = a.param > 0 ? a.param - 1 : f.front();
                    g.store.move(target, held(PlaceKind::wielded, a.actor, static_cast<std::uint8_t>(hand)));
                }
                else
                {
                    const WieldPlan w = wield_plan(g, actor, target, a.param - 1, 1);
                    g.store.move(target, held(PlaceKind::wielded, a.actor, static_cast<std::uint8_t>(w.hand)));
                }
                r.text = std::format("You hold the {} in {}.", g.item_of(target)->name,
                                     place_name(g, actor, g.store.place(target)));
                break;
            }
            const ItemType *bt = g.item_of(into);
            std::int32_t pocket = a.param - 1;
            for (std::size_t k = 0; k < bt->pockets.size() && pocket < 0; ++k)
            {
                if (fits_pocket(g, into, static_cast<std::int32_t>(k), target))
                {
                    pocket = static_cast<std::int32_t>(k);
                }
            }
            const Location to = held(PlaceKind::carried, a.other, static_cast<std::uint8_t>(pocket));
            g.store.move(target, to);
            r.text = holds(g, actor, into)
                         ? std::format("You put the {} in {}.", g.item_of(target)->name, place_name(g, actor, to))
                         : std::format("You put the {} in the {}.", g.item_of(target)->name, bt->name);
            break;
        }
        case Verb::take:
        {
            if (const Handle sh = shift_for_hand(g, actor))
            {
                shift_to_one_hand(g, actor, sh);
            }
            const Spot to = *stow_spot(g, actor, target, g.store.place(target));
            g.store.move(target, to.to);
            r.text = std::format("You put the {} in {}.", g.item_of(target)->name,
                                 place_name(g, actor, to.to));
            break;
        }
        case Verb::open:
        case Verb::close:
        {
            // A two-handed item in both hands shifts to one,
            // and stays there until a regrip: a trap that
            // fires now meets the one-handed grip (Jesse,
            // 2026-12-24).
            if (const Handle sh = shift_for_hand(g, actor))
            {
                shift_to_one_hand(g, actor, sh);
            }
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
    if (st->activity && !st->activity->plan.empty())
    {
        // A planned activity: its moves as their points are
        // spent.
        Activity &act = *st->activity;
        const std::int32_t spend = std::min(std::max(0, st->points), act.remaining);
        act.remaining -= spend;
        st->points -= spend;
        advance_plan(g, h, act);
        if (act.remaining <= 0)
        {
            st->activity.reset();
        }
    }
    else if (st->activity)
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
