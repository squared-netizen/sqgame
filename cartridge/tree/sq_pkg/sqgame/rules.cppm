// sqgame.rules: attributes, derived values, pools and
// skills (docs/specs/attributes.md, docs/specs/skills.md).
//
// Every system that reads Strength, Speed, Focus or a
// skill level uses these functions, so the player, an NPC
// and a creature with the same sheet get the same
// numbers. Every value is an integer; every division is
// floor division. The constants are universe parameters
// (Tuning) with the specs' defaults: a universe can tune
// a number but never the shape of a formula.

export module sqgame.rules;

import std;
import sqgame.units;

export namespace sqgame
{

// ---------------------------------------------------------
// Attributes (attributes.md, section 1)

/// Jesse's eight core attributes, fixed in the engine.
enum class Attr : std::uint8_t
{
    iq,
    will,
    affinity,
    strength,
    endurance,
    dexterity,
    beauty,
    speed,
};

inline constexpr std::size_t attr_count = 8;

/// The attributes' ids, as data names them.
[[nodiscard]] constexpr std::string_view
attr_name(Attr a) noexcept
{
    constexpr std::array<std::string_view, attr_count>
        names{
            "iq",
            "will",
            "affinity",
            "strength",
            "endurance",
            "dexterity",
            "beauty",
            "speed"};
    return names[static_cast<std::size_t>(a)];
}

/// The attribute named `name`, or nothing.
[[nodiscard]] std::optional<Attr>
attr_of(std::string_view name) noexcept;

/// The modifier of a score: floor((s - 10) / 2),
/// Pathfinder's rule (Jesse, 2026-12-23, "the rule").
[[nodiscard]] constexpr std::int32_t
mod(std::int32_t score) noexcept
{
    return static_cast<std::int32_t>(
        floor_div(std::int64_t{score} - 10, 2));
}

/// A being's eight scores. An absent attribute (a
/// plant's IQ) reads as 10 in formulas and can't be
/// checked; a score of 0 incapacitates (Jesse, "0 being
/// incapacitated").
struct Attributes
{
    std::array<std::int16_t, attr_count>
        score{10, 10, 10, 10, 10, 10, 10, 10};
    /// one bit per attribute: set when absent
    std::uint8_t absent = 0;

    [[nodiscard]] bool
    has(Attr a) const noexcept
    {
        return (absent & bit(a)) == 0;
    }

    /// The score as formulas read it: 10 when absent.
    [[nodiscard]] std::int32_t
    operator[](Attr a) const noexcept
    {
        return has(a) ? score[static_cast<std::size_t>(a)]
                      : 10;
    }

    void
    set(Attr a, std::int32_t v) noexcept
    {
        score[static_cast<std::size_t>(a)]
            = static_cast<std::int16_t>(std::max(v, 0));
        absent
            = static_cast<std::uint8_t>(absent & ~bit(a));
    }

    void
    remove(Attr a) noexcept
    {
        absent = static_cast<std::uint8_t>(absent | bit(a));
    }

    /// Its modifier, as formulas read it.
    [[nodiscard]] std::int32_t
    modifier(Attr a) const noexcept
    {
        return mod((*this)[a]);
    }

    /// Present and at 0.
    [[nodiscard]] bool
    zero(Attr a) const noexcept
    {
        return has(a)
               && score[static_cast<std::size_t>(a)] == 0;
    }

    friend constexpr bool
    operator==(const Attributes &, const Attributes &)
        = default;

private:
    static constexpr std::uint8_t
    bit(Attr a) noexcept
    {
        return static_cast<std::uint8_t>(
            1u << static_cast<unsigned>(a));
    }
};

/// What a being can't do, from its zero scores
/// (attributes.md, section 1; ours for the reading).
struct Incapacity
{
    bool cannot_lift = false;
    bool collapsed = false;
    bool cannot_move = false;
    bool unconscious = false;
    bool no_hands = false;

    /// It can take no act and no reaction.
    [[nodiscard]] bool
    helpless() const noexcept
    {
        return collapsed || cannot_move || unconscious;
    }
};

[[nodiscard]] Incapacity
incapacity(const Attributes &a) noexcept;

/// The engine's attribute bands (ours): 0 none, 1 to 5,
/// 6 to 8, 9 to 12, 13 to 15, 16 to 20, 21 to 30, and
/// past 30 extraordinary (Jesse): 0 to 7.
[[nodiscard]] std::int32_t
attr_band(std::int32_t score) noexcept;

// ---------------------------------------------------------
// Size (section 2)

enum class SizeClass : std::uint8_t
{
    tiny,
    small,
    medium,
    large,
    huge,
    gargantuan,
};

[[nodiscard]] std::optional<SizeClass>
size_of(std::string_view name) noexcept;

/// Its size factor in per-mille (ours).
[[nodiscard]] constexpr std::int32_t
size_factor(SizeClass s) noexcept
{
    constexpr std::array<std::int32_t, 6>
        f{250, 500, 1000, 2000, 4000, 8000};
    return f[static_cast<std::size_t>(s)];
}

/// Its footprint's side in cells (entity-model.md,
/// section 6); gargantuan's is the species' own.
[[nodiscard]] constexpr std::int32_t
footprint_side(SizeClass s) noexcept
{
    switch (s)
    {
        case SizeClass::large:
            return 2;
        case SizeClass::huge:
            return 3;
        case SizeClass::gargantuan:
            return 4;
        default:
            return 1;
    }
}

// ---------------------------------------------------------
// Derived values (section 3)

/// The constants of the formulas: universe parameters,
/// each with the spec's default. The shape of each
/// formula is engine code.
struct Tuning
{
    std::int32_t hp_mod_factor = 2;
    std::int32_t pdc_mod_factor = 2;
    std::int32_t wound_divisor = 2;
    std::int32_t ap_factor = 10;
    std::int32_t focus_factor = 10;
    std::int32_t stamina_factor = 10;
    std::int32_t carry_g_per_str = 4000;
    std::int32_t walk_mm = 1400;
    std::int32_t walk_mm_per_mod = 100;
    std::int32_t run_mm = 3500;
    std::int32_t run_mm_per_mod = 250;
    std::int32_t jump_mm = 400;
    std::int32_t jump_mm_per_mod = 50;
    std::int32_t leap_mm = 2000;
    std::int32_t leap_mm_per_mod = 100;
    /// action points can't fall below this (section 6)
    std::int32_t ap_floor = 25;
    std::int32_t melee_stamina = 5;
    std::int32_t ranged_focus = 5;
    std::int32_t run_stamina = 2;
};

/// The values a sheet gives, under a species' bases.
struct Derived
{
    std::int32_t hp_max = 1;
    std::int32_t pdc_max = 1;
    std::int32_t wound_threshold = 0;
    std::int32_t ap = 0;
    std::int32_t focus_max = 0;
    std::int32_t stamina_max = 0;
    std::int32_t carry_g = 0;
    std::int32_t walk_mm = 0;
    std::int32_t run_mm = 0;
    std::int32_t jump_mm = 0;
    std::int32_t leap_mm = 0;
};

/// The bases a species sets (12 HP and 24 PDC for
/// humans, Jesse).
struct Bases
{
    std::int32_t hp = 12;
    std::int32_t pdc = 24;
};

[[nodiscard]] Derived
derive(
    const Attributes &a,
    const Bases &b,
    const Tuning &t = {}) noexcept;

/// HP: base + End + mod(End) * 2 (Jesse), at least 1.
[[nodiscard]] std::int32_t
hp_max(
    std::int32_t base,
    std::int32_t end,
    const Tuning &t = {}) noexcept;

/// PDC: base + End + mod(End) * 2 + Str + mod(Str) * 2
/// (ours to add both), at least 1.
[[nodiscard]] std::int32_t
pdc_max(
    std::int32_t base,
    std::int32_t end,
    std::int32_t str,
    const Tuning &t = {}) noexcept;

/// Action points a step of 1 m costs at `speed_mm` per
/// turn: points * 1000 / speed (ours, from the real-speed
/// rule): 71 walking, 28 running for 100 points.
[[nodiscard]] std::int32_t
step_cost(
    std::int32_t points,
    std::int32_t speed_mm) noexcept;

/// Perception: mod(IQ) + the Focus band's modifier.
[[nodiscard]] constexpr std::int32_t
perception(
    const Attributes &a,
    std::int32_t focus_mod) noexcept
{
    return a.modifier(Attr::iq) + focus_mod;
}

/// A sense's range: species range * (10 + Perception) /
/// 10, at least 1 when the species has the sense.
[[nodiscard]] std::int32_t
sense_range(
    std::int32_t species_range,
    std::int32_t perception) noexcept;

// ---------------------------------------------------------
// Pools (section 4)

enum class PoolBand : std::uint8_t
{
    full,
    strained,
    exhausted,
};

/// An integer current and maximum.
struct Pool
{
    std::int32_t cur = 0;
    std::int32_t max = 0;

    [[nodiscard]] PoolBand
    band() const noexcept;

    /// The band's modifier: 0, -2 or -5.
    [[nodiscard]] std::int32_t
    modifier() const noexcept;

    /// Take up to `n`; what was taken.
    std::int32_t
    spend(std::int32_t n) noexcept;

    /// Add up to the maximum; what was added.
    std::int32_t
    restore(std::int32_t n) noexcept;

    void
    fill() noexcept
    {
        cur = max;
    }

    [[nodiscard]] bool
    empty() const noexcept
    {
        return cur <= 0;
    }

    friend constexpr bool
    operator==(const Pool &, const Pool &) = default;
};

[[nodiscard]] constexpr std::int32_t
band_modifier(PoolBand b) noexcept
{
    return b == PoolBand::full       ? 0
           : b == PoolBand::strained ? -2
                                     : -5;
}

// ---------------------------------------------------------
// Activity meter and tolerance (section 5)

/// One pool's depletion meter (Stamina's or Focus's).
struct Meter
{
    /// depletions since the last full sleep
    std::int32_t count = 0;
    /// the pool was in the exhausted band at the last
    /// look, so a depletion counts once until it climbs
    /// out (ours)
    bool was_exhausted = false;

    friend constexpr bool
    operator==(const Meter &, const Meter &) = default;
};

/// Tolerance: attribute / 5 + training level / 3 + the
/// life stage's shift (ours for the shape).
[[nodiscard]] constexpr std::int32_t
tolerance(
    std::int32_t attribute,
    std::int32_t training_level,
    std::int32_t stage_shift) noexcept
{
    return attribute / 5 + training_level / 3 + stage_shift;
}

/// What a meter's count past its tolerance means.
enum class Weariness : std::uint8_t
{
    none,
    /// Fatigued (Stamina) or Mental fog (Focus)
    tired,
    exhausted,
};

[[nodiscard]] constexpr Weariness
weariness(std::int32_t count, std::int32_t tol) noexcept
{
    if (count > 2 * tol)
    {
        return Weariness::exhausted;
    }
    return count > tol ? Weariness::tired : Weariness::none;
}

/// Count a depletion when the pool first reaches the
/// exhausted band; true when it did.
bool
note_depletion(Meter &m, const Pool &p) noexcept;

// ---------------------------------------------------------
// Skills (skills.md)

/// Integer skill ids: the core skills are 1 to 10; a
/// universe's skills are numbered from 1000 by load order
/// (ours).
using SkillId = std::uint16_t;

namespace skill
{
inline constexpr SkillId melee = 1;
inline constexpr SkillId marksmanship = 2;
inline constexpr SkillId throwing = 3;
inline constexpr SkillId dodge = 4;
inline constexpr SkillId driving = 5;
inline constexpr SkillId piloting = 6;
inline constexpr SkillId first_aid = 7;
inline constexpr SkillId observation = 8;
inline constexpr SkillId conditioning = 9;
inline constexpr SkillId concentration = 10;
inline constexpr SkillId first_universe = 1000;
} // namespace skill

/// Which pool practising a skill spends.
enum class SkillKind : std::uint8_t
{
    technical,
    physical,
};

/// A core skill as the engine defines it (section 4).
struct CoreSkill
{
    SkillId id = 0;
    std::string_view name;
    SkillKind kind = SkillKind::technical;
    Attr attribute = Attr::iq;
    /// its specializations' ids, numbered from 1
    std::span<const std::string_view> specializations;
    bool hidden = false;
};

/// Every core skill, by id order.
[[nodiscard]] std::span<const CoreSkill>
core_skills() noexcept;

/// The core skill named `name`, or null.
[[nodiscard]] const CoreSkill *
core_skill(std::string_view name) noexcept;

[[nodiscard]] const CoreSkill *
core_skill(SkillId id) noexcept;

/// The specialization's number (from 1) in a core skill,
/// or 0.
[[nodiscard]] std::uint8_t
specialization_of(
    SkillId id,
    std::string_view name) noexcept;

/// One skill a character has above zero (section 3).
struct SkillEntry
{
    SkillId skill = 0;
    std::uint8_t specialization = 0;
    std::uint8_t theory = 0;
    std::uint32_t practice_xp = 0;
    /// the day it was last used
    std::uint32_t last_used = 0;
    std::uint8_t peak = 0;

    friend constexpr bool
    operator==(const SkillEntry &, const SkillEntry &)
        = default;
};

/// The highest L with xp >= 100 * L * L.
[[nodiscard]] std::int32_t
practice_level(std::uint32_t xp) noexcept;

/// The experience level L needs: 100 * L * L.
[[nodiscard]] constexpr std::uint32_t
xp_for_level(std::int32_t level) noexcept
{
    return level <= 0
               ? 0u
               : 100u * static_cast<std::uint32_t>(level)
                     * static_cast<std::uint32_t>(level);
}

/// A character's skills: a small array sorted by skill,
/// then specialization.
class Skills
{
public:
    /// The entry, or null.
    [[nodiscard]] const SkillEntry *
    find(SkillId s, std::uint8_t spec = 0) const noexcept;

    /// The entry, made at zero if missing.
    SkillEntry &
    entry(SkillId s, std::uint8_t spec = 0);

    /// The level a check adds: the specialization's
    /// practice level + 1 when the check names one the
    /// character has, else the skill's practice level.
    [[nodiscard]] std::int32_t
    level(SkillId s, std::uint8_t spec = 0) const noexcept;

    /// Set a level outright (making a character): its
    /// experience, theory to match, peak.
    void
    set_level(
        SkillId s,
        std::int32_t level,
        std::uint8_t spec = 0);

    /// Add experience from practice, capped at theory + 2
    /// (section 3); the experience actually added.
    std::uint32_t
    practise(
        SkillId s,
        std::uint8_t spec,
        std::uint32_t xp,
        std::uint32_t day);

    /// One day of rust for every skill (section 6).
    void
    rust_day(std::uint32_t day);

    [[nodiscard]] std::span<const SkillEntry>
    entries() const noexcept
    {
        return entries_;
    }

    void
    restore(std::vector<SkillEntry> e)
    {
        entries_ = std::move(e);
    }

    friend bool
    operator==(const Skills &, const Skills &) = default;

private:
    std::vector<SkillEntry> entries_;
};

/// Days unused before rust starts (Jesse, "after 1 month
/// unused"; 30 days of game time, our reading).
inline constexpr std::uint32_t rust_after_days = 30;

/// One day of rust on one entry: 1 per-mille of its
/// experience, at least 1, never below half its peak's
/// experience (ours).
void
rust(SkillEntry &e, std::uint32_t day) noexcept;

/// Experience a skill use teaches (section 5): 1 +
/// difficulty / 5 for a success (at least 1), half that
/// for a failure, none for 0 (ours).
[[nodiscard]] std::uint32_t
practice_xp(
    std::int32_t outcome,
    std::int32_t difficulty) noexcept;

// ---------------------------------------------------------
// Outcomes (skills.md, section 7)

/// The band of an outcome: (|o| + 2) / 3 with its sign,
/// capped at 5 and -4.
[[nodiscard]] constexpr std::int32_t
outcome_band(std::int32_t o) noexcept
{
    if (o == 0)
    {
        return 0;
    }
    const std::int32_t m = ((o < 0 ? -o : o) + 2) / 3;
    return o > 0 ? std::min(m, 5) : -std::min(m, 4);
}

/// The engine's words for a band, -4 to 5.
[[nodiscard]] std::string_view
band_words(std::int32_t band) noexcept;

/// The difficulties (resolution.md, section 2; ours).
namespace difficulty
{
inline constexpr std::int32_t trivial = -3;
inline constexpr std::int32_t easy = 0;
inline constexpr std::int32_t ordinary = 3;
inline constexpr std::int32_t hard = 6;
inline constexpr std::int32_t very_hard = 9;
inline constexpr std::int32_t heroic = 12;
} // namespace difficulty

} // namespace sqgame

namespace sqgame
{

std::optional<Attr>
attr_of(std::string_view name) noexcept
{
    for (std::size_t i = 0; i < attr_count; ++i)
    {
        const auto a = static_cast<Attr>(i);
        if (attr_name(a) == name)
        {
            return a;
        }
    }
    return std::nullopt;
}

Incapacity
incapacity(const Attributes &a) noexcept
{
    Incapacity i;
    i.cannot_lift = a.zero(Attr::strength);
    i.collapsed = a.zero(Attr::endurance);
    i.cannot_move = a.zero(Attr::speed);
    i.unconscious = a.zero(Attr::iq) || a.zero(Attr::will);
    i.no_hands = a.zero(Attr::dexterity);
    return i;
}

std::int32_t
attr_band(std::int32_t s) noexcept
{
    if (s <= 0)
    {
        return 0;
    }
    if (s <= 5)
    {
        return 1;
    }
    if (s <= 8)
    {
        return 2;
    }
    if (s <= 12)
    {
        return 3;
    }
    if (s <= 15)
    {
        return 4;
    }
    if (s <= 20)
    {
        return 5;
    }
    return s <= 30 ? 6 : 7;
}

std::optional<SizeClass>
size_of(std::string_view name) noexcept
{
    constexpr std::array<std::string_view, 6> names{
        "tiny",
        "small",
        "medium",
        "large",
        "huge",
        "gargantuan"};
    for (std::size_t i = 0; i < names.size(); ++i)
    {
        if (names[i] == name)
        {
            return static_cast<SizeClass>(i);
        }
    }
    return std::nullopt;
}

std::int32_t
hp_max(
    std::int32_t base,
    std::int32_t end,
    const Tuning &t) noexcept
{
    return std::max(
        1,
        base + end + mod(end) * t.hp_mod_factor);
}

std::int32_t
pdc_max(
    std::int32_t base,
    std::int32_t end,
    std::int32_t str,
    const Tuning &t) noexcept
{
    return std::max(
        1,
        base + end + mod(end) * t.pdc_mod_factor + str
            + mod(str) * t.pdc_mod_factor);
}

Derived
derive(
    const Attributes &a,
    const Bases &b,
    const Tuning &t) noexcept
{
    Derived d;
    const std::int32_t end = a[Attr::endurance];
    const std::int32_t str = a[Attr::strength];
    const std::int32_t spd = a[Attr::speed];
    d.hp_max = hp_max(b.hp, end, t);
    d.pdc_max = pdc_max(b.pdc, end, str, t);
    d.wound_threshold = end / t.wound_divisor;
    d.ap = spd * t.ap_factor;
    d.focus_max = a[Attr::will] * t.focus_factor;
    d.stamina_max = end * t.stamina_factor;
    d.carry_g = str * t.carry_g_per_str;
    d.walk_mm = std::max(
        0,
        t.walk_mm + mod(spd) * t.walk_mm_per_mod);
    d.run_mm = std::max(
        0,
        t.run_mm + mod(spd) * t.run_mm_per_mod);
    d.jump_mm = std::max(
        0,
        t.jump_mm + mod(str) * t.jump_mm_per_mod);
    d.leap_mm = std::max(
        0,
        t.leap_mm
            + (mod(str) + mod(spd)) * t.leap_mm_per_mod);
    if (spd == 0 && a.has(Attr::speed))
    {
        d.walk_mm = 0;
        d.run_mm = 0;
    }
    return d;
}

std::int32_t
step_cost(
    std::int32_t points,
    std::int32_t speed_mm) noexcept
{
    if (speed_mm <= 0)
    {
        return std::numeric_limits<std::int32_t>::max();
    }
    return static_cast<std::int32_t>(
        floor_div(std::int64_t{points} * 1000, speed_mm));
}

std::int32_t
sense_range(
    std::int32_t species_range,
    std::int32_t perception) noexcept
{
    if (species_range <= 0)
    {
        return 0;
    }
    return std::max(
        1,
        static_cast<std::int32_t>(floor_div(
            std::int64_t{species_range} * (10 + perception),
            10)));
}

PoolBand
Pool::band() const noexcept
{
    if (max <= 0)
    {
        return PoolBand::full;
    }
    // Half or more is full; a fifth to under half is
    // strained; under a fifth, exhausted. Compared as
    // products, so no rounding.
    if (std::int64_t{cur} * 2 >= max)
    {
        return PoolBand::full;
    }
    if (std::int64_t{cur} * 5 >= max)
    {
        return PoolBand::strained;
    }
    return PoolBand::exhausted;
}

std::int32_t
Pool::modifier() const noexcept
{
    return band_modifier(band());
}

std::int32_t
Pool::spend(std::int32_t n) noexcept
{
    const std::int32_t took
        = std::clamp(n, 0, std::max(cur, 0));
    cur -= took;
    return took;
}

std::int32_t
Pool::restore(std::int32_t n) noexcept
{
    const std::int32_t added
        = std::clamp(n, 0, std::max(max - cur, 0));
    cur += added;
    return added;
}

bool
note_depletion(Meter &m, const Pool &p) noexcept
{
    const bool now = p.band() == PoolBand::exhausted;
    const bool counted = now && !m.was_exhausted;
    if (counted)
    {
        ++m.count;
    }
    m.was_exhausted = now;
    return counted;
}

namespace
{

constexpr std::array<std::string_view, 4> melee_specs{
    "unarmed",
    "blades",
    "blunt",
    "polearms"};
constexpr std::array<std::string_view, 4> marks_specs{
    "pistols",
    "rifles",
    "heavy",
    "energy"};
constexpr std::array<std::string_view, 2> driving_specs{
    "ground",
    "water"};
constexpr std::array<std::string_view, 2> piloting_specs{
    "air",
    "space"};

constexpr std::array<CoreSkill, 10> cores{
    CoreSkill{
        skill::melee,
        "melee",
        SkillKind::physical,
        Attr::dexterity,
        melee_specs,
        false},
    CoreSkill{
        skill::marksmanship,
        "marksmanship",
        SkillKind::technical,
        Attr::dexterity,
        marks_specs,
        false},
    CoreSkill{
        skill::throwing,
        "throwing",
        SkillKind::physical,
        Attr::dexterity,
        {},
        false},
    CoreSkill{
        skill::dodge,
        "dodge",
        SkillKind::physical,
        Attr::speed,
        {},
        false},
    CoreSkill{
        skill::driving,
        "driving",
        SkillKind::technical,
        Attr::dexterity,
        driving_specs,
        false},
    CoreSkill{
        skill::piloting,
        "piloting",
        SkillKind::technical,
        Attr::iq,
        piloting_specs,
        false},
    CoreSkill{
        skill::first_aid,
        "first_aid",
        SkillKind::technical,
        Attr::iq,
        {},
        false},
    CoreSkill{
        skill::observation,
        "observation",
        SkillKind::technical,
        Attr::iq,
        {},
        false},
    CoreSkill{
        skill::conditioning,
        "conditioning",
        SkillKind::physical,
        Attr::endurance,
        {},
        true},
    CoreSkill{
        skill::concentration,
        "concentration",
        SkillKind::technical,
        Attr::will,
        {},
        true},
};

} // namespace

std::span<const CoreSkill>
core_skills() noexcept
{
    return cores;
}

const CoreSkill *
core_skill(std::string_view name) noexcept
{
    for (const CoreSkill &c : cores)
    {
        if (c.name == name)
        {
            return &c;
        }
    }
    return nullptr;
}

const CoreSkill *
core_skill(SkillId id) noexcept
{
    if (id >= 1 && id <= cores.size())
    {
        return &cores[id - 1u];
    }
    return nullptr;
}

std::uint8_t
specialization_of(
    SkillId id,
    std::string_view name) noexcept
{
    const CoreSkill *c = core_skill(id);
    if (c == nullptr)
    {
        return 0;
    }
    for (std::size_t i = 0; i < c->specializations.size();
         ++i)
    {
        if (c->specializations[i] == name)
        {
            return static_cast<std::uint8_t>(i + 1);
        }
    }
    return 0;
}

std::int32_t
practice_level(std::uint32_t xp) noexcept
{
    std::int32_t l = 0;
    while (xp >= xp_for_level(l + 1))
    {
        ++l;
    }
    return l;
}

const SkillEntry *
Skills::find(SkillId s, std::uint8_t spec) const noexcept
{
    auto it = std::ranges::lower_bound(
        entries_,
        std::pair{s, spec},
        {},
        [](const SkillEntry &e)
        { return std::pair{e.skill, e.specialization}; });
    if (it != entries_.end() && it->skill == s
        && it->specialization == spec)
    {
        return &*it;
    }
    return nullptr;
}

SkillEntry &
Skills::entry(SkillId s, std::uint8_t spec)
{
    auto it = std::ranges::lower_bound(
        entries_,
        std::pair{s, spec},
        {},
        [](const SkillEntry &e)
        { return std::pair{e.skill, e.specialization}; });
    if (it != entries_.end() && it->skill == s
        && it->specialization == spec)
    {
        return *it;
    }
    SkillEntry e;
    e.skill = s;
    e.specialization = spec;
    return *entries_.insert(it, e);
}

std::int32_t
Skills::level(SkillId s, std::uint8_t spec) const noexcept
{
    if (spec != 0)
    {
        if (const SkillEntry *e = find(s, spec))
        {
            return practice_level(e->practice_xp) + 1;
        }
    }
    const SkillEntry *e = find(s, 0);
    return e ? practice_level(e->practice_xp) : 0;
}

void
Skills::set_level(
    SkillId s,
    std::int32_t level,
    std::uint8_t spec)
{
    SkillEntry &e = entry(s, spec);
    e.practice_xp = xp_for_level(level);
    e.theory = static_cast<std::uint8_t>(
        std::clamp(level, 0, 10));
    e.peak = static_cast<std::uint8_t>(
        std::max<std::int32_t>(e.peak, level));
}

std::uint32_t
Skills::practise(
    SkillId s,
    std::uint8_t spec,
    std::uint32_t xp,
    std::uint32_t day)
{
    SkillEntry &e = entry(s, spec);
    e.last_used = day;
    const std::uint32_t cap = xp_for_level(e.theory + 2);
    const std::uint32_t before = e.practice_xp;
    e.practice_xp = std::max(
        before,
        std::min<std::uint32_t>(cap, before + xp));
    e.peak = static_cast<std::uint8_t>(std::max(
        std::int32_t{e.peak},
        practice_level(e.practice_xp)));
    return e.practice_xp - before;
}

void
Skills::rust_day(std::uint32_t day)
{
    for (SkillEntry &e : entries_)
    {
        rust(e, day);
    }
}

void
rust(SkillEntry &e, std::uint32_t day) noexcept
{
    if (day < e.last_used + rust_after_days)
    {
        return;
    }
    const std::uint32_t floor = xp_for_level(e.peak / 2);
    if (e.practice_xp <= floor)
    {
        return;
    }
    const std::uint32_t loss
        = std::max<std::uint32_t>(1, e.practice_xp / 1000);
    e.practice_xp = std::max(floor, e.practice_xp - loss);
}

std::uint32_t
practice_xp(
    std::int32_t outcome,
    std::int32_t difficulty) noexcept
{
    if (outcome == 0)
    {
        return 0;
    }
    const std::int32_t success = std::max(
        1,
        1
            + static_cast<std::int32_t>(
                floor_div(difficulty, 5)));
    return static_cast<std::uint32_t>(
        outcome > 0 ? success : success / 2);
}

std::string_view
band_words(std::int32_t band) noexcept
{
    switch (band)
    {
        case 5:
            return "legendary";
        case 4:
            return "masterful";
        case 3:
            return "excellent";
        case 2:
            return "clean success";
        case 1:
            return "partial";
        case 0:
            return "nothing happened, effort wasted";
        case -1:
            return "botched";
        case -2:
            return "failed, with a cost";
        case -3:
            return "disastrous";
        default:
            return band > 0 ? "legendary" : "catastrophic";
    }
}

} // namespace sqgame
