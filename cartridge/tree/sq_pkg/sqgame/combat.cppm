// sqgame.combat: what a hit does and how one lands
// (docs/specs/damage.md, docs/specs/resolution.md).
//
// No dice (Jesse, 2026-12-23). An attack is a function of
// the two sides' values and the circumstances; chance only
// picks among outcomes already decided (the body part,
// the injury), swings near-equals by one, and spreads a
// shot past its effective range.

export module sqgame.combat;

import std;
import sqgame.catalog;
import sqgame.coords;
import sqgame.entities;
import sqgame.game;
import sqgame.inventory;
import sqgame.lists;
import sqgame.map;
import sqgame.rules;
import sqgame.units;

export namespace sqgame
{

/// One damage instance (damage.md, section 2).
struct Hit
{
    DamageType type = DamageType::bash;
    std::int32_t amount = 0;
    std::int32_t pv = 0;
    bool lethal = false;
    bool ongoing = false;
};

/// A hit against one thing: what it takes, what carries
/// on, and with what PV.
struct Split
{
    std::int32_t effective = 0;
    std::int32_t taken = 0;
    std::int32_t carry = 0;
    std::int32_t carry_pv = 0;
};

/// Section 4's rule, "Point for point": effective DR =
/// DR - PV, never below -3.
[[nodiscard]] Split
penetrate(
    std::int32_t amount,
    std::int32_t pv,
    std::int32_t dr) noexcept;

/// The hit's tier from an outcome band (resolution.md,
/// section 4).
enum class HitTier : std::uint8_t
{
    miss,
    graze,
    hit,
    good,
    critical,
};

[[nodiscard]] constexpr HitTier
tier_of(std::int32_t band) noexcept
{
    if (band <= 0)
    {
        return HitTier::miss;
    }
    if (band >= 4)
    {
        return HitTier::critical;
    }
    return static_cast<HitTier>(band);
}

/// Damage scaled by a tier: half, full, one and a half,
/// double.
[[nodiscard]] constexpr std::int32_t
scaled(std::int32_t amount, HitTier t) noexcept
{
    switch (t)
    {
        case HitTier::graze:
            return amount / 2;
        case HitTier::hit:
            return amount;
        case HitTier::good:
            return amount + amount / 2;
        case HitTier::critical:
            return amount * 2;
        default:
            return 0;
    }
}

/// What a hit did to a being.
struct Harm
{
    std::int32_t hp = 0;
    std::int32_t pdc = 0;
    /// taken by worn armour's SDC
    std::int32_t armour = 0;
    /// taken by what the hit arm held (items.md version 2,
    /// section 7)
    std::int32_t held = 0;
    /// a projectile out the other side (amount 0: none)
    Hit exit;
    bool killed = false;
};

/// A hit on a being's part (damage.md, section 5): worn
/// armour, natural armour, the body, pools, marks.
Harm
hit_being(
    Game &g,
    Handle target,
    std::int32_t part,
    Hit hit,
    HitTier tier,
    WorldId by);

/// A hit on an object (an item, a corpse): its SDC. What
/// carries on.
Split
hit_object(Game &g, Handle target, Hit hit, WorldId by);

/// A hit on a cell's terrain (section 8). What carries on.
Split
hit_cell(
    Game &g,
    std::uint32_t grid,
    TileAbs t,
    Hit hit,
    WorldId by);

/// A hit on a cell's furniture (a table, a chair): its
/// SDC, kept beside the cells' with the grid's top bit set
/// (`furniture_sdc_key`). Broken, it becomes its `broken`
/// record, or nothing. What carries on.
Split
hit_furniture(
    Game &g,
    std::uint32_t grid,
    TileAbs t,
    Hit hit,
    WorldId by);

/// The grid key furniture's SDC is kept under.
[[nodiscard]] constexpr std::uint32_t
furniture_sdc_key(std::uint32_t grid) noexcept
{
    return grid | 0x80000000u;
}

/// A body part chosen by size shares among parts that
/// are still there (chance as an aggregator).
[[nodiscard]] std::int32_t
pick_part(Game &g, Handle target);

/// The start of a being's turn: bleeding and timed
/// conditions (damage.md, section 7).
void
tick_conditions(Game &g, Handle h);

/// First aid on a being: stops bleeding by the outcome's
/// band, one stack per band (damage.md, section 7).
std::int32_t
treat(
    Game &g,
    Handle medic,
    Handle patient,
    std::int32_t outcome);

/// A maneuver (resolution.md, section 6).
enum class ManeuverKind : std::uint8_t
{
    none,
    called,
    feint,
    disarm,
    trip,
    /// Jesse, 2026-12-23: "a power attack, triple stamina
    /// cost for double damage"; unarmed, the body's
    /// strongest natural attack ("power kick")
    power,
};

struct Maneuver
{
    ManeuverKind kind = ManeuverKind::none;
    /// a called attack's part
    std::int32_t part = -1;
    /// a natural attack chosen by its place in the species'
    /// list (a kick while holding a pipe); -1: the weapon's,
    /// else the first (Jesse, 2026-12-24: the attack window
    /// offers what the being has)
    std::int32_t natural = -1;
    /// the hand that strikes: what it holds, or its own
    /// blow (-1: the primary's weapon; Jesse, 2026-12-24:
    /// "punch and kicks can be combined left + right")
    std::int32_t hand = -1;
};

/// What an attack came to.
struct AttackResult
{
    bool made = false;
    std::int32_t attack = 0;
    std::int32_t defence = 0;
    std::int32_t outcome = 0;
    std::int32_t band = 0;
    HitTier tier = HitTier::miss;
    Reaction reaction = Reaction::none;
    bool reacted = false;
    std::int32_t part = -1;
    Harm harm;
    bool countered = false;
    /// a ranged shot past effective range: its chance
    /// shown, per-mille (-1: none shown)
    std::int32_t chance = -1;
};

/// The terms that conditions add to a total (ours):
/// -1 per Injured up to -5, -2 tired, -5 exhausted.
[[nodiscard]] std::int32_t
condition_term(const Game &g, Handle h);

/// What a smash did.
struct Smash
{
    bool made = false;
    /// what was hit: "object", "furniture" or "terrain"
    std::string_view what;
    std::int32_t taken = 0;
    bool broke = false;
};

/// A smash (Jesse, 2026-12-23: "kind of like cdda's smash
/// but with the weapon or unarmed natural weapons
/// currently wielded"): the melee attack's damage, at an
/// ordinary hit's tier (a thing does not dodge), on an
/// object if one is given, else the cell's furniture, else
/// its terrain.
Smash
smash(
    Game &g,
    Handle attacker,
    Handle weapon,
    Handle object,
    std::uint32_t grid,
    TileAbs t,
    Maneuver m = {});

/// An item's resistance: its record's and its own (the
/// armour pane's DR and ER).
[[nodiscard]] Resistance
item_resistance(const Game &g, Handle item);

/// A melee attack: with `weapon` in hand, or the body's
/// first natural attack when none.
AttackResult
melee_attack(
    Game &g,
    Handle attacker,
    Handle weapon,
    Handle target,
    Maneuver m = {},
    bool is_counter = false);

/// The melee attack a being would make: the natural attack
/// `natural` names when it has one, else its wielded
/// weapon's, else its first natural attack.
[[nodiscard]] const MeleeSpec *
melee_of(
    const Game &g,
    Handle attacker,
    Handle weapon,
    bool power = false,
    std::int32_t natural = -1);

/// The difficulty of a shot (resolution.md, section 5).
[[nodiscard]] std::int32_t
shot_difficulty(
    const Game &g,
    Handle shooter,
    const RangedSpec &r,
    Handle target);

/// The shooter's attack total for a shot.
[[nodiscard]] std::int32_t
shot_total(
    const Game &g,
    Handle shooter,
    const RangedSpec &r);

/// Increments past effective range: the spread's k.
[[nodiscard]] std::int32_t
spread_of(
    const Game &g,
    Handle shooter,
    const RangedSpec &r,
    Handle target);

/// The chance a shot hits, per-mille, exact from the
/// spread: the HUD's number past effective range.
[[nodiscard]] std::int32_t
hit_chance(
    std::int32_t total,
    std::int32_t difficulty,
    std::int32_t k) noexcept;

/// Fire `shots` from the gun in hand at a target.
std::vector<AttackResult>
ranged_attack(
    Game &g,
    Handle shooter,
    Handle gun,
    Handle target,
    std::int32_t shots = 1);

/// Every point of damage the log holds against beings,
/// by pool (for the fights' accounting).
struct Ledger
{
    std::int64_t hp = 0;
    std::int64_t pdc = 0;
};

[[nodiscard]] Ledger
ledger(const Game &g, WorldId whom);

} // namespace sqgame

namespace sqgame
{

Split
penetrate(
    std::int32_t amount,
    std::int32_t pv,
    std::int32_t dr) noexcept
{
    Split s;
    s.effective = std::max(dr - pv, -3);
    switch (s.effective)
    {
        case -3:
            s.taken = amount / 100;
            s.carry = amount - s.taken;
            s.carry_pv = std::max(0, pv - dr - 3);
            return s;
        case -2:
            s.taken = amount / 10;
            s.carry = amount - s.taken;
            return s;
        case -1:
            s.taken = amount / 2;
            s.carry = amount - s.taken;
            return s;
        case 0:
            s.taken = amount;
            return s;
        default:
        {
            std::int64_t d = 1;
            for (std::int32_t i = 0;
                 i < s.effective && d < 1'000'000'000;
                 ++i)
            {
                d *= 10;
            }
            s.taken = static_cast<std::int32_t>(amount / d);
            return s;
        }
    }
}

namespace
{

/// The record resistance plus the entity's own.
Resistance
resistance_of(const Game &g, Handle h)
{
    Resistance r;
    if (const ItemType *t = g.item_of(h))
    {
        r = t->armour ? t->armour->resist : t->resist;
    }
    if (const Resist *x = g.store.get<Resist>(h))
    {
        r.add(x->extra);
    }
    return r;
}

void
log_damage(
    Game &g,
    WorldId by,
    WorldId whom,
    Hit h,
    std::int32_t amount,
    PoolHit pool,
    std::int32_t part)
{
    if (amount <= 0)
    {
        return;
    }
    g.note(
        Event{
            0,
            EventKind::damage,
            by,
            whom,
            static_cast<std::int32_t>(h.type),
            amount,
            pool,
            part,
            {}});
}

/// An injury on a part, with its Injured condition.
void
injure(
    Game &g,
    Handle h,
    std::int32_t part,
    Injury kind,
    WorldId by)
{
    Body *b = g.store.get<Body>(h);
    Conditions *c = g.store.get<Conditions>(h);
    if (b == nullptr || c == nullptr)
    {
        return;
    }
    const auto p
        = static_cast<std::size_t>(std::max(part, 0));
    b->marks.push_back(
        Mark{
            static_cast<std::uint8_t>(p),
            kind,
            false,
            false,
            g.turn});
    c->add(Condition::injured);
    switch (kind)
    {
        case Injury::cut:
            b->set(p, TissueState::skin_cut);
            b->set(p, TissueState::flesh_cut);
            break;
        case Injury::broken:
            b->set(p, TissueState::bone_broken);
            break;
        case Injury::internal:
            b->set(p, TissueState::skin_cut);
            b->set(p, TissueState::flesh_cut);
            b->set(p, TissueState::organs_hit);
            break;
        case Injury::burnt:
            b->set(p, TissueState::burnt);
            break;
        case Injury::severed:
        {
            // Severing takes everything below it.
            const BodyPlan *plan = g.plan_of(h);
            b->set(p, TissueState::severed);
            if (plan)
            {
                bool more = true;
                while (more)
                {
                    more = false;
                    for (std::size_t i = 0;
                         i < plan->parts.size();
                         ++i)
                    {
                        const std::int32_t up
                            = plan->parts[i].parent;
                        if (up >= 0
                            && b->is(
                                static_cast<std::size_t>(
                                    up),
                                TissueState::severed)
                            && !b->is(
                                i,
                                TissueState::severed))
                        {
                            b->set(i, TissueState::severed);
                            more = true;
                        }
                    }
                }
            }
            break;
        }
        default:
            break;
    }
    g.note(
        Event{
            0,
            EventKind::injury,
            by,
            g.store.id(h),
            static_cast<std::int32_t>(kind),
            1,
            PoolHit::hp,
            part,
            {}});
}

/// The injuries a hit can leave (damage.md, section 6),
/// mildest first.
std::vector<Injury>
candidates(
    const Game &g,
    Handle h,
    std::int32_t part,
    Hit hit,
    std::int32_t hp_dmg,
    HitTier tier)
{
    std::vector<Injury> out;
    const BodyPlan *plan = g.plan_of(h);
    const std::int32_t wt = g.derived(h).wound_threshold;
    const Pools *p = g.store.get<Pools>(h);
    const bool has_organs
        = plan && part >= 0
          && plan->parts[static_cast<std::size_t>(part)]
                 .has(Tissue::organs);
    const bool has_bone
        = plan && part >= 0
          && plan->parts[static_cast<std::size_t>(part)]
                 .has(Tissue::bone);
    switch (hit.type)
    {
        case DamageType::bash:
            out.push_back(Injury::bruised);
            if (has_bone && hp_dmg > 2 * wt)
            {
                out.push_back(Injury::broken);
            }
            break;
        case DamageType::cut:
        case DamageType::stab:
        case DamageType::ballistic:
            out.push_back(Injury::cut);
            if (hit.type != DamageType::cut && hp_dmg > wt
                && has_organs)
            {
                out.push_back(Injury::internal);
            }
            if (hit.type == DamageType::cut
                && tier == HitTier::critical && !has_organs
                && p && hp_dmg * 4 >= p->hp.max && part > 0)
            {
                out.push_back(Injury::severed);
            }
            break;
        default:
            out.push_back(Injury::burnt);
            break;
    }
    return out;
}

} // namespace

std::int32_t
pick_part(Game &g, Handle target)
{
    const BodyPlan *plan = g.plan_of(target);
    const Body *b = g.store.get<Body>(target);
    if (plan == nullptr || b == nullptr
        || plan->parts.empty())
    {
        return -1;
    }
    std::vector<std::int64_t> w;
    for (std::size_t i = 0; i < plan->parts.size(); ++i)
    {
        w.push_back(
            b->is(i, TissueState::severed)
                ? 0
                : plan->parts[i].size);
    }
    return static_cast<std::int32_t>(g.rng.weighted(w));
}

namespace
{

Harm
hit_being_body(
    Game &g,
    Handle target,
    std::int32_t part,
    Hit hit,
    HitTier tier,
    WorldId by);

} // namespace

Harm
hit_being(
    Game &g,
    Handle target,
    std::int32_t part,
    Hit hit,
    HitTier tier,
    WorldId by)
{
    // 0. What the hit arm holds meets it first, by its share
    // of the part (items.md version 2, section 7; ours: 300
    // per-mille). Jesse, 2026-12-24: "So the flashlight or
    // smart phone in an agents offhand can be damaged when
    // appropriate."
    std::int32_t on_held = 0;
    if (!hit.ongoing && part >= 0 && hit.amount > 0)
    {
        const Handle item = g.in_hand(target, part);
        if (item && g.store.get<Resist>(item) != nullptr
            && !g.store.get<Resist>(item)->broken
            && static_cast<std::int32_t>(g.rng.below(1000)) < 300)
        {
            const std::int32_t before = g.store.get<Resist>(item)->sdc.cur;
            const Split sp = hit_object(g, item, hit, by);
            const std::int32_t on = before - g.store.get<Resist>(item)->sdc.cur;
            on_held += on;
            std::int32_t through = sp.carry + std::max(0, sp.taken - on);
            if (sp.effective >= 0 && sp.taken - on <= 0)
            {
                through = 0;
            }
            hit.amount = through;
            if (sp.carry > 0)
            {
                hit.pv = sp.carry_pv;
            }
        }
    }
    Harm out;
    if (hit.amount > 0)
    {
        out = hit_being_body(g, target, part, hit, tier, by);
    }
    out.held = on_held;
    // A lost hand drops what it held.
    if (g.store.alive(target) && g.store.get<Body>(target) != nullptr)
    {
        settle_hands(g, target);
    }
    return out;
}

namespace
{

Harm
hit_being_body(
    Game &g,
    Handle target,
    std::int32_t part,
    Hit hit,
    HitTier tier,
    WorldId by)
{
    Harm out;
    Pools *pools = g.store.get<Pools>(target);
    if (pools == nullptr || hit.amount <= 0)
    {
        return out;
    }
    const WorldId whom = g.store.id(target);
    // 1. Worn armour on the part, outermost first.
    if (!hit.ongoing)
    {
        std::vector<std::pair<WornLayer, Handle>> worn;
        for (const Held &x : g.store.held_by(target))
        {
            if (x.how != PlaceKind::worn)
            {
                continue;
            }
            const ItemType *t = g.item_of(x.what);
            if (t && t->armour
                && std::ranges::contains(
                    covered_parts(g, target, x.what),
                    part))
            {
                worn.emplace_back(t->armour->layer, x.what);
            }
        }
        std::ranges::sort(
            worn,
            std::greater<>{},
            [](const auto &p) { return p.first; });
        for (const auto &[layer, item] : worn)
        {
            const ItemType *t = g.item_of(item);
            Resist *r = g.store.get<Resist>(item);
            if (r == nullptr || r->broken
                || hit.amount <= 0)
            {
                continue;
            }
            // Does the hit meet it? By coverage (chance as
            // an aggregator, items.md section 5).
            if (t->armour->coverage < 1000
                && static_cast<std::int32_t>(
                       g.rng.below(1000))
                       >= t->armour->coverage)
            {
                continue;
            }
            const Resistance res = resistance_of(g, item);
            const Split s = penetrate(
                hit.amount,
                hit.pv,
                res[hit.type]);
            const std::int32_t on_layer
                = std::min(s.taken, r->sdc.cur);
            r->sdc.cur -= on_layer;
            out.armour += on_layer;
            log_damage(
                g,
                by,
                g.store.id(item),
                hit,
                on_layer,
                PoolHit::sdc,
                part);
            std::int32_t through
                = s.carry + (s.taken - on_layer);
            if (r->sdc.cur <= 0)
            {
                r->broken = true;
            }
            if (s.effective >= 0 && s.taken - on_layer <= 0)
            {
                // Held: nothing reaches the wearer.
                through = 0;
            }
            hit.amount = through;
            if (s.carry > 0)
            {
                hit.pv = s.carry_pv;
            }
        }
        if (hit.amount <= 0)
        {
            return out;
        }

        // 2. Natural armour: DR and ER only, no SDC.
        Resistance nat;
        if (const Resist *r = g.store.get<Resist>(target))
        {
            nat = r->extra;
        }
        const std::int32_t dr = nat[hit.type];
        const std::int32_t eff = std::max(dr - hit.pv, -3);
        if (eff >= 1)
        {
            hit.amount
                = penetrate(hit.amount, hit.pv, dr).taken;
        }
        else if (
            eff == -3 && hit.type == DamageType::ballistic)
        {
            // 3. Past the cap a projectile exits, with
            // what PV is left and half the damage (ours).
            out.exit = Hit{
                hit.type,
                hit.amount / 2,
                std::max(0, hit.pv - dr - 3),
                hit.lethal,
                false};
        }
    }

    // A debug command's god mode: no damage at all.
    if (g.god != 0 && g.store.id(target) == g.god)
    {
        return out;
    }

    // 4. Pools.
    std::int32_t to_pdc = 0;
    std::int32_t to_hp = 0;
    if (hit.lethal && !hit.ongoing)
    {
        to_hp = hit.amount;
    }
    else
    {
        to_pdc = std::min(hit.amount, pools->pdc.cur);
        to_hp = hit.ongoing ? 0 : hit.amount - to_pdc;
    }
    pools->pdc.cur -= to_pdc;
    to_hp = std::min(to_hp, std::max(pools->hp.cur, 0));
    pools->hp.cur -= to_hp;
    out.pdc = to_pdc;
    out.hp = to_hp;
    log_damage(
        g,
        by,
        whom,
        hit,
        to_pdc,
        PoolHit::pdc,
        part);
    log_damage(g, by, whom, hit, to_hp, PoolHit::hp, part);

    // 5. Marks.
    Conditions *c = g.store.get<Conditions>(target);
    Body *b = g.store.get<Body>(target);
    const std::int32_t wt
        = g.derived(target).wound_threshold;
    if (to_pdc > wt && b != nullptr && c != nullptr)
    {
        b->marks.push_back(
            Mark{
                static_cast<std::uint8_t>(
                    std::max(part, 0)),
                Injury::cut,
                true,
                false,
                g.turn});
        c->add(Condition::wounded);
        g.note(
            Event{
                0,
                EventKind::wound,
                by,
                whom,
                0,
                to_pdc,
                PoolHit::pdc,
                part,
                {}});
    }
    if (to_hp > 0)
    {
        const auto cands
            = candidates(g, target, part, hit, to_hp, tier);
        std::vector<std::int64_t> weights;
        const auto t = static_cast<std::int64_t>(tier);
        for (std::size_t i = 0; i < cands.size(); ++i)
        {
            weights.push_back(
                1 + static_cast<std::int64_t>(i) * t);
        }
        const Injury kind = cands
            [cands.size() == 1 ? 0
                               : g.rng.weighted(weights)];
        injure(g, target, part, kind, by);
        if ((hit.type == DamageType::cut
             || hit.type == DamageType::stab
             || hit.type == DamageType::ballistic)
            && c != nullptr)
        {
            c->add(Condition::bleeding);
        }
    }
    if (pools->hp.cur <= 0)
    {
        out.killed = true;
        g.kill(target, by);
    }
    return out;
}

} // namespace

Split
hit_object(Game &g, Handle target, Hit hit, WorldId by)
{
    Resist *r = g.store.get<Resist>(target);
    Split s;
    if (r == nullptr)
    {
        s.carry = hit.amount;
        s.carry_pv = hit.pv;
        return s;
    }
    const Resistance res = resistance_of(g, target);
    s = penetrate(hit.amount, hit.pv, res[hit.type]);
    const std::int32_t on = std::min(s.taken, r->sdc.cur);
    r->sdc.cur -= on;
    log_damage(
        g,
        by,
        g.store.id(target),
        hit,
        on,
        PoolHit::sdc,
        -1);
    const bool through
        = s.carry > 0 || (s.effective <= 0 && s.taken > 0);
    if (r->sdc.cur <= 0 || (r->sensitive && through))
    {
        r->broken = true;
    }
    return s;
}

Split
hit_cell(
    Game &g,
    std::uint32_t grid,
    TileAbs t,
    Hit hit,
    WorldId by)
{
    Grid *gr = g.map.grid(grid);
    Split s;
    if (gr == nullptr)
    {
        return s;
    }
    Cell c = gr->at(t);
    const TileResist &tr = g.catalog.terrain(c.terrain);
    s = penetrate(hit.amount, hit.pv, tr.resist[hit.type]);
    if (tr.sdc <= 0)
    {
        // Nothing to break (thickness 0): it takes the hit
        // and holds, and only marks (ours).
        if (s.taken > 0 || s.effective >= 2)
        {
            c.state = std::max<std::uint8_t>(
                c.state,
                static_cast<std::uint8_t>(
                    CellState::marked));
            gr->set(t, c);
        }
        return s;
    }
    auto [it, fresh]
        = g.cell_sdc.try_emplace({grid, t}, tr.sdc);
    it->second -= s.taken;
    log_damage(g, by, 0, hit, s.taken, PoolHit::cell, -1);
    if (it->second <= 0)
    {
        const bool hull = g.has_flag(c, "hull")
                          || g.has_flag(c, "airtight");
        g.cell_sdc.erase(it);
        if (tr.broken != 0)
        {
            g.set_cell(grid, t, tr.broken, c.furniture);
        }
        Cell now = gr->at(t);
        now.state
            = static_cast<std::uint8_t>(CellState::broken);
        gr->set(t, now);
        if (g.vessels.contains(grid))
        {
            // The part that made the cell breaks with it.
            for (const Handle part : g.store.with<Item>())
            {
                const Location &pl = g.store.place(part);
                const ItemType *pt = g.item_of(part);
                if (pl.kind == PlaceKind::installed
                    && pl.grid == grid && pl.cell == t && pt
                    && pt->part
                    && pt->part->terrain == c.terrain)
                {
                    if (Resist *pr
                        = g.store.get<Resist>(part))
                    {
                        pr->broken = true;
                        pr->sdc.cur = 0;
                    }
                }
            }
            g.vessels[grid].dirty = true;
        }
        if (hull && g.vessels.contains(grid))
        {
            g.note(
                Event{
                    0,
                    EventKind::breach,
                    by,
                    0,
                    0,
                    0,
                    PoolHit::cell,
                    -1,
                    std::format(
                        "{},{},{}",
                        t.x,
                        t.y,
                        t.z)});
        }
    }
    else
    {
        c.state = static_cast<std::uint8_t>(
            s.taken > 0 ? CellState::damaged
                        : CellState::marked);
        gr->set(t, c);
    }
    return s;
}

Split
hit_furniture(
    Game &g,
    std::uint32_t grid,
    TileAbs t,
    Hit hit,
    WorldId by)
{
    Grid *gr = g.map.grid(grid);
    Split s;
    if (gr == nullptr)
    {
        return s;
    }
    const Cell c = gr->at(t);
    if (c.furniture == 0)
    {
        s.carry = hit.amount;
        s.carry_pv = hit.pv;
        return s;
    }
    const TileResist &fr = g.catalog.furniture(c.furniture);
    s = penetrate(hit.amount, hit.pv, fr.resist[hit.type]);
    if (fr.sdc <= 0)
    {
        return s;
    }
    const std::pair<std::uint32_t, TileAbs> key{
        furniture_sdc_key(grid),
        t};
    auto [it, fresh] = g.cell_sdc.try_emplace(key, fr.sdc);
    it->second -= s.taken;
    log_damage(g, by, 0, hit, s.taken, PoolHit::cell, -1);
    if (it->second <= 0)
    {
        g.cell_sdc.erase(it);
        g.set_cell(grid, t, c.terrain, fr.broken);
    }
    return s;
}

Smash
smash(
    Game &g,
    Handle attacker,
    Handle weapon,
    Handle object,
    std::uint32_t grid,
    TileAbs t,
    Maneuver m)
{
    Smash out;
    const bool power = m.kind == ManeuverKind::power;
    const MeleeSpec *spec
        = melee_of(g, attacker, weapon, power, m.natural);
    const Sheet *as = g.store.get<Sheet>(attacker);
    if (spec == nullptr || as == nullptr)
    {
        return out;
    }
    out.made = true;
    const WorldId by = g.store.id(attacker);
    g.spend_pool(
        attacker,
        false,
        g.tuning.melee_stamina * (power ? 3 : 1));
    const Grid *gr = g.map.grid(grid);
    const bool furniture
        = object == Handle{} && gr != nullptr
          && gr->at(t).furniture != 0;
    out.what = object != Handle{} ? "object"
               : furniture       ? "furniture"
                                 : "terrain";
    const std::uint32_t before_terrain
        = gr != nullptr ? gr->at(t).terrain : 0;
    for (const DamageSpec &d : spec->damage)
    {
        Hit h;
        h.type = d.type;
        h.amount = d.amount;
        if (d.type == DamageType::bash
            || d.type == DamageType::cut)
        {
            h.amount = std::max(
                0,
                h.amount
                    + as->current.modifier(Attr::strength));
        }
        h.amount = scaled(h.amount, HitTier::hit)
                   * (power ? 2 : 1);
        h.pv = d.pv;
        Split sp;
        if (object != Handle{})
        {
            sp = hit_object(g, object, h, by);
            if (const Resist *r = g.store.get<Resist>(object))
            {
                out.broke = out.broke || r->broken;
            }
        }
        else if (furniture)
        {
            sp = hit_furniture(g, grid, t, h, by);
            const Grid *now = g.map.grid(grid);
            out.broke = out.broke
                        || (now != nullptr
                            && now->at(t).furniture == 0);
        }
        else
        {
            sp = hit_cell(g, grid, t, h, by);
            const Grid *now = g.map.grid(grid);
            out.broke = out.broke
                        || (now != nullptr
                            && now->at(t).terrain
                                   != before_terrain);
        }
        out.taken += sp.taken;
    }
    return out;
}

void
tick_conditions(Game &g, Handle h)
{
    Conditions *c = g.store.get<Conditions>(h);
    Pools *p = g.store.get<Pools>(h);
    if (c == nullptr || p == nullptr)
    {
        return;
    }
    const std::int32_t bleed
        = c->stacks(Condition::bleeding);
    // The debug command's god mode takes no damage, a
    // bleed's included.
    if (bleed > 0 && !(g.god != 0 && g.store.id(h) == g.god))
    {
        const WorldId me = g.store.id(h);
        if (!p->pdc.empty())
        {
            const std::int32_t took = p->pdc.spend(bleed);
            g.note(
                Event{
                    0,
                    EventKind::damage,
                    0,
                    me,
                    static_cast<std::int32_t>(
                        DamageType::cut),
                    took,
                    PoolHit::pdc,
                    -1,
                    "bleed"});
        }
        else if (g.turn % 10 == 0)
        {
            // Once PDC is empty, 1 HP every 10 turns, as
            // one ongoing injury until treated ("One
            // injury").
            if (!p->bleed_injury)
            {
                p->bleed_injury = true;
                if (Body *b = g.store.get<Body>(h))
                {
                    b->marks.push_back(
                        Mark{
                            0,
                            Injury::internal,
                            false,
                            false,
                            g.turn});
                }
                c->add(Condition::injured);
                g.note(
                    Event{
                        0,
                        EventKind::injury,
                        0,
                        me,
                        static_cast<std::int32_t>(
                            Injury::internal),
                        1,
                        PoolHit::hp,
                        -1,
                        "bleed"});
            }
            p->hp.cur -= 1;
            g.note(
                Event{
                    0,
                    EventKind::damage,
                    0,
                    me,
                    static_cast<std::int32_t>(
                        DamageType::cut),
                    1,
                    PoolHit::hp,
                    -1,
                    "bleed"});
            if (p->hp.cur <= 0)
            {
                g.kill(h, 0);
                return;
            }
        }
    }
    // Timed conditions run down.
    for (ConditionAt &a : c->list)
    {
        if (a.turns > 0)
        {
            --a.turns;
        }
    }
    std::erase_if(
        c->list,
        [](const ConditionAt &a) { return a.turns == 0; });
}

std::int32_t
treat(
    Game &g,
    Handle medic,
    Handle patient,
    std::int32_t outcome)
{
    static_cast<void>(medic);
    Conditions *c = g.store.get<Conditions>(patient);
    if (c == nullptr)
    {
        return 0;
    }
    const std::int32_t band = outcome_band(outcome);
    if (band <= 0)
    {
        return 0;
    }
    const std::int32_t stopped
        = c->remove(Condition::bleeding, band);
    if (c->stacks(Condition::bleeding) == 0)
    {
        if (Pools *p = g.store.get<Pools>(patient))
        {
            p->bleed_injury = false;
        }
    }
    if (Body *b = g.store.get<Body>(patient))
    {
        for (Mark &m : b->marks)
        {
            if (m.wound)
            {
                m.treated = true;
            }
        }
    }
    return stopped;
}

std::int32_t
condition_term(const Game &g, Handle h)
{
    const Conditions *c = g.store.get<Conditions>(h);
    if (c == nullptr)
    {
        return 0;
    }
    std::int32_t t
        = -std::min(5, c->stacks(Condition::injured));
    if (c->stacks(Condition::fatigued) > 0
        || c->stacks(Condition::mental_fog) > 0)
    {
        t -= 2;
    }
    if (c->stacks(Condition::exhausted) > 0)
    {
        t -= 5;
    }
    return t;
}

const MeleeSpec *
melee_of(
    const Game &g,
    Handle attacker,
    Handle weapon,
    bool power,
    std::int32_t natural)
{
    if (natural >= 0)
    {
        if (const Species *sp = g.species_of(attacker);
            sp && static_cast<std::size_t>(natural) < sp->natural_attacks.size())
        {
            return &sp->natural_attacks[static_cast<std::size_t>(natural)];
        }
    }
    if (weapon)
    {
        if (const ItemType *t = g.item_of(weapon);
            t && t->melee)
        {
            return &*t->melee;
        }
    }
    if (const Species *sp = g.species_of(attacker);
        sp && !sp->natural_attacks.empty())
    {
        if (!power)
        {
            return &sp->natural_attacks.front();
        }
        // A power attack with the body: its strongest
        // natural attack (a kick before a fist).
        const MeleeSpec *best = &sp->natural_attacks.front();
        auto total = [](const MeleeSpec &m)
        {
            std::int32_t t = 0;
            for (const DamageSpec &d : m.damage)
            {
                t += d.amount;
            }
            return t;
        };
        for (const MeleeSpec &m : sp->natural_attacks)
        {
            if (total(m) > total(*best))
            {
                best = &m;
            }
        }
        return best;
    }
    return nullptr;
}

namespace
{

/// What its stance or its controller answers, and what
/// it can afford.
Reaction
choose_reaction(
    Game &g,
    Handle defender,
    Handle attacker,
    bool ranged,
    std::int32_t counter_cost)
{
    const ActorState *a = g.store.get<ActorState>(defender);
    if (a == nullptr || !g.can_act(defender))
    {
        return Reaction::none;
    }
    Reaction r = a->stance;
    if (g.ask_reaction)
    {
        if (auto asked
            = g.ask_reaction(defender, attacker, ranged))
        {
            r = *asked;
        }
    }
    const std::int32_t cost = r == Reaction::dodge  ? 25
                              : r == Reaction::roll ? 10
                              : r == Reaction::counter
                                  ? counter_cost
                              : r == Reaction::cover ? 50
                                                     : 0;
    if (r != Reaction::none && a->points < cost)
    {
        return Reaction::none;
    }
    if (ranged
        && (r == Reaction::dodge || r == Reaction::roll
            || r == Reaction::counter))
    {
        // No dodging bullets and beams; only cover.
        return Reaction::none;
    }
    if (!ranged && r == Reaction::cover)
    {
        return Reaction::none;
    }
    return r;
}

void
pay_reaction(
    Game &g,
    Handle defender,
    Reaction r,
    std::int32_t counter_cost)
{
    ActorState *a = g.store.get<ActorState>(defender);
    if (a == nullptr)
    {
        return;
    }
    a->points -= r == Reaction::dodge     ? 25
                 : r == Reaction::roll    ? 10
                 : r == Reaction::counter ? counter_cost
                 : r == Reaction::cover   ? 50
                                          : 0;
}

std::int32_t
near_swing(
    Game &g,
    std::int32_t attack,
    std::int32_t defence)
{
    if (std::abs(attack - defence) <= 2)
    {
        return g.rng.between(-1, 1);
    }
    return 0;
}

std::int32_t
size_term(SizeClass s)
{
    constexpr std::array<std::int32_t, 6>
        t{4, 2, 0, -2, -4, -6};
    return t[static_cast<std::size_t>(s)];
}

} // namespace

AttackResult
melee_attack(
    Game &g,
    Handle attacker,
    Handle weapon,
    Handle target,
    Maneuver m,
    bool is_counter)
{
    AttackResult res;
    const bool power = m.kind == ManeuverKind::power;
    const MeleeSpec *spec
        = melee_of(g, attacker, weapon, power, m.natural);
    const Sheet *as = g.store.get<Sheet>(attacker);
    const Sheet *ts = g.store.get<Sheet>(target);
    const Pools *ap = g.store.get<Pools>(attacker);
    if (spec == nullptr || as == nullptr || ap == nullptr
        || !g.is_living(target))
    {
        return res;
    }
    res.made = true;
    const WorldId by = g.store.id(attacker);
    const WorldId whom = g.store.id(target);
    g.note(
        Event{
            0,
            EventKind::attack,
            by,
            whom,
            static_cast<std::int32_t>(m.kind),
            0,
            PoolHit::none,
            m.part,
            {}});

    // Attack total (note 10).
    std::int32_t attack
        = as->current.modifier(Attr::dexterity)
          + as->skills.level(
              skill::melee,
              spec->specialization)
          + ap->stamina.modifier()
          + condition_term(g, attacker) + spec->accuracy;
    // The grip and the hand (items.md version 2, section 6):
    // a weapon's own attack, not a natural one.
    if (const ItemType *wt = g.item_of(weapon);
        wt != nullptr && wt->melee && spec == &*wt->melee)
    {
        attack += grip_terms(g, attacker, weapon).accuracy;
    }
    switch (m.kind)
    {
        case ManeuverKind::called:
        {
            const BodyPlan *plan = g.plan_of(target);
            const bool vital
                = plan && m.part >= 0
                  && plan->parts[static_cast<std::size_t>(
                                     m.part)]
                         .vital;
            attack += vital ? -6 : -4;
            break;
        }
        case ManeuverKind::disarm:
        case ManeuverKind::trip:
            attack -= 2;
            break;
        default:
            break;
    }
    const Conditions *ac
        = g.store.get<Conditions>(attacker);
    const Conditions *tc = g.store.get<Conditions>(target);
    if (ac && ac->stacks(Condition::prone) > 0)
    {
        attack -= 2;
    }
    if (tc && tc->stacks(Condition::prone) > 0)
    {
        attack += 2;
    }
    res.attack = attack;

    // The defender's answer.
    const std::int32_t counter_cost = [&]
    {
        const MeleeSpec *ds
            = melee_of(g, target, g.wielded(target));
        return ds ? ds->ap_cost : 100;
    }();
    const auto aware = g.awareness(target, attacker);
    Reaction r = Reaction::none;
    bool unaware = aware < Game::Awareness::knows_where;
    if (!unaware)
    {
        r = choose_reaction(
            g,
            target,
            attacker,
            false,
            counter_cost);
        if (is_counter && r == Reaction::counter)
        {
            // A counter can't be countered (ours).
            r = Reaction::dodge;
            const ActorState *ta
                = g.store.get<ActorState>(target);
            if (ta == nullptr || ta->points < 25)
            {
                r = Reaction::none;
            }
        }
    }
    else if (ts && ts->has(Proficiency::combat_reflexes))
    {
        // Special training lets it roll with what it
        // didn't see coming (resolution.md, section 7).
        const ActorState *ta
            = g.store.get<ActorState>(target);
        if (ta && ta->points >= 10 && g.can_act(target))
        {
            r = Reaction::roll;
            unaware = false;
        }
    }
    const bool helpless = !g.can_act(target);
    std::int32_t defence = 0;
    ActorState *ta = g.store.get<ActorState>(target);
    const std::int32_t feint = ta ? ta->reaction_term : 0;
    switch (r)
    {
        case Reaction::dodge:
            defence = ts->skills.level(skill::dodge)
                      + ts->current.modifier(Attr::speed)
                      + condition_term(g, target) + feint;
            break;
        case Reaction::roll:
            defence
                = ts->skills.level(skill::dodge)
                  + ts->current.modifier(Attr::dexterity)
                  + condition_term(g, target) + feint;
            break;
        default:
            defence = helpless  ? -10
                      : unaware ? -6
                                : ts->current.modifier(
                                      Attr::dexterity)
                                      - 3;
            break;
    }
    if (r != Reaction::none)
    {
        pay_reaction(g, target, r, counter_cost);
        res.reacted = true;
        if (ta)
        {
            ta->reaction_term = 0;
        }
        g.note(
            Event{
                0,
                EventKind::reaction,
                whom,
                by,
                static_cast<std::int32_t>(r),
                0,
                PoolHit::none,
                -1,
                {}});
    }
    res.reaction = r;
    res.defence = defence;
    res.outcome
        = attack - defence + near_swing(g, attack, defence);
    res.band = outcome_band(res.outcome);
    res.tier = tier_of(res.band);
    if (r == Reaction::roll)
    {
        if (res.tier == HitTier::miss)
        {
            res.tier = HitTier::graze;
        }
    }

    // Costs and practice (the act's points are the
    // verb's).
    g.spend_pool(
        attacker,
        false,
        g.tuning.melee_stamina * (power ? 3 : 1));
    if (Sheet *s = g.store.get<Sheet>(attacker))
    {
        s->skills.practise(
            skill::melee,
            spec->specialization,
            practice_xp(res.outcome, res.defence),
            g.day());
    }
    if (r == Reaction::dodge || r == Reaction::roll)
    {
        if (Sheet *s = g.store.get<Sheet>(target))
        {
            s->skills.practise(
                skill::dodge,
                0,
                practice_xp(-res.outcome, res.attack),
                g.day());
        }
    }

    if (m.kind == ManeuverKind::feint && ta)
    {
        ta->reaction_term = -4;
    }
    if (res.tier == HitTier::miss)
    {
        g.note(
            Event{
                0,
                EventKind::miss,
                by,
                whom,
                res.outcome,
                0,
                PoolHit::none,
                -1,
                {}});
    }
    else if (m.kind != ManeuverKind::feint)
    {
        res.part
            = m.kind == ManeuverKind::called && m.part >= 0
                  ? m.part
                  : pick_part(g, target);
        const BodyPlan *plan = g.plan_of(target);
        const bool vital
            = m.kind == ManeuverKind::called && plan
              && res.part >= 0
              && plan->parts[static_cast<std::size_t>(
                                 res.part)]
                     .vital;
        g.note(
            Event{
                0,
                EventKind::hit,
                by,
                whom,
                static_cast<std::int32_t>(res.tier),
                res.outcome,
                PoolHit::none,
                res.part,
                {}});
        for (const DamageSpec &d : spec->damage)
        {
            Hit h;
            h.type = d.type;
            h.amount = d.amount;
            if (d.type == DamageType::bash
                || d.type == DamageType::cut)
            {
                h.amount = std::max(
                    0,
                    h.amount
                        + as->current.modifier(
                            Attr::strength));
            }
            h.amount = scaled(h.amount, res.tier)
                       * (power ? 2 : 1);
            h.pv = d.pv;
            h.lethal
                = res.tier == HitTier::critical || vital;
            const Harm harm = hit_being(
                g,
                target,
                res.part,
                h,
                res.tier,
                by);
            res.harm.hp += harm.hp;
            res.harm.pdc += harm.pdc;
            res.harm.armour += harm.armour;
            res.harm.killed
                = res.harm.killed || harm.killed;
            if (!g.is_living(target))
            {
                break;
            }
        }
        if (res.band >= 2 && g.is_living(target))
        {
            if (m.kind == ManeuverKind::trip)
            {
                g.store.get<Conditions>(target)->set(
                    Condition::prone,
                    true);
            }
            else if (m.kind == ManeuverKind::disarm)
            {
                if (const Handle w = g.wielded(target))
                {
                    g.store.move(w, g.store.place(target));
                }
            }
        }
    }

    // A counter: the defender answers at once.
    if (r == Reaction::counter && g.can_act(target)
        && g.is_living(attacker))
    {
        res.countered = true;
        melee_attack(
            g,
            target,
            g.wielded(target),
            attacker,
            {},
            true);
    }
    return res;
}

std::int32_t
shot_total(
    const Game &g,
    Handle shooter,
    const RangedSpec &r)
{
    const Sheet *s = g.store.get<Sheet>(shooter);
    const Pools *p = g.store.get<Pools>(shooter);
    const ActorState *a = g.store.get<ActorState>(shooter);
    if (s == nullptr || p == nullptr)
    {
        return 0;
    }
    return s->current.modifier(Attr::dexterity)
           + s->skills.level(
               skill::marksmanship,
               r.specialization)
           + p->focus.modifier()
           + condition_term(g, shooter) + r.accuracy
           + (a ? std::min(a->aim, r.aim_max) - a->recoil
                : 0);
}

std::int32_t
shot_difficulty(
    const Game &g,
    Handle shooter,
    const RangedSpec &r,
    Handle target)
{
    const std::int32_t d = g.distance(shooter, target);
    std::int32_t diff = d / std::max(1, r.range_increment);
    if (const Footprint *f = g.store.get<Footprint>(target))
    {
        diff += size_term(f->size);
    }
    if (const ActorState *a
        = g.store.get<ActorState>(target);
        a && a->moved_this_turn)
    {
        diff += 2;
    }
    // Cover: furniture in the last cell before the target
    // gives half cover, +2 (ours for Sprint 3).
    const Location &ps
        = g.store.place(g.store.outermost(shooter));
    const Location &pt
        = g.store.place(g.store.outermost(target));
    if (ps.kind == PlaceKind::grid
        && pt.kind == PlaceKind::grid)
    {
        const auto path = Game::line(ps.cell, pt.cell);
        if (path.size() >= 2)
        {
            const Cell c
                = g.cell(pt.grid, path[path.size() - 2]);
            if (c.furniture != 0)
            {
                diff += 2;
            }
        }
    }
    return diff;
}

std::int32_t
spread_of(
    const Game &g,
    Handle shooter,
    const RangedSpec &r,
    Handle target)
{
    const std::int32_t inc
        = g.distance(shooter, target)
          / std::max(1, r.range_increment);
    return std::max(0, inc - 3);
}

std::int32_t
hit_chance(
    std::int32_t total,
    std::int32_t difficulty,
    std::int32_t k) noexcept
{
    std::int32_t hits = 0;
    for (std::int32_t s = -k; s <= k; ++s)
    {
        if (outcome_band(total - difficulty + s) > 0)
        {
            ++hits;
        }
    }
    return hits * 1000 / (2 * k + 1);
}

namespace
{

/// Try to take cover from a shooter: a free cell beside
/// the defender that breaks the shooter's line of sight
/// (resolution.md, section 5; ours for the search).
bool
take_cover(Game &g, Handle defender, Handle shooter)
{
    const Sheet *s = g.store.get<Sheet>(defender);
    if (s == nullptr)
    {
        return false;
    }
    std::int32_t enc = 0;
    for (const Held &x : g.store.held_by(defender))
    {
        if (x.how == PlaceKind::worn)
        {
            if (const ItemType *t = g.item_of(x.what);
                t && t->armour)
            {
                enc += t->armour->encumbrance;
            }
        }
    }
    const std::int32_t ready
        = s->current.modifier(Attr::speed)
          + s->current.modifier(Attr::dexterity)
          + s->skills.level(skill::dodge) - enc / 10;
    if (ready < 0)
    {
        return false;
    }
    const Location here = g.store.place(defender);
    const Location there
        = g.store.place(g.store.outermost(shooter));
    for (int h = 0; h < 8; ++h)
    {
        const TileAbs c
            = here.cell
              + headings[static_cast<std::size_t>(h)];
        if (g.move_cost(here.grid, c) <= 0)
        {
            continue;
        }
        bool free = true;
        for (const Handle o : g.store.at(here.grid, c))
        {
            if (const Footprint *f
                = g.store.get<Footprint>(o);
                f && f->blocks && o != defender)
            {
                free = false;
            }
        }
        if (free
            && !g.line_of_sight(here.grid, there.cell, c))
        {
            Location to = here;
            to.cell = c;
            g.store.move(defender, to);
            return true;
        }
    }
    return false;
}

/// Resolve one projectile against the first thing on its
/// line past `from`, up to `range` steps: a being or a
/// cell that blocks. The attack total is against a fixed
/// difficulty (a miss flying on: +5).
void
fly_on(
    Game &g,
    WorldId by,
    std::uint32_t grid,
    TileAbs from,
    TileAbs toward,
    Hit hit,
    std::int32_t total,
    std::int32_t difficulty,
    std::int32_t range,
    Handle skip)
{
    if (hit.amount <= 0)
    {
        return;
    }
    // Extend the line from `from` through `toward` out to
    // range.
    const std::int32_t dx = toward.x - from.x;
    const std::int32_t dy = toward.y - from.y;
    const std::int32_t n
        = std::max(std::abs(dx), std::abs(dy));
    if (n == 0)
    {
        return;
    }
    const TileAbs far{
        from.x + dx * range / n,
        from.y + dy * range / n,
        from.z};
    const auto path = Game::line(from, far);
    for (const TileAbs c : path)
    {
        if (Game::steps(c, toward) == 0)
        {
            continue;
        }
        if (!g.see_through(grid, c)
            || g.move_cost(grid, c) <= 0)
        {
            if (g.cell(grid, c) != off_map_cell)
            {
                hit_cell(g, grid, c, hit, by);
            }
            return;
        }
        for (const Handle o : g.store.at(grid, c))
        {
            if (o == skip || !g.is_living(o))
            {
                continue;
            }
            const std::int32_t outcome = total - difficulty;
            const HitTier tier
                = tier_of(outcome_band(outcome));
            if (tier == HitTier::miss)
            {
                continue;
            }
            Hit h = hit;
            h.amount = scaled(hit.amount, tier);
            hit_being(g, o, pick_part(g, o), h, tier, by);
            return;
        }
    }
}

} // namespace

std::vector<AttackResult>
ranged_attack(
    Game &g,
    Handle shooter,
    Handle gun,
    Handle target,
    std::int32_t shots)
{
    std::vector<AttackResult> out;
    const ItemType *gt = g.item_of(gun);
    Item *gi = g.store.get<Item>(gun);
    ActorState *sa = g.store.get<ActorState>(shooter);
    if (gt == nullptr || !gt->ranged || gi == nullptr
        || sa == nullptr)
    {
        return out;
    }
    // The grip and the hand: a rifle in one hand loses
    // accuracy and range (Jesse, 2026-12-24: "their
    // effective range drops").
    RangedSpec r = *gt->ranged;
    {
        const GripTerms terms = grip_terms(g, shooter, gun);
        r.accuracy += terms.accuracy;
        r.range_increment = std::max(1, r.range_increment - terms.range);
    }
    const WorldId by = g.store.id(shooter);
    // Component tables are dense: a hit can destroy a
    // component and move another, so look these up anew
    // after every hit.
    static_cast<void>(gi);
    static_cast<void>(sa);
    g.spend_pool(shooter, true, g.tuning.ranged_focus);
    bool cover_tried = false;
    for (std::int32_t s = 0; s < shots; ++s)
    {
        AttackResult res;
        if (gi->charges == 0 || gi->ammo == 0
            || !g.is_living(target))
        {
            break;
        }
        const ItemType &ammo = g.catalog.item(gi->ammo);
        --gi->charges;
        res.made = true;
        const WorldId whom = g.store.id(target);
        g.note(
            Event{
                0,
                EventKind::attack,
                by,
                whom,
                -1,
                0,
                PoolHit::none,
                -1,
                "shot"});

        // The target may take cover once, if it knows of
        // the shooter.
        if (!cover_tried
            && g.awareness(target, shooter)
                   >= Game::Awareness::knows_where)
        {
            cover_tried = true;
            const Reaction want = choose_reaction(
                g,
                target,
                shooter,
                true,
                0);
            if (want == Reaction::cover
                && take_cover(g, target, shooter))
            {
                pay_reaction(g, target, Reaction::cover, 0);
                res.reaction = Reaction::cover;
                res.reacted = true;
                g.note(
                    Event{
                        0,
                        EventKind::reaction,
                        whom,
                        by,
                        static_cast<std::int32_t>(
                            Reaction::cover),
                        0,
                        PoolHit::none,
                        -1,
                        {}});
            }
        }
        const Location &ps
            = g.store.place(g.store.outermost(shooter));
        const Location &pt
            = g.store.place(g.store.outermost(target));
        if (!g.line_of_sight(ps.grid, ps.cell, pt.cell))
        {
            // The shot doesn't happen: no line of fire.
            g.note(
                Event{
                    0,
                    EventKind::miss,
                    by,
                    whom,
                    0,
                    0,
                    PoolHit::none,
                    -1,
                    "no line of fire"});
            out.push_back(res);
            continue;
        }
        res.attack = shot_total(g, shooter, r);
        res.defence
            = shot_difficulty(g, shooter, r, target);
        const std::int32_t k
            = spread_of(g, shooter, r, target);
        res.outcome = res.attack - res.defence;
        if (k > 0)
        {
            res.chance
                = hit_chance(res.attack, res.defence, k);
            res.outcome += g.rng.between(-k, k);
        }
        res.band = outcome_band(res.outcome);
        res.tier = tier_of(res.band);
        sa->recoil += r.recoil;
        if (Sheet *sh = g.store.get<Sheet>(shooter))
        {
            sh->skills.practise(
                skill::marksmanship,
                r.specialization,
                practice_xp(res.outcome, res.defence),
                g.day());
        }
        Hit base;
        if (ammo.ammo && !ammo.ammo->damage.empty())
        {
            const DamageSpec &d = ammo.ammo->damage.front();
            base = Hit{
                d.type,
                d.amount,
                d.pv,
                d.type == DamageType::ballistic,
                false};
        }
        if (res.tier == HitTier::miss)
        {
            g.note(
                Event{
                    0,
                    EventKind::miss,
                    by,
                    whom,
                    res.outcome,
                    0,
                    PoolHit::none,
                    -1,
                    "shot"});
            fly_on(
                g,
                by,
                ps.grid,
                ps.cell,
                pt.cell,
                base,
                res.attack,
                res.defence + 5,
                r.range_max,
                target);
        }
        else
        {
            res.part = pick_part(g, target);
            g.note(
                Event{
                    0,
                    EventKind::hit,
                    by,
                    whom,
                    static_cast<std::int32_t>(res.tier),
                    res.outcome,
                    PoolHit::none,
                    res.part,
                    "shot"});
            Hit h = base;
            h.amount = scaled(base.amount, res.tier);
            h.lethal
                = h.lethal || res.tier == HitTier::critical;
            res.harm = hit_being(
                g,
                target,
                res.part,
                h,
                res.tier,
                by);
            if (res.harm.exit.amount > 0)
            {
                // Carry on along the line of fire past the
                // target.
                const TileAbs beyond{
                    pt.cell.x + (pt.cell.x - ps.cell.x),
                    pt.cell.y + (pt.cell.y - ps.cell.y),
                    pt.cell.z};
                fly_on(
                    g,
                    by,
                    ps.grid,
                    pt.cell,
                    beyond,
                    res.harm.exit,
                    res.attack,
                    res.defence + 5,
                    r.range_max,
                    target);
            }
        }
        out.push_back(res);
    }
    return out;
}

Ledger
ledger(const Game &g, WorldId whom)
{
    Ledger l;
    for (const Event &e : g.log)
    {
        if (e.kind == EventKind::damage && e.whom == whom)
        {
            if (e.pool == PoolHit::hp)
            {
                l.hp += e.amount;
            }
            else if (e.pool == PoolHit::pdc)
            {
                l.pdc += e.amount;
            }
        }
    }
    return l;
}

Resistance
item_resistance(const Game &g, Handle item)
{
    return resistance_of(g, item);
}

} // namespace sqgame
