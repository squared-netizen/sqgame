// sqgame.equipment: what the sheets and the minds read
// about a being's things (items.md version 2, section 10;
// sheets.md): every action an item offers here and now,
// Move to's places, loadouts, pocket rules, and the
// inventory's and the body's state as plain values, so a
// screen never reaches into the engine's tables.

export module sqgame.equipment;

import std;
import sqgame.catalog;
import sqgame.combat;
import sqgame.entities;
import sqgame.game;
import sqgame.inventory;
import sqgame.lists;
import sqgame.rules;
import sqgame.verbs;

export namespace sqgame
{

/// One thing an item offers: its label, the act, and the
/// check (its cost, or why not now).
struct ItemAction
{
    std::string label;
    Act act;
    ActCheck check;
};

/// Every verb `item` offers `being` here and now (items.md
/// version 2, section 10), each with its cost or its
/// reason; the player's cards and a mind read the same
/// list. Verbs of systems not built yet join with their
/// sprints.
[[nodiscard]] std::vector<ItemAction>
item_actions(Game &g, Handle being, Handle item);

/// Move to (sheets.md, section 3): every hand and pocket
/// that takes `item`, best fit first, each with its act.
struct MoveSpot
{
    Spot spot;
    ItemAction action;
};

[[nodiscard]] std::vector<MoveSpot>
move_to_spots(Game &g, Handle being, Handle item);

/// Save what the hands hold now as loadout `name`
/// (replacing one of that name); its index.
std::int32_t
save_loadout(Game &g, Handle being, std::string name);

bool
rename_loadout(Game &g, Handle being, std::int32_t index, std::string name);

bool
delete_loadout(Game &g, Handle being, std::int32_t index);

/// A pocket's rules, set by the player.
void
set_pocket_rule(Game &g, Handle container, std::int32_t pocket, PocketRule rule);

/// One row of the inventory tree (sheets.md, section 2).
struct InventoryRow
{
    enum class Kind : std::uint8_t
    {
        heading,
        hand,
        item,
        pocket,
    };
    Kind kind = Kind::item;
    std::int32_t depth = 0;
    std::string label;
    /// the numbers on the right: a pocket's fill, an
    /// item's grip or mass and volume
    std::string detail;
    /// the item on the row (0: none)
    WorldId item = 0;
    /// a pocket's container and number; a hand's being
    /// and part
    WorldId holder = 0;
    std::int32_t slot = -1;
    /// its category, for the list view
    std::string category;
};

[[nodiscard]] std::vector<InventoryRow>
inventory_rows(const Game &g, Handle being);

/// The inventory's header (sheets.md, section 2).
struct InventoryTotals
{
    std::int64_t carried_g = 0;
    std::int64_t carry_g = 0;
    std::int64_t volume_ml = 0;
    std::int64_t room_ml = 0;
    std::int64_t longest_mm = 0;
    std::int32_t holsters_used = 0;
    std::int32_t holsters = 0;
    /// the AP a turn costs when over the limit (items.md
    /// version 2, section 11)
    std::int32_t over_ap = 0;
};

[[nodiscard]] InventoryTotals
inventory_totals(const Game &g, Handle being);

/// One layer worn on a part.
struct LayerState
{
    WorldId item = 0;
    std::string name;
    WornLayer layer = WornLayer::normal;
    std::int32_t sdc = 0;
    std::int32_t sdc_max = 0;
    Resistance resist;
};

/// A body part's state for the body and conditions tabs
/// (the plan's V9; sheets.md, sections 7 and 8).
struct PartState
{
    std::int32_t index = 0;
    std::string id;
    /// its share of the being's pools (ours: by its size)
    std::int32_t hp = 0;
    std::int32_t hp_max = 0;
    std::int32_t pdc = 0;
    std::int32_t pdc_max = 0;
    std::int32_t encumbrance = 0;
    /// what it holds (a hand): the item, its grip
    WorldId holds = 0;
    Grip grip = Grip::none;
    bool hand = false;
    bool primary = false;
    bool severed = false;
    bool broken = false;
    /// outermost first
    std::vector<LayerState> layers;
    /// (kind, a wound rather than an injury)
    std::vector<std::pair<Injury, bool>> injuries;
    /// where it is drawn, from the plan: row 0 head, 1
    /// trunk and arms, 2 legs; column 0 left, 1 middle, 2
    /// right (sheets.md, section 7; ours)
    std::int32_t row = 1;
    std::int32_t column = 1;
};

[[nodiscard]] std::vector<PartState>
body_state(const Game &g, Handle being);

} // namespace sqgame

namespace sqgame
{

namespace
{

Act
act_of(Verb v, WorldId actor, WorldId target)
{
    Act a;
    a.verb = v;
    a.actor = actor;
    a.target = target;
    return a;
}

std::string
hand_word(const Game &g, Handle being, std::int32_t part)
{
    const std::string n = place_name(
        g,
        being,
        held(PlaceKind::wielded, g.store.id(being), static_cast<std::uint8_t>(part)));
    return n.starts_with("your ") ? n.substr(5) : n;
}

} // namespace

std::vector<ItemAction>
item_actions(Game &g, Handle being, Handle item)
{
    std::vector<ItemAction> out;
    const ItemType *t = g.item_of(item);
    if (t == nullptr || !g.store.alive(being))
    {
        return out;
    }
    const WorldId me = g.store.id(being);
    const WorldId it = g.store.id(item);
    const Location p = g.store.place(item);
    const auto add = [&](std::string label, Act a)
    {
        const ActCheck c = can(g, a);
        out.push_back(ItemAction{std::move(label), a, c});
    };
    if (p.kind == PlaceKind::grid)
    {
        add("Pick up", act_of(Verb::pick_up, me, it));
        for (const std::int32_t h : free_hands(g, being))
        {
            Act a = act_of(Verb::move_to, me, it);
            a.other = me;
            a.param = h + 1;
            a.param2 = 1;
            add("Hold in " + hand_word(g, being, h), a);
        }
        return out;
    }
    if (g.store.outermost(item) != being)
    {
        // In a container on the ground: take it out.
        add("Take", act_of(Verb::take, me, it));
        return out;
    }
    if (p.kind == PlaceKind::wielded)
    {
        const Grip grip = grip_of(g, item);
        add("Put away", act_of(Verb::unwield, me, it));
        if (grip == Grip::both_hands)
        {
            Act a = act_of(Verb::regrip, me, it);
            a.param2 = 1;
            add("One hand", a);
        }
        else
        {
            add(t->hands >= 2 ? "Regrip" : "Both hands", act_of(Verb::regrip, me, it));
        }
        // Swap hands: to a free hand, in one.
        for (const std::int32_t h : free_hands(g, being))
        {
            Act a = act_of(Verb::wield, me, it);
            a.param = h + 1;
            a.param2 = 1;
            add("To " + hand_word(g, being, h), a);
        }
    }
    else
    {
        // Wield: the item's own grip, then the other.
        add(t->hands >= 2 ? "Wield in both hands" : "Wield", act_of(Verb::wield, me, it));
        Act a = act_of(Verb::wield, me, it);
        a.param2 = t->hands >= 2 ? 1 : 2;
        add(t->hands >= 2 ? "Wield in one hand" : "Wield in both hands", a);
    }
    if (t->armour)
    {
        if (p.kind == PlaceKind::worn)
        {
            add("Take off", act_of(Verb::take_off, me, it));
            if (t->armour->sided)
            {
                add("Change side", act_of(Verb::change_side, me, it));
            }
        }
        else if (t->armour->sided)
        {
            add("Wear on the left", act_of(Verb::wear, me, it));
            Act a = act_of(Verb::wear, me, it);
            a.param = 1;
            add("Wear on the right", a);
        }
        else
        {
            add("Wear", act_of(Verb::wear, me, it));
        }
    }
    else if (p.kind == PlaceKind::worn)
    {
        add("Take off", act_of(Verb::take_off, me, it));
    }
    if (t->ranged && t->ranged->magazine > 0)
    {
        add("Reload", act_of(Verb::reload, me, it));
        add("Unload", act_of(Verb::unload, me, it));
    }
    add("Drop", act_of(Verb::drop, me, it));
    return out;
}

std::vector<MoveSpot>
move_to_spots(Game &g, Handle being, Handle item)
{
    std::vector<MoveSpot> out;
    const WorldId me = g.store.id(being);
    const Location now = g.store.place(item);
    for (const Spot &s : spots_for(g, being, item, false, true, now))
    {
        Act a = act_of(Verb::move_to, me, g.store.id(item));
        a.other = s.to.holder;
        a.param = s.to.slot + 1;
        a.param2 = s.to.kind == PlaceKind::wielded ? 1 : 0;
        const ActCheck c = can(g, a);
        out.push_back(MoveSpot{s, ItemAction{s.name, a, c}});
    }
    return out;
}

std::int32_t
save_loadout(Game &g, Handle being, std::string name)
{
    if (g.store.get<Hands>(being) == nullptr)
    {
        g.store.add(being, Hands{});
    }
    Loadout l;
    l.name = std::move(name);
    for (const Held &x : g.store.held_by(being))
    {
        if (x.how != PlaceKind::wielded)
        {
            continue;
        }
        const Item *i = g.store.get<Item>(x.what);
        l.hands.push_back(LoadoutHand{g.store.id(x.what), x.slot, i != nullptr && i->second != 255});
    }
    Hands *hs = g.store.get<Hands>(being);
    for (std::size_t k = 0; k < hs->loadouts.size(); ++k)
    {
        if (hs->loadouts[k].name == l.name)
        {
            hs->loadouts[k] = std::move(l);
            return static_cast<std::int32_t>(k);
        }
    }
    hs->loadouts.push_back(std::move(l));
    return static_cast<std::int32_t>(hs->loadouts.size() - 1);
}

bool
rename_loadout(Game &g, Handle being, std::int32_t index, std::string name)
{
    Hands *hs = g.store.get<Hands>(being);
    if (hs == nullptr || index < 0 || static_cast<std::size_t>(index) >= hs->loadouts.size())
    {
        return false;
    }
    hs->loadouts[static_cast<std::size_t>(index)].name = std::move(name);
    return true;
}

bool
delete_loadout(Game &g, Handle being, std::int32_t index)
{
    Hands *hs = g.store.get<Hands>(being);
    if (hs == nullptr || index < 0 || static_cast<std::size_t>(index) >= hs->loadouts.size())
    {
        return false;
    }
    hs->loadouts.erase(hs->loadouts.begin() + index);
    return true;
}

void
set_pocket_rule(Game &g, Handle container, std::int32_t pocket, PocketRule rule)
{
    const ItemType *t = g.item_of(container);
    if (t == nullptr || pocket < 0 || static_cast<std::size_t>(pocket) >= t->pockets.size())
    {
        return;
    }
    PocketRules r;
    if (const PocketRules *old = g.store.get<PocketRules>(container))
    {
        r = *old;
    }
    r.pockets.resize(t->pockets.size());
    r.pockets[static_cast<std::size_t>(pocket)] = std::move(rule);
    g.store.add(container, std::move(r));
}

namespace
{

std::string
litres(std::int64_t ml)
{
    return std::format("{}.{} L", ml / 1000, (ml % 1000) / 100);
}

std::string
kilos(std::int64_t grams)
{
    return std::format("{}.{} kg", grams / 1000, (grams % 1000) / 100);
}

std::string
item_label(const Game &g, Handle h)
{
    const ItemType *t = g.item_of(h);
    const Item *i = g.store.get<Item>(h);
    std::string name = t ? t->name : "thing";
    if (i && i->count > 1)
    {
        name = std::format("{} {}", i->count, name);
    }
    if (const Resist *r = g.store.get<Resist>(h); r && r->broken)
    {
        name += " (broken)";
    }
    return name;
}

void
container_rows(
    const Game &g,
    Handle being,
    Handle container,
    std::int32_t depth,
    std::vector<InventoryRow> &out)
{
    const ItemType *t = g.item_of(container);
    if (t == nullptr)
    {
        return;
    }
    for (std::size_t k = 0; k < t->pockets.size(); ++k)
    {
        const PocketSpec &p = t->pockets[k];
        const auto pk = static_cast<std::int32_t>(k);
        const PocketFill f = pocket_fill(g, container, pk);
        InventoryRow row;
        row.kind = InventoryRow::Kind::pocket;
        row.depth = depth;
        row.label = p.name;
        row.holder = g.store.id(container);
        row.slot = pk;
        std::string d = f.items == 0 ? "empty" : std::format("{} item{}", f.items, f.items == 1 ? "" : "s");
        if (p.max_volume_ml > 0)
        {
            d += " · " + litres(f.volume) + " of " + litres(p.max_volume_ml);
        }
        if (p.max_weight_g > 0)
        {
            d += " · " + kilos(f.weight) + " of " + kilos(p.max_weight_g);
        }
        if (p.max_length_mm > 0)
        {
            d += std::format(" · up to {} cm", p.max_length_mm / 10);
        }
        d += std::format(" · reach {} AP", pocket_reach(g, being, container, pk));
        row.detail = std::move(d);
        out.push_back(std::move(row));
        // Never merged across pockets (a CDDA complaint).
        std::vector<Handle> inside;
        for (const Held &x : g.store.held_by(container))
        {
            if (x.how == PlaceKind::carried && x.slot == k)
            {
                inside.push_back(x.what);
            }
        }
        std::ranges::sort(inside, {}, [&](Handle h) { return g.store.id(h); });
        for (const Handle h : inside)
        {
            InventoryRow r;
            r.kind = InventoryRow::Kind::item;
            r.depth = depth + 1;
            r.label = item_label(g, h);
            r.item = g.store.id(h);
            r.category = g.item_of(h) ? g.item_of(h)->category : "";
            r.detail = kilos(g.mass_g(h)) + " · " + litres(g.volume_ml(h));
            out.push_back(std::move(r));
            container_rows(g, being, h, depth + 2, out);
        }
    }
}

InventoryRow
heading_row(std::string label)
{
    InventoryRow r;
    r.kind = InventoryRow::Kind::heading;
    r.label = std::move(label);
    return r;
}

} // namespace

std::vector<InventoryRow>
inventory_rows(const Game &g, Handle being)
{
    std::vector<InventoryRow> out;
    const BodyPlan *plan = g.plan_of(being);
    out.push_back(heading_row("Hands"));
    for (const std::int32_t h : g.hand_parts(being))
    {
        InventoryRow row;
        row.kind = InventoryRow::Kind::hand;
        row.depth = 1;
        row.holder = g.store.id(being);
        row.slot = h;
        std::string side = plan ? plan->parts[static_cast<std::size_t>(h)].id : "hand";
        side = side.ends_with("left") ? "Left" : side.ends_with("right") ? "Right" : side;
        if (is_primary(g, being, h))
        {
            side += " (primary)";
        }
        const Handle in = g.in_hand(being, h);
        if (in && g.store.place(in).slot != h)
        {
            // The second hand of a hold in both.
            row.label = side + ": " + item_label(g, in);
            row.detail = "both hands";
            out.push_back(std::move(row));
            continue;
        }
        row.label = side + (in ? ": " + item_label(g, in) : ": empty");
        if (in)
        {
            row.item = g.store.id(in);
            row.category = g.item_of(in) ? g.item_of(in)->category : "";
            const GripTerms terms = grip_terms(g, being, in);
            row.detail = std::string(grip_name(grip_of(g, in)));
            if (terms.accuracy != 0 || terms.ap_pct != 0 || terms.ap_add != 0)
            {
                row.detail += std::format(
                    " · accuracy {:+} · AP +{}%{}",
                    terms.accuracy,
                    terms.ap_pct,
                    terms.ap_add > 0 ? std::format(" +{}", terms.ap_add) : "");
            }
        }
        out.push_back(std::move(row));
        if (in)
        {
            container_rows(g, being, in, 2, out);
        }
    }
    out.push_back(heading_row("Worn"));
    std::vector<Handle> worn;
    for (const Held &x : g.store.held_by(being))
    {
        if (x.how == PlaceKind::worn)
        {
            worn.push_back(x.what);
        }
    }
    std::ranges::sort(worn, {}, [&](Handle h) { return g.store.id(h); });
    for (const Handle h : worn)
    {
        InventoryRow row;
        row.kind = InventoryRow::Kind::item;
        row.depth = 1;
        row.label = item_label(g, h);
        row.item = g.store.id(h);
        const ItemType *t = g.item_of(h);
        row.category = t ? t->category : "";
        if (t && t->armour)
        {
            row.detail = std::string(name_of(t->armour->layer));
            if (t->armour->sided)
            {
                row.detail += g.store.place(h).slot == 1 ? " · right" : " · left";
            }
        }
        out.push_back(std::move(row));
        container_rows(g, being, h, 2, out);
    }
    return out;
}

InventoryTotals
inventory_totals(const Game &g, Handle being)
{
    InventoryTotals t;
    t.carried_g = g.carried_g(being);
    t.carry_g = g.derived(being).carry_g;
    for (const auto &[h, depth] : possessions(g, being))
    {
        const ItemType *ct = g.item_of(h);
        if (ct == nullptr)
        {
            continue;
        }
        for (std::size_t k = 0; k < ct->pockets.size(); ++k)
        {
            const PocketSpec &p = ct->pockets[k];
            const PocketFill f = pocket_fill(g, h, static_cast<std::int32_t>(k));
            if (p.type == PocketType::holster)
            {
                ++t.holsters;
                t.holsters_used += f.items > 0 ? 1 : 0;
            }
            if (p.type == PocketType::container)
            {
                t.volume_ml += f.volume;
                t.room_ml += p.max_volume_ml;
                t.longest_mm = std::max(t.longest_mm, p.max_length_mm);
            }
        }
    }
    if (t.carry_g > 0 && t.carried_g > t.carry_g)
    {
        // Each tenth over costs 10 action points a turn.
        t.over_ap = static_cast<std::int32_t>((t.carried_g - t.carry_g) * 10 / t.carry_g) * 10;
    }
    return t;
}

std::vector<PartState>
body_state(const Game &g, Handle being)
{
    std::vector<PartState> out;
    const BodyPlan *plan = g.plan_of(being);
    const Body *b = g.store.get<Body>(being);
    const Pools *pools = g.store.get<Pools>(being);
    if (plan == nullptr || b == nullptr)
    {
        return out;
    }
    for (std::size_t i = 0; i < plan->parts.size(); ++i)
    {
        const BodyPart &bp = plan->parts[i];
        PartState s;
        s.index = static_cast<std::int32_t>(i);
        s.id = bp.id;
        if (pools)
        {
            s.hp = pools->hp.cur * bp.size / 1000;
            s.hp_max = pools->hp.max * bp.size / 1000;
            s.pdc = pools->pdc.cur * bp.size / 1000;
            s.pdc_max = pools->pdc.max * bp.size / 1000;
        }
        s.encumbrance = encumbrance(g, being, s.index);
        s.hand = bp.does(BodyFunction::manipulate);
        s.primary = s.hand && is_primary(g, being, s.index);
        s.severed = b->is(i, TissueState::severed);
        s.broken = b->is(i, TissueState::bone_broken);
        if (const Handle in = g.in_hand(being, s.index))
        {
            s.holds = g.store.id(in);
            s.grip = grip_of(g, in);
        }
        for (const Held &x : g.store.held_by(being))
        {
            if (x.how != PlaceKind::worn
                || !std::ranges::contains(covered_parts(g, being, x.what), s.index))
            {
                continue;
            }
            const ItemType *t = g.item_of(x.what);
            LayerState l;
            l.item = g.store.id(x.what);
            l.name = t->name;
            l.layer = t->armour->layer;
            l.resist = item_resistance(g, x.what);
            if (const Resist *r = g.store.get<Resist>(x.what))
            {
                l.sdc = r->sdc.cur;
                l.sdc_max = r->sdc.max;
            }
            s.layers.push_back(std::move(l));
        }
        std::ranges::stable_sort(s.layers, std::greater<>{}, [](const LayerState &l) { return l.layer; });
        for (const Mark &m : b->marks)
        {
            if (m.part == i)
            {
                s.injuries.emplace_back(m.kind, m.wound);
            }
        }
        // Where it is drawn (ours): the root in the middle,
        // legs below, the head above, sides by name.
        if (bp.parent < 0)
        {
            s.row = 1;
        }
        else if (bp.does(BodyFunction::walk))
        {
            s.row = 2;
        }
        else if (bp.does(BodyFunction::think) || bp.does(BodyFunction::see))
        {
            s.row = 0;
        }
        s.column = bp.id.find("left") != std::string::npos    ? 0
                   : bp.id.find("right") != std::string::npos ? 2
                                                              : 1;
        out.push_back(std::move(s));
    }
    return out;
}

} // namespace sqgame
