// sqgame.lists: the engine's fixed lists for Sprint 3,
// each an enum and the names data writes for it. Records
// name these; data can't add to them (docs/specs: "an
// engine list"). One place holds each list, so a schema's
// choices and the code's enum never disagree.

export module sqgame.lists;

import std;

export namespace sqgame
{

/// The names of an engine list, in enum order.
template <class E>
struct Names;

/// The name of `e`.
template <class E>
[[nodiscard]] constexpr std::string_view
name_of(E e) noexcept
{
    return Names<E>::all[static_cast<std::size_t>(e)];
}

/// The value named `name`, or nothing.
template <class E>
[[nodiscard]] constexpr std::optional<E>
parse(std::string_view name) noexcept
{
    const auto &all = Names<E>::all;
    for (std::size_t i = 0; i < all.size(); ++i)
    {
        if (all[i] == name)
        {
            return static_cast<E>(i);
        }
    }
    return std::nullopt;
}

/// Every name, as a schema's choices.
template <class E>
[[nodiscard]] std::vector<std::string>
choices()
{
    std::vector<std::string> out;
    for (std::string_view n : Names<E>::all)
    {
        out.emplace_back(n);
    }
    return out;
}

/// Damage types (damage.md, section 1): physical first,
/// then energy.
enum class DamageType : std::uint8_t
{
    bash,
    cut,
    stab,
    ballistic,
    heat,
    cold,
    electric,
    laser,
    radiation,
    acid,
};

inline constexpr std::size_t damage_type_count = 10;

template <>
struct Names<DamageType>
{
    static constexpr std::array<std::string_view, 10> all{
        "bash",
        "cut",
        "stab",
        "ballistic",
        "heat",
        "cold",
        "electric",
        "laser",
        "radiation",
        "acid"};
};

[[nodiscard]] constexpr bool
is_physical(DamageType t) noexcept
{
    return t <= DamageType::ballistic;
}

/// What a body part does (entity-model.md, section 4).
enum class BodyFunction : std::uint8_t
{
    manipulate,
    walk,
    see,
    hear,
    breathe,
    think,
    grip,
    fly,
    swim,
};

template <>
struct Names<BodyFunction>
{
    static constexpr std::array<std::string_view, 9> all{
        "manipulate",
        "walk",
        "see",
        "hear",
        "breathe",
        "think",
        "grip",
        "fly",
        "swim"};
};

/// Tissue layers, outermost first (Jesse, "Four").
enum class Tissue : std::uint8_t
{
    skin,
    flesh,
    bone,
    organs,
};

template <>
struct Names<Tissue>
{
    static constexpr std::array<std::string_view, 4> all{
        "skin",
        "flesh",
        "bone",
        "organs"};
};

/// Jesse's eight creature types (attributes.md,
/// section 7).
enum class CreatureType : std::uint8_t
{
    humanoid,
    beast,
    avian,
    aquatic,
    arthropod,
    plant_fungus,
    construct,
    other,
};

template <>
struct Names<CreatureType>
{
    static constexpr std::array<std::string_view, 8> all{
        "humanoid",
        "beast",
        "avian",
        "aquatic",
        "arthropod",
        "plant_fungus",
        "construct",
        "other"};
};

/// The subtypes Sprint 3 builds, each under its type.
enum class Subtype : std::uint8_t
{
    human,
    android,
    canine,
    feline,
    ungulate,
    insect,
    robot,
    drone,
    alien,
};

template <>
struct Names<Subtype>
{
    static constexpr std::array<std::string_view, 9> all{
        "human",
        "android",
        "canine",
        "feline",
        "ungulate",
        "insect",
        "robot",
        "drone",
        "alien"};
};

/// The type each subtype belongs to.
[[nodiscard]] constexpr CreatureType
type_of(Subtype s) noexcept
{
    switch (s)
    {
        case Subtype::human:
        case Subtype::android:
            return CreatureType::humanoid;
        case Subtype::canine:
        case Subtype::feline:
        case Subtype::ungulate:
            return CreatureType::beast;
        case Subtype::insect:
            return CreatureType::arthropod;
        case Subtype::robot:
        case Subtype::drone:
            return CreatureType::construct;
        default:
            return CreatureType::other;
    }
}

/// Creatures' hard-coded behaviours (behaviour.md,
/// section 2).
enum class Behaviour : std::uint8_t
{
    wander,
    graze,
    flee,
    hunt,
    guard,
    follow,
};

template <>
struct Names<Behaviour>
{
    static constexpr std::array<std::string_view, 6> all{
        "wander",
        "graze",
        "flee",
        "hunt",
        "guard",
        "follow"};
};

/// The engine's verbs (verbs.md, section 3).
enum class Verb : std::uint8_t
{
    move,
    wait,
    attack,
    fire,
    throw_,
    aim,
    reload,
    unload,
    wield,
    unwield,
    wear,
    take_off,
    pick_up,
    drop,
    put,
    take,
    open,
    close,
    stance,
    inspect,
    peek,
    board,
    leave,
    drive,
    first_aid,
    order,
    /// items.md version 2: an item to a named pocket or
    /// hand; a two-handed item back into both hands; a
    /// sided item to the other side; a loadout switched in
    move_to,
    regrip,
    change_side,
    switch_loadout,
};

inline constexpr std::size_t verb_count = 30;

template <>
struct Names<Verb>
{
    static constexpr std::array<std::string_view, 30> all{
        "move",      "wait",    "attack", "fire",
        "throw",     "aim",     "reload", "unload",
        "wield",     "unwield", "wear",   "take_off",
        "pick_up",   "drop",    "put",    "take",
        "open",      "close",   "stance", "inspect",
        "peek",      "board",   "leave",  "drive",
        "first_aid", "order",   "move_to", "regrip",
        "change_side", "switch_loadout"};
};

/// Where an offer comes from (behaviour.md, section 3).
enum class OfferSource : std::uint8_t
{
    hostile_seen,
    hostile_known,
    cover,
    order,
    goal,
    self,
    idle,
};

template <>
struct Names<OfferSource>
{
    static constexpr std::array<std::string_view, 7> all{
        "hostile_seen",
        "hostile_known",
        "cover",
        "order",
        "goal",
        "self",
        "idle"};
};

/// What an offer's act is aimed at.
enum class OfferTarget : std::uint8_t
{
    /// the being or place the offer came from
    source,
    /// away from the source
    away,
    /// the agent itself
    self,
    /// its post (idle wandering)
    post,
    none,
};

template <>
struct Names<OfferTarget>
{
    static constexpr std::array<std::string_view, 5>
        all{"source", "away", "self", "post", "none"};
};

/// Priority bands, highest first (Dill's dual utility).
enum class OfferBand : std::uint8_t
{
    reflex,
    emergency,
    order,
    need,
    goal,
    idle,
};

template <>
struct Names<OfferBand>
{
    static constexpr std::array<std::string_view, 6> all{
        "reflex",
        "emergency",
        "order",
        "need",
        "goal",
        "idle"};
};

/// Note 21's domains: the filter on which offers score.
enum class Domain : std::uint8_t
{
    survival,
    work,
    trade,
    social,
    combat,
    rest,
    travel,
};

template <>
struct Names<Domain>
{
    static constexpr std::array<std::string_view, 7> all{
        "survival",
        "work",
        "trade",
        "social",
        "combat",
        "rest",
        "travel"};
};

/// Signals a consideration can read, besides traits
/// (read by trait id). An engine list.
enum class Signal : std::uint8_t
{
    fear,
    anger,
    hp_permille,
    pdc_permille,
    stamina_band,
    focus_band,
    hostiles_seen,
    allies_seen,
    odds,
    distance_to,
    in_cover,
    ordered,
    has_ranged_ready,
    bleeding,
};

template <>
struct Names<Signal>
{
    static constexpr std::array<std::string_view, 14> all{
        "fear",
        "anger",
        "hp_permille",
        "pdc_permille",
        "stamina_band",
        "focus_band",
        "hostiles_seen",
        "allies_seen",
        "odds",
        "distance_to",
        "in_cover",
        "ordered",
        "has_ranged_ready",
        "bleeding"};
};

/// The engine's trait dimensions (Jesse, "Short fixed
/// list"); a universe adds its own after these.
enum class Trait : std::uint8_t
{
    altruism,
    extroversion,
    honesty,
    bravery,
    curiosity,
};

inline constexpr std::size_t engine_trait_count = 5;

template <>
struct Names<Trait>
{
    static constexpr std::array<std::string_view, 5> all{
        "altruism",
        "extroversion",
        "honesty",
        "bravery",
        "curiosity"};
};

/// A vehicle part's role (vehicles.md, section 2).
enum class PartRole : std::uint8_t
{
    frame,
    floor,
    hull,
    door,
    hatch,
    window,
    wheel,
    track,
    thruster,
    engine,
    tank,
    battery,
    seat,
    controls,
    armour_plate,
    mount,
    station,
};

template <>
struct Names<PartRole>
{
    static constexpr std::array<std::string_view, 17> all{
        "frame",
        "floor",
        "hull",
        "door",
        "hatch",
        "window",
        "wheel",
        "track",
        "thruster",
        "engine",
        "tank",
        "battery",
        "seat",
        "controls",
        "armour_plate",
        "mount",
        "station"};
};

/// The sides of a cell a hull part can close.
enum class Side : std::uint8_t
{
    north,
    east,
    south,
    west,
    up,
    down,
};

template <>
struct Names<Side>
{
    static constexpr std::array<std::string_view, 6>
        all{"north", "east", "south", "west", "up", "down"};
};

/// Armour layers, innermost first (items.md, section 5).
enum class WornLayer : std::uint8_t
{
    skin_tight,
    normal,
    outer,
    strapped,
};

template <>
struct Names<WornLayer>
{
    static constexpr std::array<std::string_view, 4> all{
        "skin_tight",
        "normal",
        "outer",
        "strapped"};
};

/// Pocket types (items.md, section 4).
enum class PocketType : std::uint8_t
{
    container,
    magazine,
    magazine_well,
    holster,
    armour_plate,
};

template <>
struct Names<PocketType>
{
    static constexpr std::array<std::string_view, 5> all{
        "container",
        "magazine",
        "magazine_well",
        "holster",
        "armour_plate"};
};

/// Defences against an attack (resolution.md, section 4).
enum class Reaction : std::uint8_t
{
    none,
    dodge,
    roll,
    counter,
    cover,
};

template <>
struct Names<Reaction>
{
    static constexpr std::array<std::string_view, 5>
        all{"none", "dodge", "roll", "counter", "cover"};
};

} // namespace sqgame
