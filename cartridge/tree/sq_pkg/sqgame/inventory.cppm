// sqgame.inventory: where a being's things are (items.md
// version 2): hands and grips, pockets by number and
// their rules, best fit, reach time, encumbrance, and the
// one-place rule (design note 8: every item is on a grid,
// in a pocket, worn or held).
//
// Jesse, 2026-12-24: "the way items work will need to be
// tuned as we get to the appropriate sprint." Every
// number here is a placeholder.

export module sqgame.inventory;

import std;
import sqgame.catalog;
import sqgame.entities;
import sqgame.game;
import sqgame.lists;

export namespace sqgame
{

/// How an item sits in the hands (items.md version 2,
/// section 6).
enum class Grip : std::uint8_t
{
    none,
    /// a one-handed item in one hand
    one_hand,
    /// a two-handed item, or a one-handed one held in both
    both_hands,
    /// a two-handed item in one hand
    two_in_one,
};

[[nodiscard]] std::string_view
grip_name(Grip g) noexcept;

/// What a grip and a hand do to an item's use, as integer
/// terms (items.md version 2, section 6).
struct GripTerms
{
    std::int32_t accuracy = 0;
    /// percent added to its AP
    std::int32_t ap_pct = 0;
    /// AP added
    std::int32_t ap_add = 0;
    /// reach and range increment lost (tiles)
    std::int32_t reach = 0;
    std::int32_t range = 0;
    /// held in the off hand without what cancels it
    bool off_hand = false;

    /// `ap` with these terms.
    [[nodiscard]] std::int32_t
    ap(std::int32_t base) const noexcept
    {
        return std::max(1, base * (100 + ap_pct) / 100 + ap_add);
    }
};

/// The hand an item is held in (-1: not held).
[[nodiscard]] std::int32_t
hand_of(const Game &g, Handle item);

[[nodiscard]] Grip
grip_of(const Game &g, Handle item);

/// A hand that works as the primary (the primary, or any
/// hand of an ambidextrous being).
[[nodiscard]] bool
is_primary(const Game &g, Handle being, std::int32_t part);

/// Its working hands that hold nothing, primary first.
[[nodiscard]] std::vector<std::int32_t>
free_hands(const Game &g, Handle being);

[[nodiscard]] GripTerms
grip_terms(const Game &g, Handle being, Handle item);

/// One pocket's contents.
struct PocketFill
{
    std::int64_t volume = 0;
    std::int64_t weight = 0;
    std::int32_t items = 0;
};

[[nodiscard]] PocketFill
pocket_fill(const Game &g, Handle container, std::int32_t pocket);

/// `item` fits pocket `pocket` of `container` by the
/// pocket's limits (not its rules).
[[nodiscard]] bool
fits_pocket(
    const Game &g,
    Handle container,
    std::int32_t pocket,
    Handle item);

/// A pocket's rules (defaults when none are set).
[[nodiscard]] PocketRule
rule_of(const Game &g, Handle container, std::int32_t pocket);

/// The rules let the engine put `item` there on its own.
[[nodiscard]] bool
rules_allow(
    const Game &g,
    Handle container,
    std::int32_t pocket,
    Handle item);

/// A place an item can go: a pocket or a hand.
struct Spot
{
    Location to;
    /// action points to put it there
    std::int32_t reach = 0;
    /// room left after it goes in (millilitres; a hand: 0)
    std::int64_t room_ml = 0;
    std::int32_t priority = 0;
    /// "left trouser pocket", "right hand"
    std::string name;
};

/// Every pocket and free hand `item` fits, best fit first
/// (items.md version 2, section 4): highest priority, then
/// lowest reach, then least room left, then lowest pocket
/// number. With `rules`, pockets the rules close are left
/// out (the engine's own choice); without, only the
/// limits count (the player's Move to). `skip` leaves out
/// one pocket (the one it is in).
[[nodiscard]] std::vector<Spot>
spots_for(
    const Game &g,
    Handle being,
    Handle item,
    bool rules,
    bool hands = true,
    std::optional<Location> skip = std::nullopt);

/// Where the engine puts `item` away: the best pocket,
/// else a free hand, else none.
[[nodiscard]] std::optional<Spot>
stow_spot(
    const Game &g,
    Handle being,
    Handle item,
    std::optional<Location> skip = std::nullopt);

/// Handling an item, in action points (verbs.md; CDDA's
/// handling cost for our one-second turn, with its mass).
/// Jesse, 2026-12-24: "picking up an item should take
/// reasonable time based on its size, weight, and maybe
/// flags like slippery, extremely small, etc. So picking
/// up a pipe should take less than turn." A pipe is 67.
[[nodiscard]] std::int32_t
handling_ap(const ItemType &t, bool hands_full);

/// Reaching into or out of pocket `pocket` of `container`
/// (items.md version 2, section 5): the pocket's reach, 25
/// for each container outside it carried and not worn,
/// the hands' encumbrance. A hand or the ground: 0.
[[nodiscard]] std::int32_t
pocket_reach(
    const Game &g,
    Handle being,
    Handle container,
    std::int32_t pocket);

/// Reaching an item where it is now (0 in a hand).
[[nodiscard]] std::int32_t
reach_out(const Game &g, Handle being, Handle item);

/// Reaching the place `to` (0 for a hand).
[[nodiscard]] std::int32_t
reach_in(const Game &g, Handle being, const Location &to);

/// Everything a being has, held, worn or inside them, as
/// (item, depth: 0 held or worn, 1 in their pockets, ...).
[[nodiscard]] std::vector<std::pair<Handle, std::int32_t>>
possessions(const Game &g, Handle being);

/// The part indices a worn item covers on its wearer,
/// with its side (items.md version 2, section 8).
[[nodiscard]] std::vector<std::int32_t>
covered_parts(const Game &g, Handle wearer, Handle item);

/// Encumbrance on part `part`: worn armour's, and worn
/// pockets' contents by volume (items.md version 2,
/// section 8: 1 per litre at 1000 per-mille).
[[nodiscard]] std::int32_t
encumbrance(const Game &g, Handle being, std::int32_t part);

/// The hands' encumbrance (the sum over its hands).
[[nodiscard]] std::int32_t
hand_encumbrance(const Game &g, Handle being);

/// A pocket's or hand's name for a message: "the sheath
/// of your belt", "your right hand".
[[nodiscard]] std::string
place_name(const Game &g, Handle being, const Location &at);

/// A lost hand drops what it held (Caves of Qud's rule);
/// an item held in both falls back to one hand if the
/// other still works (items.md version 2, section 6).
void
settle_hands(Game &g, Handle being, std::vector<std::string> *log = nullptr);

/// The one-place rule on load (items.md version 2,
/// section 12): an item a being carries loose moves to the
/// best pocket, else a free hand, else the ground at the
/// being's cell. How many moved.
std::int32_t
settle_loose(Game &g, std::vector<std::string> *log = nullptr);

} // namespace sqgame

namespace sqgame
{

std::string_view
grip_name(Grip g) noexcept
{
    switch (g)
    {
        case Grip::one_hand:
            return "one hand";
        case Grip::both_hands:
            return "both hands";
        case Grip::two_in_one:
            return "two-handed in one";
        case Grip::none:
            break;
    }
    return "not held";
}

std::int32_t
hand_of(const Game &g, Handle item)
{
    const Location &p = g.store.place(item);
    return p.kind == PlaceKind::wielded ? p.slot : -1;
}

Grip
grip_of(const Game &g, Handle item)
{
    if (hand_of(g, item) < 0)
    {
        return Grip::none;
    }
    const ItemType *t = g.item_of(item);
    const Item *i = g.store.get<Item>(item);
    const bool two = t != nullptr && t->hands >= 2;
    const bool held_both = i != nullptr && i->second != 255;
    if (held_both)
    {
        return Grip::both_hands;
    }
    return two ? Grip::two_in_one : Grip::one_hand;
}

bool
is_primary(const Game &g, Handle being, std::int32_t part)
{
    return part >= 0
           && (g.ambidextrous(being)
               || part == g.primary_hand(being));
}

std::vector<std::int32_t>
free_hands(const Game &g, Handle being)
{
    std::vector<std::int32_t> out;
    for (const std::int32_t h : g.hand_parts(being))
    {
        if (!g.in_hand(being, h))
        {
            out.push_back(h);
        }
    }
    std::ranges::stable_sort(
        out,
        {},
        [&](std::int32_t h) { return is_primary(g, being, h) ? 0 : 1; });
    return out;
}

GripTerms
grip_terms(const Game &g, Handle being, Handle item)
{
    GripTerms out;
    const std::int32_t hand = hand_of(g, item);
    const ItemType *t = g.item_of(item);
    if (hand < 0 || t == nullptr)
    {
        return out;
    }
    const Grip grip = grip_of(g, item);
    if (grip == Grip::two_in_one)
    {
        // Jesse, 2026-12-24: "A rifle could generally
        // require two hands but be used with only the
        // primary But what they can threaten a hit drops.
        // their effective range drops."
        out.accuracy -= t->wield.one_hand_accuracy;
        out.reach += t->wield.one_hand_reach;
        out.range += t->wield.one_hand_range;
        out.ap_add += t->wield.one_hand_ap;
    }
    else if (grip == Grip::both_hands && t->hands < 2)
    {
        // A one-handed item in both: a better grip (ours).
        out.accuracy += 1;
    }
    const Item *i = g.store.get<Item>(item);
    const bool primary
        = is_primary(g, being, hand)
          || (i != nullptr && i->second != 255
              && is_primary(g, being, i->second));
    const Sheet *sh = g.store.get<Sheet>(being);
    if (!primary && !(sh != nullptr && sh->has(Proficiency::off_hand)))
    {
        // Jesse, 2026-12-24: "worse unless proficiency or
        // ambidextrous trait. Light weapons function a
        // little better in the offhand. And weapons and
        // gear designed to work in the offhand reduce
        // penalties to the action." Light: "Smaller
        // penalty".
        std::int32_t acc = t->wield.light ? -1 : -2;
        std::int32_t pct = t->wield.light ? 10 : 20;
        acc = std::min(0, acc + t->wield.off_hand_accuracy);
        pct = std::max(0, pct - t->wield.off_hand_ap_pct);
        out.accuracy += acc;
        out.ap_pct += pct;
        out.off_hand = acc != 0 || pct != 0;
    }
    return out;
}

PocketFill
pocket_fill(const Game &g, Handle container, std::int32_t pocket)
{
    PocketFill f;
    for (const Held &x : g.store.held_by(container))
    {
        if (x.how == PlaceKind::carried && x.slot == pocket)
        {
            f.volume += g.volume_ml(x.what);
            f.weight += g.mass_g(x.what);
            ++f.items;
        }
    }
    return f;
}

namespace
{

bool
matches(const ItemType &t, std::string_view entry)
{
    return entry == t.id || entry == t.category
           || (t.id.ends_with(entry)
               && t.id.size() > entry.size()
               && t.id[t.id.size() - entry.size() - 1] == ':');
}

/// Inside `outer`, at any depth (or `outer` itself).
bool
within(const Game &g, Handle h, Handle outer)
{
    for (Handle at = h; g.store.alive(at);)
    {
        if (at == outer)
        {
            return true;
        }
        const Location &p = g.store.place(at);
        if (p.kind != PlaceKind::carried
            && p.kind != PlaceKind::worn
            && p.kind != PlaceKind::wielded)
        {
            return false;
        }
        at = g.store.find(p.holder);
    }
    return false;
}

} // namespace

bool
fits_pocket(
    const Game &g,
    Handle container,
    std::int32_t pocket,
    Handle item)
{
    const ItemType *ct = g.item_of(container);
    const ItemType *it = g.item_of(item);
    if (ct == nullptr || it == nullptr || pocket < 0
        || static_cast<std::size_t>(pocket) >= ct->pockets.size()
        || within(g, container, item))
    {
        return false;
    }
    const PocketSpec &p = ct->pockets[static_cast<std::size_t>(pocket)];
    // What is in it already doesn't count against itself.
    const bool already
        = g.store.place(item).kind == PlaceKind::carried
          && g.store.place(item).holder == g.store.id(container)
          && g.store.place(item).slot == pocket;
    PocketFill f = pocket_fill(g, container, pocket);
    if (already)
    {
        f.volume -= g.volume_ml(item);
        f.weight -= g.mass_g(item);
        --f.items;
    }
    // A holster's, a well's or a plate's limit: only what
    // it is made for (an empty holster never takes a can).
    if (!p.item_kinds.empty() || !p.categories.empty())
    {
        const auto kind = g.store.get<Item>(item)->kind;
        const bool kind_ok
            = std::ranges::find(p.item_kinds, kind) != p.item_kinds.end()
              || std::ranges::any_of(
                  p.categories,
                  [&](const std::string &c) { return matches(*it, c); });
        if (!kind_ok)
        {
            return false;
        }
    }
    switch (p.type)
    {
        case PocketType::container:
            break;
        case PocketType::holster:
        case PocketType::armour_plate:
            // One thing each (CDDA's holsters).
            if (f.items > 0)
            {
                return false;
            }
            break;
        case PocketType::magazine:
            // Rounds go in by reloading, not by hand.
            return false;
        case PocketType::magazine_well:
            if (f.items > 0 || it->pockets.empty()
                || it->pockets.front().type != PocketType::magazine)
            {
                return false;
            }
            break;
    }
    if (p.max_length_mm > 0 && it->length_mm > p.max_length_mm)
    {
        return false;
    }
    if (p.max_volume_ml > 0
        && f.volume + g.volume_ml(item) > p.max_volume_ml)
    {
        return false;
    }
    if (p.max_weight_g > 0
        && f.weight + g.mass_g(item) > p.max_weight_g)
    {
        return false;
    }
    return true;
}

PocketRule
rule_of(const Game &g, Handle container, std::int32_t pocket)
{
    if (const PocketRules *r = g.store.get<PocketRules>(container);
        r != nullptr && pocket >= 0
        && static_cast<std::size_t>(pocket) < r->pockets.size())
    {
        return r->pockets[static_cast<std::size_t>(pocket)];
    }
    return {};
}

bool
rules_allow(
    const Game &g,
    Handle container,
    std::int32_t pocket,
    Handle item)
{
    const PocketRule r = rule_of(g, container, pocket);
    const ItemType *t = g.item_of(item);
    if (r.manual || t == nullptr)
    {
        return false;
    }
    const auto hit = [&](const std::vector<std::string> &l)
    { return std::ranges::any_of(l, [&](const std::string &e) { return matches(*t, e); }); };
    if (!r.allow.empty() && !hit(r.allow))
    {
        return false;
    }
    return !hit(r.block);
}

std::int32_t
handling_ap(const ItemType &t, bool hands_full)
{
    std::int32_t p = 20
                     + static_cast<std::int32_t>(std::min<std::int64_t>(80, t.volume_ml / 25))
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

std::int32_t
hand_encumbrance(const Game &g, Handle being)
{
    std::int32_t e = 0;
    for (const std::int32_t h : g.hand_parts(being))
    {
        e += encumbrance(g, being, h);
    }
    return e;
}

std::int32_t
pocket_reach(
    const Game &g,
    Handle being,
    Handle container,
    std::int32_t pocket)
{
    const ItemType *ct = g.item_of(container);
    if (ct == nullptr || pocket < 0
        || static_cast<std::size_t>(pocket) >= ct->pockets.size())
    {
        return 0;
    }
    std::int32_t reach = ct->pockets[static_cast<std::size_t>(pocket)].reach_ap;
    // 25 for each container outside it that is carried, not
    // worn: a pouch inside a backpack inside a duffel, 2 x 25.
    for (Handle at = container; g.store.alive(at);)
    {
        const Location &p = g.store.place(at);
        if (p.kind != PlaceKind::carried)
        {
            break;
        }
        reach += 25;
        at = g.store.find(p.holder);
    }
    return reach + hand_encumbrance(g, being);
}

std::int32_t
reach_out(const Game &g, Handle being, Handle item)
{
    const Location &p = g.store.place(item);
    if (p.kind != PlaceKind::carried)
    {
        return 0;
    }
    return pocket_reach(g, being, g.store.find(p.holder), p.slot);
}

std::int32_t
reach_in(const Game &g, Handle being, const Location &to)
{
    if (to.kind != PlaceKind::carried)
    {
        return 0;
    }
    return pocket_reach(g, being, g.store.find(to.holder), to.slot);
}

std::vector<std::pair<Handle, std::int32_t>>
possessions(const Game &g, Handle being)
{
    std::vector<std::pair<Handle, std::int32_t>> out;
    std::vector<std::pair<Handle, std::int32_t>> todo;
    for (const Held &x : g.store.held_by(being))
    {
        todo.emplace_back(x.what, 0);
    }
    while (!todo.empty())
    {
        const auto [h, d] = todo.back();
        todo.pop_back();
        out.emplace_back(h, d);
        for (const Held &x : g.store.held_by(h))
        {
            todo.emplace_back(x.what, d + 1);
        }
    }
    // Stable order: by world id.
    std::ranges::sort(out, {}, [&](const auto &p) { return g.store.id(p.first); });
    return out;
}

std::vector<Spot>
spots_for(
    const Game &g,
    Handle being,
    Handle item,
    bool rules,
    bool hands,
    std::optional<Location> skip)
{
    std::vector<Spot> out;
    const ItemType *it = g.item_of(item);
    if (it == nullptr)
    {
        return out;
    }
    const WorldId me = g.store.id(being);
    for (const auto &[h, depth] : possessions(g, being))
    {
        const ItemType *ct = g.item_of(h);
        if (ct == nullptr || ct->pockets.empty() || within(g, h, item))
        {
            continue;
        }
        for (std::size_t k = 0; k < ct->pockets.size(); ++k)
        {
            const auto pk = static_cast<std::int32_t>(k);
            const Location to = held(PlaceKind::carried, g.store.id(h), static_cast<std::uint8_t>(k));
            if (skip && *skip == to)
            {
                continue;
            }
            if (!fits_pocket(g, h, pk, item))
            {
                continue;
            }
            if (rules && !rules_allow(g, h, pk, item))
            {
                continue;
            }
            const PocketSpec &p = ct->pockets[k];
            Spot s;
            s.to = to;
            s.reach = pocket_reach(g, being, h, pk);
            s.priority = rule_of(g, h, pk).priority;
            const PocketFill f = pocket_fill(g, h, pk);
            s.room_ml = p.max_volume_ml > 0
                            ? p.max_volume_ml - f.volume - g.volume_ml(item)
                            : std::numeric_limits<std::int32_t>::max();
            s.name = p.name + " of " + ct->name;
            out.push_back(std::move(s));
        }
    }
    std::ranges::stable_sort(
        out,
        [](const Spot &a, const Spot &b)
        {
            if (a.priority != b.priority)
            {
                return a.priority > b.priority;
            }
            if (a.reach != b.reach)
            {
                return a.reach < b.reach;
            }
            if (a.room_ml != b.room_ml)
            {
                return a.room_ml < b.room_ml;
            }
            if (a.to.slot != b.to.slot)
            {
                return a.to.slot < b.to.slot;
            }
            return a.to.holder < b.to.holder;
        });
    if (hands)
    {
        const BodyPlan *plan = g.plan_of(being);
        for (const std::int32_t hand : free_hands(g, being))
        {
            Spot s;
            s.to = held(PlaceKind::wielded, me, static_cast<std::uint8_t>(hand));
            s.room_ml = 0;
            s.name = plan ? "hand (" + plan->parts[static_cast<std::size_t>(hand)].id + ")" : "hand";
            if (plan)
            {
                const std::string &id = plan->parts[static_cast<std::size_t>(hand)].id;
                s.name = id.ends_with("left")    ? "left hand"
                         : id.ends_with("right") ? "right hand"
                                                 : id;
            }
            out.push_back(std::move(s));
        }
    }
    return out;
}

std::optional<Spot>
stow_spot(
    const Game &g,
    Handle being,
    Handle item,
    std::optional<Location> skip)
{
    std::vector<Spot> s = spots_for(g, being, item, true, true, skip);
    if (s.empty())
    {
        return std::nullopt;
    }
    return s.front();
}

std::vector<std::int32_t>
covered_parts(const Game &g, Handle wearer, Handle item)
{
    std::vector<std::int32_t> out;
    const ItemType *t = g.item_of(item);
    const BodyPlan *plan = g.plan_of(wearer);
    if (t == nullptr || !t->armour || plan == nullptr)
    {
        return out;
    }
    const bool other_side
        = t->armour->sided
          && g.store.place(item).kind == PlaceKind::worn
          && g.store.place(item).slot == 1;
    for (const std::string &c : t->armour->covers)
    {
        std::int32_t p = plan->part(c);
        if (p >= 0 && other_side)
        {
            p = plan->parts[static_cast<std::size_t>(p)].pair;
        }
        if (p >= 0)
        {
            out.push_back(p);
        }
    }
    return out;
}

std::int32_t
encumbrance(const Game &g, Handle being, std::int32_t part)
{
    std::int32_t e = 0;
    for (const Held &x : g.store.held_by(being))
    {
        if (x.how != PlaceKind::worn)
        {
            continue;
        }
        const std::vector<std::int32_t> parts = covered_parts(g, being, x.what);
        if (std::ranges::find(parts, part) == parts.end())
        {
            continue;
        }
        const ItemType *t = g.item_of(x.what);
        e += t->armour->encumbrance;
        std::int64_t ml = 0;
        for (const Held &y : g.store.held_by(x.what))
        {
            if (y.slot < t->pockets.size())
            {
                ml += g.volume_ml(y.what) * t->pockets[y.slot].volume_encumbrance / 1000;
            }
        }
        e += static_cast<std::int32_t>(ml / 1000);
    }
    return e;
}

std::string
place_name(const Game &g, Handle being, const Location &at)
{
    if (at.kind == PlaceKind::wielded)
    {
        const BodyPlan *plan = g.plan_of(being);
        if (plan && at.slot < plan->parts.size())
        {
            const std::string &id = plan->parts[at.slot].id;
            return id.ends_with("left")    ? "your left hand"
                   : id.ends_with("right") ? "your right hand"
                                           : "your " + id;
        }
        return "your hand";
    }
    if (at.kind == PlaceKind::carried)
    {
        const Handle h = g.store.find(at.holder);
        const ItemType *t = g.item_of(h);
        if (t && at.slot < t->pockets.size())
        {
            return "the " + t->pockets[at.slot].name + " of your " + t->name;
        }
        return t ? "your " + t->name : "a pocket";
    }
    if (at.kind == PlaceKind::grid)
    {
        return "the ground";
    }
    return "you";
}

void
settle_hands(Game &g, Handle being, std::vector<std::string> *log)
{
    const std::vector<std::int32_t> working = g.hand_parts(being);
    const auto works = [&](std::int32_t h) { return std::ranges::find(working, h) != working.end(); };
    const std::vector<Held> list(g.store.held_by(being).begin(), g.store.held_by(being).end());
    const Location ground = g.store.place(g.store.outermost(being));
    for (const Held &x : list)
    {
        if (x.how != PlaceKind::wielded)
        {
            continue;
        }
        Item *i = g.store.get<Item>(x.what);
        const std::uint8_t second = i ? i->second : 255;
        if (second != 255 && !works(second))
        {
            i->second = 255;
        }
        if (works(x.slot))
        {
            continue;
        }
        if (second != 255 && works(second))
        {
            i->second = 255;
            g.store.move(x.what, held(PlaceKind::wielded, g.store.id(being), second));
            continue;
        }
        if (i)
        {
            i->second = 255;
        }
        if (ground.kind == PlaceKind::grid)
        {
            g.store.move(x.what, ground);
            if (log)
            {
                const ItemType *t = g.item_of(x.what);
                log->push_back(std::format("dropped the {}", t ? t->name : "item"));
            }
        }
    }
}

std::int32_t
settle_loose(Game &g, std::vector<std::string> *log)
{
    std::int32_t moved = 0;
    for (const Handle b : g.store.all())
    {
        if (g.store.get<Body>(b) == nullptr)
        {
            continue;
        }
        std::vector<Handle> loose;
        std::vector<Handle> in_hands;
        for (const Held &x : g.store.held_by(b))
        {
            if (x.how == PlaceKind::carried)
            {
                loose.push_back(x.what);
            }
            else if (x.how == PlaceKind::wielded)
            {
                in_hands.push_back(x.what);
            }
        }
        // Version 1 held one item at slot 0, not a hand: to
        // the primary hand (else a free one), in both when it
        // is two-handed and another hand is free.
        const std::vector<std::int32_t> hands = g.hand_parts(b);
        for (const Handle it : in_hands)
        {
            const std::int32_t slot = g.store.place(it).slot;
            if (std::ranges::contains(hands, slot))
            {
                continue;
            }
            const std::vector<std::int32_t> f = free_hands(g, b);
            if (f.empty())
            {
                loose.push_back(it);
                continue;
            }
            g.store.move(it, held(PlaceKind::wielded, g.store.id(b), static_cast<std::uint8_t>(f.front())));
            const ItemType *t = g.item_of(it);
            const std::vector<std::int32_t> rest = free_hands(g, b);
            if (t && t->hands >= 2 && !rest.empty())
            {
                g.store.get<Item>(it)->second = static_cast<std::uint8_t>(rest.front());
            }
            ++moved;
        }
        // Biggest first, so the bags go where they fit before
        // the small things fill the hands (ours).
        std::ranges::stable_sort(loose, std::greater<>{}, [&](Handle h) { return g.volume_ml(h); });
        for (const Handle it : loose)
        {
            // Out of the being first, so its own place isn't a
            // pocket it competes with.
            const Location ground = g.store.place(g.store.outermost(b));
            const std::optional<Spot> s = stow_spot(g, b, it);
            const ItemType *t = g.item_of(it);
            const std::string name = t ? t->name : "item";
            if (s)
            {
                Item *i = g.store.get<Item>(it);
                if (i)
                {
                    i->second = 255;
                }
                g.store.move(it, s->to);
                if (log)
                {
                    log->push_back(std::format("#{}: {} moved to {}", g.store.id(b), name, s->name));
                }
            }
            else if (ground.kind == PlaceKind::grid)
            {
                g.store.move(it, ground);
                if (log)
                {
                    log->push_back(std::format("#{}: {} put on the ground", g.store.id(b), name));
                }
            }
            else
            {
                continue;
            }
            ++moved;
        }
    }
    return moved;
}

} // namespace sqgame
