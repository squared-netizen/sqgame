// sqgame.catalog: Sprint 3's records as typed values, read
// once from a load (Content), so the systems that run
// every turn never read JSON.
//
// Each table is indexed by the record's integer id (its
// number, from 1): index 0 is none. A structure's field
// that a record leaves out is read with the default its
// schema states (sqgame.kinds). The catalog also checks
// what a schema can't: body part names and parents,
// shares that add up, core skills left as they are,
// signals that exist.

export module sqgame.catalog;

import std;
import sq.data;
import sqgame.lists;
import sqgame.records;
import sqgame.rules;

export namespace sqgame
{

/// A resistance step per damage type: DR for physical
/// types, ER for energy (damage.md, section 3).
struct Resistance
{
    std::array<std::int8_t, damage_type_count> step{};

    [[nodiscard]] std::int32_t
    operator[](DamageType t) const noexcept
    {
        return step[static_cast<std::size_t>(t)];
    }

    void
    set(DamageType t, std::int32_t v) noexcept
    {
        step[static_cast<std::size_t>(t)]
            = static_cast<std::int8_t>(v);
    }

    /// Each type's step added to this one.
    void
    add(const Resistance &o) noexcept
    {
        for (std::size_t i = 0; i < step.size(); ++i)
        {
            step[i] = static_cast<std::int8_t>(
                step[i] + o.step[i]);
        }
    }

    friend constexpr bool
    operator==(const Resistance &, const Resistance &)
        = default;
};

/// One damage instance as data writes it.
struct DamageSpec
{
    DamageType type = DamageType::bash;
    std::int32_t amount = 0;
    std::int32_t pv = 0;
};

/// A melee attack: an item's role or a natural attack.
struct MeleeSpec
{
    std::string name;
    std::uint8_t specialization = 0;
    std::int32_t accuracy = 0;
    std::int32_t ap_cost = 100;
    std::int32_t reach = 1;
    std::vector<DamageSpec> damage;
};

struct RangedSpec
{
    std::uint8_t specialization = 0;
    std::string ammo_type;
    std::int32_t accuracy = 0;
    std::int32_t range_increment = 1;
    std::int32_t range_max = 1;
    std::int32_t recoil = 0;
    std::int32_t aim_max = 3;
    std::int32_t ap_cost = 100;
    std::int32_t burst = 0;
    std::int32_t magazine = 0;
};

struct AmmoSpec
{
    std::string ammo_type;
    std::vector<DamageSpec> damage;
};

struct ArmourSpec
{
    WornLayer layer = WornLayer::normal;
    std::vector<std::string> covers;
    std::int32_t coverage = 1000;
    std::int32_t encumbrance = 0;
    Resistance resist;
    std::int32_t sdc = 0;
    /// covers one of a pair of parts (a watch); `covers`
    /// names the left one (items.md version 2, section 8)
    bool sided = false;
    /// action points to put it on and take it off (0: the
    /// engine's cost from its size, mass and layer)
    std::int32_t don_ap = 0;
    std::int32_t doff_ap = 0;
};

struct PocketSpec
{
    PocketType type = PocketType::container;
    /// what the player sees ("left trouser pocket")
    std::string name;
    std::int64_t max_volume_ml = 0;
    std::int64_t max_weight_g = 0;
    std::int64_t max_length_mm = 0;
    bool rigid = false;
    bool watertight = false;
    bool airtight = false;
    std::vector<std::string> ammo_types;
    std::int32_t capacity = 0;
    /// a holster's or well's limit: only these item
    /// records (numbers) or categories go in
    std::vector<std::uint32_t> item_kinds;
    std::vector<std::string> categories;
    /// action points to take an item out at best (CDDA's
    /// `moves`)
    std::int32_t reach_ap = 50;
    /// per-mille of the contents' volume that adds to the
    /// wearer's encumbrance
    std::int32_t volume_encumbrance = 1000;
};

/// How an item sits in the hands (items.md version 2,
/// section 6): `hands`, and the integer terms for the off
/// hand and for a two-handed item in one hand.
struct WieldSpec
{
    std::int32_t hands = 1;
    /// a light weapon: a smaller off-hand penalty
    bool light = false;
    /// made for the off hand: these cut its penalty
    std::int32_t off_hand_accuracy = 0;
    std::int32_t off_hand_ap_pct = 0;
    /// a two-handed item held in one hand loses these
    std::int32_t one_hand_accuracy = 2;
    std::int32_t one_hand_reach = 0;
    std::int32_t one_hand_range = 0;
    std::int32_t one_hand_ap = 20;
};

struct PartSpec
{
    PartRole role = PartRole::frame;
    /// bits of Side
    std::uint8_t sides = 0;
    std::int32_t max_velocity = 0;
    std::int32_t grip = 1000;
    std::int64_t power_w = 0;
    std::int32_t seats = 0;
    bool belt = false;
    SkillId skill = skill::driving;
    std::uint8_t specialization = 0;
    std::int64_t capacity = 0;
    /// the terrain and furniture it gives its cell (0:
    /// none)
    std::uint32_t terrain = 0;
    std::uint32_t furniture = 0;
};

struct Material
{
    std::string id;
    std::int32_t density = 1000;
    Resistance resist;
    std::int32_t sdc_per_10mm = 0;
};

/// An item record (items.md).
struct ItemType
{
    std::string id;
    std::string name;
    std::string description;
    /// the material with the largest portion (0: none)
    std::uint32_t main_material = 0;
    std::int64_t mass_g = 0;
    std::int64_t volume_ml = 0;
    std::int64_t length_mm = 0;
    std::int32_t thickness_mm = 1;
    std::int32_t stack_max = 1;
    bool sensitive = false;
    /// hard to hold: slow to pick up (Jesse, 2026-12-24:
    /// "flags like slippery, extremely small")
    bool slippery = false;
    /// extremely small: fiddly to pick up
    bool tiny = false;
    std::optional<MeleeSpec> melee;
    std::optional<RangedSpec> ranged;
    std::optional<AmmoSpec> ammo;
    std::optional<ArmourSpec> armour;
    std::vector<PocketSpec> pockets;
    std::int32_t hands = 0;
    /// the wield role's terms (hands mirrored above)
    WieldSpec wield;
    /// what kind of thing it is, for pocket rules
    /// ("weapon", "ammo", "clothing", ...)
    std::string category;
    std::optional<PartSpec> part;
    /// its own resistance and SDC: the record's, or its
    /// main material's
    Resistance resist;
    std::int32_t sdc = 0;
};

struct LayerSpec
{
    Tissue tissue = Tissue::skin;
    std::uint32_t material = 0;
    std::int32_t thickness_mm = 0;
};

struct BodyPart
{
    std::string id;
    /// index of its parent part, or -1
    std::int32_t parent = -1;
    std::int32_t size = 0;
    /// bits of BodyFunction
    std::uint16_t functions = 0;
    std::vector<LayerSpec> layers;
    bool vital = false;
    /// its pair (a left arm's right arm), or -1
    std::int32_t pair = -1;

    [[nodiscard]] bool
    does(BodyFunction f) const noexcept
    {
        return (functions
                & (1u << static_cast<unsigned>(f)))
               != 0;
    }

    [[nodiscard]] bool
    has(Tissue t) const noexcept
    {
        return std::ranges::any_of(
            layers,
            [t](const LayerSpec &l)
            { return l.tissue == t; });
    }
};

struct BodyPlan
{
    std::string id;
    std::vector<BodyPart> parts;
    /// the primary hand's part, or -1 when it has no hand
    std::int32_t primary = -1;

    /// The index of part `id`, or -1.
    [[nodiscard]] std::int32_t
    part(std::string_view id) const noexcept;
};

struct Stage
{
    std::string id;
    std::int64_t start_days = 0;
    std::int32_t stamina_tolerance = 0;
    std::int32_t focus_tolerance = 0;
};

/// A species record (entity-model.md, section 4).
struct Species
{
    std::string id;
    std::string name;
    std::string description;
    Subtype subtype = Subtype::human;
    CreatureType type = CreatureType::humanoid;
    std::uint32_t plan = 0;
    SizeClass size = SizeClass::medium;
    std::int32_t side = 1;
    std::int32_t height = 1;
    Bases bases;
    Attributes attributes;
    std::int32_t sight = 60;
    std::int32_t hearing = 30;
    std::vector<MeleeSpec> natural_attacks;
    Resistance natural;
    Behaviour behaviour = Behaviour::wander;
    std::int32_t radius = 8;
    /// bits of Subtype
    std::uint32_t prey = 0;
    std::int32_t flee_below = 0;
    std::vector<Stage> stages;
    /// both hands work as the primary (items.md version 2,
    /// section 6)
    bool ambidextrous = false;
};

struct SkillInfo
{
    SkillId id = 0;
    std::string name;
    bool visible = true;
    Attr attribute = Attr::iq;
    SkillKind kind = SkillKind::technical;
    bool conceals_failure = false;
};

/// What a consideration reads: an engine signal or a
/// trait by index (engine traits first).
struct SignalRef
{
    bool is_trait = false;
    Signal signal = Signal::fear;
    std::uint16_t trait = 0;
};

struct Consideration
{
    SignalRef signal;
    /// integer points (in, per-mille out), sorted by in
    std::vector<std::pair<std::int32_t, std::int32_t>>
        curve;
    std::int32_t weight = 0;
};

/// Read a curve at x: piecewise linear between its
/// points, flat beyond the ends.
[[nodiscard]] std::int32_t
curve_at(
    std::span<const std::pair<std::int32_t, std::int32_t>>
        c,
    std::int32_t x) noexcept;

struct OfferInfo
{
    std::string id;
    OfferSource source = OfferSource::idle;
    Verb act = Verb::wait;
    OfferTarget target = OfferTarget::source;
    OfferBand band = OfferBand::idle;
    Domain domain = Domain::combat;
    std::int32_t base = 0;
    std::vector<Consideration> considerations;
};

struct VehicleCell
{
    std::int32_t x = 0;
    std::int32_t y = 0;
    std::int32_t z = 0;
    /// item numbers, frame first
    std::vector<std::uint32_t> parts;
};

struct VehicleType
{
    std::string id;
    std::string name;
    std::vector<VehicleCell> cells;
    std::int32_t handling = 2;
    std::int32_t handling_falls = 5;
    bool snap_turn = false;
    bool space = false;
};

/// What the systems need of a terrain or furniture
/// record: its resistance, and how it is crossed.
struct TileResist
{
    Resistance resist;
    std::int32_t sdc = 0;
    /// the record it becomes when broken (0: none)
    std::uint32_t broken = 0;
    /// moves to cross it (terrain: 0 can't be crossed;
    /// furniture: added)
    std::int32_t move_cost = 100;
    /// stairs or a ramp: it leads up a level
    bool climbs = false;
    /// open shape: nothing to stand on
    bool open = false;
    /// a door's other state (0: none)
    std::uint32_t opens_to = 0;
    std::uint32_t closes_to = 0;
    /// its connect group (0: joins nothing)
    std::uint8_t connect = 0;
    std::string id;
    std::string name;
    std::string description;
    std::string symbol;
    std::string color;
};

/// Every Sprint 3 record of a load, typed.
class Catalog
{
public:
    /// The catalog of `content`, or every problem found.
    [[nodiscard]] static std::
        expected<Catalog, std::vector<std::string>>
        of(const Content &content);

    [[nodiscard]] const Content &
    content() const noexcept
    {
        return *content_;
    }

    [[nodiscard]] const Species &
    species(std::uint32_t n) const
    {
        return species_.at(n);
    }

    [[nodiscard]] const BodyPlan &
    plan(std::uint32_t n) const
    {
        return plans_.at(n);
    }

    [[nodiscard]] const ItemType &
    item(std::uint32_t n) const
    {
        return items_.at(n);
    }

    [[nodiscard]] const Material &
    material(std::uint32_t n) const
    {
        return materials_.at(n);
    }

    [[nodiscard]] const VehicleType &
    vehicle(std::uint32_t n) const
    {
        return vehicles_.at(n);
    }

    [[nodiscard]] std::span<const OfferInfo>
    offers() const noexcept
    {
        return std::span(offers_).subspan(1);
    }

    [[nodiscard]] const TileResist &
    terrain(std::uint32_t n) const
    {
        return terrain_.at(n);
    }

    [[nodiscard]] const TileResist &
    furniture(std::uint32_t n) const
    {
        return furniture_.at(n);
    }

    /// A record's number by full id within its kind (0:
    /// none).
    [[nodiscard]] std::uint32_t
    number(std::string_view kind, std::string_view id)
        const;

    /// A skill by id: a core skill as the universe shows
    /// it, or the universe's own.
    [[nodiscard]] const SkillInfo *
    skill(SkillId id) const noexcept;

    /// Every skill, core then the universe's (the sheets'
    /// Skills tab).
    [[nodiscard]] std::span<const SkillInfo>
    skills() const noexcept
    {
        return skills_;
    }

    /// A skill's id by name (core) or full id (universe);
    /// 0 when none.
    [[nodiscard]] SkillId
    skill_id(std::string_view name) const noexcept;

    /// Every trait dimension: the engine's, then the
    /// universe's, by full id.
    [[nodiscard]] std::span<const std::string>
    traits() const noexcept
    {
        return traits_;
    }

private:
    const Content *content_ = nullptr;
    std::vector<Material> materials_;
    std::vector<BodyPlan> plans_;
    std::vector<Species> species_;
    std::vector<ItemType> items_;
    std::vector<OfferInfo> offers_;
    std::vector<VehicleType> vehicles_;
    std::vector<TileResist> terrain_;
    std::vector<TileResist> furniture_;
    std::vector<SkillInfo> skills_;
    std::vector<std::string> traits_;
};

} // namespace sqgame

namespace sqgame
{

namespace
{

using sq::data::JsonValue;

const JsonValue *
get(const JsonValue *o, std::string_view key)
{
    if (o == nullptr || o->object_if() == nullptr)
    {
        return nullptr;
    }
    const JsonValue *v = o->find(key);
    return (v != nullptr && !v->is_null()) ? v : nullptr;
}

std::int64_t
int_of(
    const JsonValue *o,
    std::string_view key,
    std::int64_t def)
{
    const JsonValue *v = get(o, key);
    if (v == nullptr)
    {
        return def;
    }
    if (const auto *s = v->signed_integer_if())
    {
        return *s;
    }
    if (const auto *u = v->unsigned_integer_if())
    {
        return static_cast<std::int64_t>(*u);
    }
    return def;
}

std::int32_t
i32(const JsonValue *o,
    std::string_view key,
    std::int32_t def)
{
    return static_cast<std::int32_t>(int_of(o, key, def));
}

std::string
str_of(
    const JsonValue *o,
    std::string_view key,
    std::string_view def = "")
{
    const JsonValue *v = get(o, key);
    if (v != nullptr && v->string_if() != nullptr)
    {
        return *v->string_if();
    }
    return std::string(def);
}

bool
bool_of(const JsonValue *o, std::string_view key, bool def)
{
    const JsonValue *v = get(o, key);
    return (v != nullptr && v->boolean_if() != nullptr)
               ? *v->boolean_if()
               : def;
}

std::span<const JsonValue>
arr_of(const JsonValue *o, std::string_view key)
{
    const JsonValue *v = get(o, key);
    if (v != nullptr && v->array_if() != nullptr)
    {
        return *v->array_if();
    }
    return {};
}

/// The resistance a record's `dr` and `er` give.
Resistance
resist_of(const JsonValue *o)
{
    Resistance r;
    for (const char *key : {"dr", "er"})
    {
        const JsonValue *part = get(o, key);
        for (std::size_t i = 0; i < damage_type_count; ++i)
        {
            const auto t = static_cast<DamageType>(i);
            if (is_physical(t) == (key[0] == 'd'))
            {
                if (get(part, name_of(t)) != nullptr)
                {
                    r.set(t, i32(part, name_of(t), 0));
                }
            }
        }
    }
    return r;
}

bool
has_resist(const JsonValue *o)
{
    return get(o, "dr") != nullptr
           || get(o, "er") != nullptr;
}

std::vector<DamageSpec>
damage_of(const JsonValue *o)
{
    std::vector<DamageSpec> out;
    for (const JsonValue &d : arr_of(o, "damage"))
    {
        DamageSpec s;
        s.type
            = parse<DamageType>(str_of(&d, "type", "bash"))
                  .value_or(DamageType::bash);
        s.amount = i32(&d, "amount", 0);
        s.pv = i32(&d, "pv", 0);
        out.push_back(s);
    }
    return out;
}

/// The skill whose specialization a weapon names.
std::uint8_t
spec_of(SkillId s, std::string_view name)
{
    return specialization_of(s, name);
}

MeleeSpec
melee_of(const JsonValue *o)
{
    MeleeSpec m;
    m.name = str_of(o, "name");
    m.specialization = spec_of(
        skill::melee,
        str_of(o, "specialization", "unarmed"));
    m.accuracy = i32(o, "accuracy", 0);
    m.ap_cost = i32(o, "ap_cost", 100);
    m.reach = i32(o, "reach", 1);
    m.damage = damage_of(o);
    return m;
}

/// The material with the largest portion (the first on
/// a tie).
std::uint32_t
main_material(const Content &c, const JsonValue *o)
{
    std::uint32_t best = 0;
    std::int64_t most = -1;
    for (const JsonValue &m : arr_of(o, "materials"))
    {
        const std::int64_t p = int_of(&m, "portion", 0);
        if (p > most)
        {
            most = p;
            best = c.number(
                "material",
                str_of(&m, "material"));
        }
    }
    return best;
}

template <class E>
std::uint32_t
bits_of(std::span<const JsonValue> names)
{
    std::uint32_t bits = 0;
    for (const JsonValue &n : names)
    {
        if (n.string_if() != nullptr)
        {
            if (auto e = parse<E>(*n.string_if()))
            {
                bits |= 1u << static_cast<unsigned>(*e);
            }
        }
    }
    return bits;
}

} // namespace

std::int32_t
BodyPlan::part(std::string_view name) const noexcept
{
    for (std::size_t i = 0; i < parts.size(); ++i)
    {
        if (parts[i].id == name)
        {
            return static_cast<std::int32_t>(i);
        }
    }
    return -1;
}

std::int32_t
curve_at(
    std::span<const std::pair<std::int32_t, std::int32_t>>
        c,
    std::int32_t x) noexcept
{
    if (c.empty())
    {
        return 0;
    }
    if (x <= c.front().first)
    {
        return c.front().second;
    }
    for (std::size_t i = 1; i < c.size(); ++i)
    {
        if (x <= c[i].first)
        {
            const auto [x0, y0] = c[i - 1];
            const auto [x1, y1] = c[i];
            if (x1 == x0)
            {
                return y1;
            }
            const std::int64_t num
                = std::int64_t{y1 - y0} * (x - x0);
            const std::int64_t den = x1 - x0;
            // Floor division, the engine's one rule.
            std::int64_t q = num / den;
            if ((num % den != 0)
                && ((num < 0) != (den < 0)))
            {
                --q;
            }
            return static_cast<std::int32_t>(y0 + q);
        }
    }
    return c.back().second;
}

std::uint32_t
Catalog::number(std::string_view kind, std::string_view id)
    const
{
    return content_->number(kind, id);
}

const SkillInfo *
Catalog::skill(SkillId id) const noexcept
{
    for (const SkillInfo &s : skills_)
    {
        if (s.id == id)
        {
            return &s;
        }
    }
    return nullptr;
}

SkillId
Catalog::skill_id(std::string_view name) const noexcept
{
    if (const CoreSkill *c = core_skill(name))
    {
        return c->id;
    }
    for (const SkillInfo &s : skills_)
    {
        if (s.name == name)
        {
            return s.id;
        }
    }
    return 0;
}

std::expected<Catalog, std::vector<std::string>>
Catalog::of(const Content &content)
{
    Catalog c;
    c.content_ = &content;
    std::vector<std::string> problems;
    auto problem = [&](const Record &r, std::string what)
    {
        problems.push_back(
            std::format(
                "{} {}: {}",
                r.kind,
                r.full_id,
                what));
    };

    // Materials.
    c.materials_.resize(
        content.records("material").size() + 1);
    for (const Record &r : content.records("material"))
    {
        Material &m = c.materials_[r.number];
        m.id = r.full_id;
        m.density = static_cast<std::int32_t>(
            r.integer("density"));
        m.resist = resist_of(&r.fields);
        m.sdc_per_10mm = static_cast<std::int32_t>(
            r.integer("sdc_per_10mm"));
    }

    // Terrain and furniture: their resistance and SDC,
    // from their own fields or their main material.
    std::map<std::string, std::uint8_t> groups;
    auto tiles = [&](std::string_view kind,
                     std::vector<TileResist> &out)
    {
        out.resize(content.records(kind).size() + 1);
        for (const Record &r : content.records(kind))
        {
            TileResist &t = out[r.number];
            t.id = r.full_id;
            t.move_cost = static_cast<std::int32_t>(
                r.integer("move_cost"));
            const std::string_view shape = r.text("shape");
            t.climbs = shape.starts_with("stairs");
            t.open = shape == "open";
            const std::uint32_t mat
                = main_material(content, &r.fields);
            const std::int64_t thick
                = r.integer("thickness_mm");
            if (mat != 0)
            {
                t.resist = c.materials_[mat].resist;
                t.sdc = static_cast<std::int32_t>(
                    c.materials_[mat].sdc_per_10mm * thick
                    / 10);
            }
            if (has_resist(&r.fields))
            {
                t.resist = resist_of(&r.fields);
            }
            if (!r.text("broken").empty())
            {
                t.broken = content.number(
                    kind,
                    r.text("broken"));
            }
            t.description
                = std::string(r.text("description"));
            t.name = std::string(r.text("name"));
            t.symbol = std::string(r.text("symbol"));
            t.color = std::string(r.text("color"));
            if (const std::string group(
                    r.text("connect_group"));
                !group.empty())
            {
                auto [it, made] = groups.try_emplace(
                    group,
                    static_cast<std::uint8_t>(
                        groups.size() + 1));
                t.connect = it->second;
            }
            if (kind == "terrain")
            {
                t.opens_to = content.number(
                    kind,
                    r.text("opens_to"));
                t.closes_to = content.number(
                    kind,
                    r.text("closes_to"));
            }
        }
    };
    tiles("terrain", c.terrain_);
    tiles("furniture", c.furniture_);

    // Body plans.
    c.plans_.resize(
        content.records("body_plan").size() + 1);
    for (const Record &r : content.records("body_plan"))
    {
        BodyPlan &p = c.plans_[r.number];
        p.id = r.full_id;
        std::int64_t total = 0;
        for (const JsonValue &j :
             arr_of(&r.fields, "parts"))
        {
            BodyPart b;
            b.id = str_of(&j, "id");
            b.size = i32(&j, "size", 0);
            total += b.size;
            b.functions = static_cast<std::uint16_t>(
                bits_of<BodyFunction>(
                    arr_of(&j, "functions")));
            b.vital = bool_of(&j, "vital", false);
            for (const JsonValue &l : arr_of(&j, "layers"))
            {
                LayerSpec s;
                s.tissue
                    = parse<Tissue>(str_of(&l, "layer"))
                          .value_or(Tissue::skin);
                s.material = content.number(
                    "material",
                    str_of(&l, "material"));
                s.thickness_mm = i32(&l, "thickness_mm", 0);
                b.layers.push_back(s);
            }
            if (b.layers.size() > 4)
            {
                problem(
                    r,
                    "part " + b.id
                        + " has more than four layers");
            }
            if (p.part(b.id) >= 0)
            {
                problem(
                    r,
                    "part " + b.id + " is named twice");
            }
            const std::string parent
                = str_of(&j, "attached_to");
            if (!parent.empty())
            {
                b.parent = p.part(parent);
                if (b.parent < 0)
                {
                    problem(
                        r,
                        "part " + b.id + " hangs from "
                            + parent
                            + ", which comes later or is "
                              "missing");
                }
            }
            p.parts.push_back(std::move(b));
        }
        if (total != 1000)
        {
            problem(
                r,
                std::format(
                    "part sizes add up to {}, not 1000",
                    total));
        }
        // Pairs and the primary hand (items.md version 2,
        // sections 6 and 8): named after every part is in.
        std::size_t k = 0;
        for (const JsonValue &j :
             arr_of(&r.fields, "parts"))
        {
            const std::string pair = str_of(&j, "pair");
            if (!pair.empty() && k < p.parts.size())
            {
                p.parts[k].pair = p.part(pair);
                if (p.parts[k].pair < 0)
                {
                    problem(
                        r,
                        "part " + p.parts[k].id
                            + " pairs with " + pair
                            + ", which is missing");
                }
            }
            ++k;
        }
        const std::string primary
            = str_of(&r.fields, "primary");
        if (!primary.empty())
        {
            p.primary = p.part(primary);
            if (p.primary < 0
                || !p.parts[static_cast<std::size_t>(
                              p.primary)]
                        .does(BodyFunction::manipulate))
            {
                problem(
                    r,
                    "primary " + primary
                        + " is not a hand of the plan");
                p.primary = -1;
            }
        }
        if (p.primary < 0)
        {
            // Ours: the right arm, else the first hand.
            const std::int32_t right = p.part("arm.right");
            if (right >= 0
                && p.parts[static_cast<std::size_t>(right)]
                       .does(BodyFunction::manipulate))
            {
                p.primary = right;
            }
            for (std::size_t i = 0;
                 p.primary < 0 && i < p.parts.size();
                 ++i)
            {
                if (p.parts[i].does(BodyFunction::manipulate))
                {
                    p.primary = static_cast<std::int32_t>(i);
                }
            }
        }
    }

    // Species.
    c.species_.resize(
        content.records("species").size() + 1);
    for (const Record &r : content.records("species"))
    {
        Species &s = c.species_[r.number];
        s.id = r.full_id;
        s.name = std::string(r.text("name"));
        s.description = std::string(r.text("description"));
        s.subtype = parse<Subtype>(r.text("subtype"))
                        .value_or(Subtype::human);
        s.type = type_of(s.subtype);
        s.plan = content.number(
            "body_plan",
            r.text("body_plan"));
        s.size = size_of(r.text("size"))
                     .value_or(SizeClass::medium);
        const std::int32_t side = static_cast<std::int32_t>(
            r.integer("footprint_side"));
        s.side = side > 0 ? side : footprint_side(s.size);
        s.height = static_cast<std::int32_t>(
            r.integer("height"));
        s.bases.hp = static_cast<std::int32_t>(
            r.integer("hp_base"));
        s.bases.pdc = static_cast<std::int32_t>(
            r.integer("pdc_base"));
        const JsonValue *attrs = r.field("attributes");
        for (std::size_t i = 0; i < attr_count; ++i)
        {
            const auto a = static_cast<Attr>(i);
            s.attributes.set(
                a,
                i32(attrs, attr_name(a), 10));
        }
        for (const JsonValue &n :
             arr_of(&r.fields, "absent"))
        {
            if (auto a = attr_of(*n.string_if()))
            {
                s.attributes.remove(*a);
            }
        }
        s.sight
            = static_cast<std::int32_t>(r.integer("sight"));
        s.hearing = static_cast<std::int32_t>(
            r.integer("hearing"));
        for (const JsonValue &a :
             arr_of(&r.fields, "natural_attacks"))
        {
            s.natural_attacks.push_back(melee_of(&a));
        }
        s.natural = resist_of(&r.fields);
        s.behaviour = parse<Behaviour>(r.text("behaviour"))
                          .value_or(Behaviour::wander);
        s.radius = static_cast<std::int32_t>(
            r.integer("behaviour_radius"));
        s.prey
            = bits_of<Subtype>(arr_of(&r.fields, "prey"));
        s.flee_below = static_cast<std::int32_t>(
            r.integer("flee_below"));
        for (const JsonValue &j :
             arr_of(&r.fields, "stages"))
        {
            Stage st;
            st.id = str_of(&j, "id");
            st.start_days = int_of(&j, "start_days", 0);
            st.stamina_tolerance
                = i32(&j, "stamina_tolerance", 0);
            st.focus_tolerance
                = i32(&j, "focus_tolerance", 0);
            s.stages.push_back(std::move(st));
        }
        s.ambidextrous
            = bool_of(&r.fields, "ambidextrous", false);
    }

    // Items.
    c.items_.resize(content.records("item").size() + 1);
    for (const Record &r : content.records("item"))
    {
        ItemType &t = c.items_[r.number];
        t.id = r.full_id;
        t.name = std::string(r.text("name"));
        t.description = std::string(r.text("description"));
        t.main_material = main_material(content, &r.fields);
        std::int64_t portions = 0;
        for (const JsonValue &m :
             arr_of(&r.fields, "materials"))
        {
            portions += int_of(&m, "portion", 0);
        }
        if (portions != 1000)
        {
            problem(
                r,
                std::format(
                    "material portions add up to {}, not "
                    "1000",
                    portions));
        }
        t.mass_g = r.integer("mass_g");
        t.volume_ml = r.integer("volume_ml");
        t.length_mm = r.integer("length_mm");
        t.thickness_mm = static_cast<std::int32_t>(
            r.integer("thickness_mm"));
        t.stack_max = static_cast<std::int32_t>(
            r.integer("stack_max"));
        for (const JsonValue &f :
             arr_of(&r.fields, "flags"))
        {
            if (*f.string_if() == "sensitive")
            {
                t.sensitive = true;
            }
            t.slippery = t.slippery || *f.string_if() == "slippery";
            t.tiny = t.tiny || *f.string_if() == "tiny";
        }
        if (const JsonValue *m = r.field("melee");
            m && !m->is_null())
        {
            t.melee = melee_of(m);
        }
        if (const JsonValue *g = r.field("ranged");
            g && !g->is_null())
        {
            RangedSpec s;
            s.specialization = spec_of(
                skill::marksmanship,
                str_of(g, "specialization", "pistols"));
            s.ammo_type = str_of(g, "ammo_type");
            s.accuracy = i32(g, "accuracy", 0);
            s.range_increment
                = i32(g, "range_increment", 1);
            s.range_max = i32(g, "range_max", 1);
            s.recoil = i32(g, "recoil", 0);
            s.aim_max = i32(g, "aim_max", 3);
            s.ap_cost = i32(g, "ap_cost", 100);
            s.burst = i32(g, "burst", 0);
            s.magazine = i32(g, "magazine", 0);
            t.ranged = std::move(s);
        }
        if (const JsonValue *a = r.field("ammo");
            a && !a->is_null())
        {
            t.ammo = AmmoSpec{
                str_of(a, "ammo_type"),
                damage_of(a)};
        }
        if (const JsonValue *a = r.field("armour");
            a && !a->is_null())
        {
            ArmourSpec s;
            s.layer = parse<WornLayer>(
                          str_of(a, "layer", "normal"))
                          .value_or(WornLayer::normal);
            for (const JsonValue &p : arr_of(a, "covers"))
            {
                s.covers.push_back(*p.string_if());
            }
            s.coverage = i32(a, "coverage", 1000);
            s.encumbrance = i32(a, "encumbrance", 0);
            s.sdc = i32(a, "sdc", 0);
            s.sided = bool_of(a, "sided", false);
            s.don_ap = i32(a, "don_ap", 0);
            s.doff_ap = i32(a, "doff_ap", 0);
            if (has_resist(a))
            {
                s.resist = resist_of(a);
            }
            else if (t.main_material != 0)
            {
                s.resist
                    = c.materials_[t.main_material].resist;
            }
            if (s.sdc == 0 && t.main_material != 0)
            {
                s.sdc = c.materials_[t.main_material]
                            .sdc_per_10mm
                        * t.thickness_mm / 10;
            }
            t.armour = std::move(s);
        }
        for (const JsonValue &p :
             arr_of(&r.fields, "pockets"))
        {
            PocketSpec s;
            s.type = parse<PocketType>(
                         str_of(&p, "type", "container"))
                         .value_or(PocketType::container);
            s.max_volume_ml
                = int_of(&p, "max_volume_ml", 0);
            s.max_weight_g = int_of(&p, "max_weight_g", 0);
            s.max_length_mm
                = int_of(&p, "max_length_mm", 0);
            s.rigid = bool_of(&p, "rigid", false);
            s.watertight = bool_of(&p, "watertight", false);
            s.airtight = bool_of(&p, "airtight", false);
            for (const JsonValue &a :
                 arr_of(&p, "ammo_types"))
            {
                s.ammo_types.push_back(*a.string_if());
            }
            s.capacity = i32(&p, "capacity", 0);
            for (const JsonValue &a :
                 arr_of(&p, "item_kinds"))
            {
                s.item_kinds.push_back(
                    content.number("item", *a.string_if()));
            }
            for (const JsonValue &a :
                 arr_of(&p, "categories"))
            {
                s.categories.push_back(*a.string_if());
            }
            // Reach by type, ours (items.md version 2,
            // section 4): a holster 20, a pocket 50, a
            // pack's main compartment (10 litres or more)
            // 100.
            const std::int32_t reach
                = s.type == PocketType::holster ? 20
                  : s.max_volume_ml >= 10000    ? 100
                                                : 50;
            s.reach_ap = i32(&p, "reach_ap", 0);
            if (s.reach_ap == 0)
            {
                s.reach_ap = reach;
            }
            s.volume_encumbrance = i32(
                &p,
                "volume_encumbrance",
                s.rigid ? 0 : 1000);
            s.name = str_of(&p, "name");
            if (s.name.empty())
            {
                s.name = s.type == PocketType::holster
                             ? "holster"
                         : s.type == PocketType::container
                             ? "pocket"
                             : std::string(name_of(s.type));
            }
            t.pockets.push_back(std::move(s));
        }
        if (const JsonValue *w = r.field("wield");
            w && !w->is_null())
        {
            t.hands = i32(w, "hands", 1);
            t.wield.hands = t.hands;
            t.wield.light = bool_of(w, "light", false);
            if (const JsonValue *o = w->find("off_hand");
                o && o->object_if() != nullptr)
            {
                t.wield.off_hand_accuracy
                    = i32(o, "accuracy", 0);
                t.wield.off_hand_ap_pct = i32(o, "ap_pct", 0);
            }
            if (const JsonValue *o = w->find("one_hand");
                o && o->object_if() != nullptr)
            {
                t.wield.one_hand_accuracy
                    = i32(o, "accuracy", 2);
                t.wield.one_hand_reach = i32(o, "reach", 0);
                t.wield.one_hand_range = i32(o, "range", 0);
                t.wield.one_hand_ap = i32(o, "ap", 20);
            }
        }
        t.category = str_of(&r.fields, "category");
        if (t.category.empty())
        {
            // Ours: from its roles.
            t.category = t.ammo      ? "ammo"
                         : t.ranged  ? "gun"
                         : t.melee   ? "weapon"
                         : t.armour  ? "clothing"
                         : !t.pockets.empty() ? "container"
                                              : "other";
        }
        if (const JsonValue *v = r.field("vehicle_part");
            v && !v->is_null())
        {
            PartSpec s;
            s.role = parse<PartRole>(str_of(v, "role"))
                         .value_or(PartRole::frame);
            s.sides = static_cast<std::uint8_t>(
                bits_of<Side>(arr_of(v, "sides")));
            s.max_velocity = i32(v, "max_velocity", 0);
            s.grip = i32(v, "grip", 1000);
            s.power_w = int_of(v, "power_w", 0);
            s.seats = i32(v, "seats", 0);
            s.belt = bool_of(v, "belt", false);
            s.skill = str_of(v, "skill", "driving")
                              == "piloting"
                          ? skill::piloting
                          : skill::driving;
            s.specialization = spec_of(
                s.skill,
                str_of(v, "specialization", "ground"));
            s.capacity = int_of(v, "capacity", 0);
            s.terrain = content.number(
                "terrain",
                str_of(v, "terrain"));
            s.furniture = content.number(
                "furniture",
                str_of(v, "furniture"));
            t.part = s;
        }
        if (has_resist(&r.fields))
        {
            t.resist = resist_of(&r.fields);
        }
        else if (t.main_material != 0)
        {
            t.resist = c.materials_[t.main_material].resist;
        }
        if (t.main_material != 0)
        {
            t.sdc
                = c.materials_[t.main_material].sdc_per_10mm
                  * t.thickness_mm / 10;
        }
    }

    // Skills: the core skills as the universe shows them,
    // then the universe's own, numbered from 1000.
    for (const CoreSkill &k : core_skills())
    {
        SkillInfo s;
        s.id = k.id;
        s.name = std::string(k.name);
        s.visible = !k.hidden;
        s.attribute = k.attribute;
        s.kind = k.kind;
        c.skills_.push_back(std::move(s));
    }
    for (const Record &r : content.records("skill"))
    {
        const std::string_view core = r.text("core");
        if (!core.empty())
        {
            if (r.field("attribute") != nullptr
                || r.field("skill_kind") != nullptr)
            {
                problem(
                    r,
                    "a universe may set a core skill's "
                    "text and "
                    "visibility, not its attribute or "
                    "kind");
                continue;
            }
            for (SkillInfo &s : c.skills_)
            {
                if (s.name == core)
                {
                    s.visible = r.flag("visible");
                    s.conceals_failure
                        = r.flag("conceals_failure");
                }
            }
            continue;
        }
        SkillInfo s;
        s.id = static_cast<SkillId>(
            skill::first_universe + r.number);
        s.name = r.full_id;
        s.visible = r.flag("visible");
        s.attribute = attr_of(r.text("attribute"))
                          .value_or(Attr::iq);
        s.kind = r.text("skill_kind") == "physical"
                     ? SkillKind::physical
                     : SkillKind::technical;
        s.conceals_failure = r.flag("conceals_failure");
        c.skills_.push_back(std::move(s));
    }

    // Traits: the engine's, then the universe's.
    for (std::string_view n : Names<Trait>::all)
    {
        c.traits_.emplace_back(n);
    }
    for (const Record &r : content.records("trait"))
    {
        c.traits_.push_back(r.full_id);
    }

    // Offers.
    c.offers_.resize(content.records("offer").size() + 1);
    for (const Record &r : content.records("offer"))
    {
        OfferInfo &o = c.offers_[r.number];
        o.id = r.full_id;
        o.source = parse<OfferSource>(r.text("source"))
                       .value_or(OfferSource::idle);
        o.act = parse<Verb>(r.text("act"))
                    .value_or(Verb::wait);
        o.target = parse<OfferTarget>(r.text("target"))
                       .value_or(OfferTarget::source);
        o.band = parse<OfferBand>(r.text("band"))
                     .value_or(OfferBand::idle);
        o.domain = parse<Domain>(r.text("domain"))
                       .value_or(Domain::combat);
        o.base
            = static_cast<std::int32_t>(r.integer("base"));
        for (const JsonValue &j :
             arr_of(&r.fields, "considerations"))
        {
            Consideration k;
            const std::string sig = str_of(&j, "signal");
            if (auto s = parse<Signal>(sig))
            {
                k.signal.signal = *s;
            }
            else
            {
                const auto it = std::ranges::find_if(
                    c.traits_,
                    [&](const std::string &t)
                    {
                        return t == sig
                               || (t.find(':')
                                       != std::string::npos
                                   && t.substr(
                                          t.find(':') + 1)
                                          == sig);
                    });
                if (it == c.traits_.end())
                {
                    problem(
                        r,
                        "no signal or trait \"" + sig
                            + "\"");
                    continue;
                }
                k.signal.is_trait = true;
                k.signal.trait = static_cast<std::uint16_t>(
                    it - c.traits_.begin());
            }
            for (const JsonValue &p : arr_of(&j, "curve"))
            {
                const auto *pt = p.array_if();
                if (pt == nullptr || pt->size() != 2)
                {
                    problem(
                        r,
                        "a curve point is not [in, out]");
                    continue;
                }
                const auto read = [](const JsonValue &v)
                {
                    if (const auto *s
                        = v.signed_integer_if())
                    {
                        return static_cast<std::int32_t>(
                            *s);
                    }
                    if (const auto *u
                        = v.unsigned_integer_if())
                    {
                        return static_cast<std::int32_t>(
                            *u);
                    }
                    return 0;
                };
                k.curve.emplace_back(
                    read((*pt)[0]),
                    read((*pt)[1]));
            }
            if (!std::ranges::is_sorted(
                    k.curve,
                    {},
                    &std::pair<std::int32_t, std::int32_t>::
                        first))
            {
                problem(
                    r,
                    "a curve's points are not in order");
            }
            k.weight = i32(&j, "weight", 0);
            o.considerations.push_back(std::move(k));
        }
    }

    // Vehicles.
    c.vehicles_.resize(
        content.records("vehicle").size() + 1);
    for (const Record &r : content.records("vehicle"))
    {
        VehicleType &v = c.vehicles_[r.number];
        v.id = r.full_id;
        v.name = std::string(r.text("name"));
        v.handling = static_cast<std::int32_t>(
            r.integer("handling"));
        v.handling_falls = static_cast<std::int32_t>(
            r.integer("handling_falls"));
        v.snap_turn = r.flag("snap_turn");
        v.space = r.flag("space");
        for (const JsonValue &j :
             arr_of(&r.fields, "cells"))
        {
            VehicleCell cell;
            cell.x = i32(&j, "x", 0);
            cell.y = i32(&j, "y", 0);
            cell.z = i32(&j, "z", 0);
            for (const JsonValue &p : arr_of(&j, "parts"))
            {
                const std::uint32_t n = content.number(
                    "item",
                    *p.string_if());
                if (!c.items_[n].part)
                {
                    problem(
                        r,
                        "\"" + *p.string_if()
                            + "\" is not a vehicle part");
                    continue;
                }
                cell.parts.push_back(n);
            }
            if (cell.parts.empty()
                || c.items_[cell.parts.front()].part->role
                       != PartRole::frame)
            {
                problem(
                    r,
                    std::format(
                        "cell {},{} does not start with a "
                        "frame",
                        cell.x,
                        cell.y));
            }
            v.cells.push_back(std::move(cell));
        }
    }

    if (!problems.empty())
    {
        return std::unexpected(std::move(problems));
    }
    return c;
}

} // namespace sqgame
