// sqgame.entities: one store for objects, creatures and
// agents (docs/specs/entity-model.md).
//
// An entity is a slot with a generation (its handle, for
// this session) and a world id (forever). Its components
// are plain structs, one dense table per type, indexed
// through the slot. Every entity has an Identity and a
// Location; the single-place rule holds because a Location
// changes only through Store::move, which takes the
// entity out of its old place and puts it in the new one
// in one call. The store keeps, for every grid cell, the
// entities whose footprint covers it, and for every
// holder the things it carries, wears or wields.
//
// The components' logic lives with the systems that own
// them (combat, minds, vehicles); here is their data.

export module sqgame.entities;

import std;
import sqgame.coords;
import sqgame.lists;
import sqgame.payload;
import sqgame.rules;
import sqgame.catalog;

export namespace sqgame
{

/// An entity's handle: valid in one session only.
struct Handle
{
    std::uint32_t slot = 0;
    /// 0: no entity
    std::uint32_t gen = 0;

    [[nodiscard]] explicit
    operator bool() const noexcept
    {
        return gen != 0;
    }

    friend constexpr bool
    operator==(const Handle &, const Handle &) = default;
};

/// A world id: given once, never reused. 0 is none.
using WorldId = std::uint64_t;

enum class EntityKind : std::uint8_t
{
    object,
    creature,
    agent,
};

enum class Detail : std::uint8_t
{
    full,
    summary,
};

struct Identity
{
    WorldId id = 0;
    EntityKind kind = EntityKind::object;
    /// the species (creatures, agents), item (objects) or
    /// vehicle record it was made from, by number
    std::uint32_t templ = 0;
    /// for objects: true when templ is a vehicle record
    bool is_vehicle = false;
    Detail detail = Detail::full;
};

/// Where an entity is: exactly one of these.
enum class PlaceKind : std::uint8_t
{
    nowhere,
    grid,
    carried,
    worn,
    wielded,
    installed,
};

struct Location
{
    PlaceKind kind = PlaceKind::nowhere;
    /// on a grid or installed: the grid's number
    std::uint32_t grid = 0;
    /// on a grid: the reference cell (north-west of the
    /// footprint); installed: the vessel cell
    TileAbs cell;
    std::uint8_t facing = 0;
    /// carried, worn or wielded: the holder's world id
    WorldId holder = 0;
    /// the pocket, the worn layer or the hand; installed:
    /// its place in the cell's stack
    std::uint8_t slot = 0;

    friend constexpr bool
    operator==(const Location &, const Location &)
        = default;
};

[[nodiscard]] inline Location
on_grid(
    std::uint32_t grid,
    TileAbs cell,
    std::uint8_t facing = 0)
{
    Location p;
    p.kind = PlaceKind::grid;
    p.grid = grid;
    p.cell = cell;
    p.facing = facing;
    return p;
}

[[nodiscard]] inline Location
held(PlaceKind kind, WorldId holder, std::uint8_t slot = 0)
{
    Location p;
    p.kind = kind;
    p.holder = holder;
    p.slot = slot;
    return p;
}

/// How much room it takes on a grid (entity-model.md,
/// section 6).
struct Footprint
{
    SizeClass size = SizeClass::medium;
    /// side of the square footprint, in cells
    std::uint8_t side = 1;
    /// levels
    std::uint8_t height = 1;
    /// it stands in the way of others' moves
    bool blocks = true;
};

/// An item: count, charges, grade (items.md, section 3).
struct Item
{
    std::uint32_t kind = 0;
    std::uint32_t count = 1;
    std::uint32_t charges = 0;
    /// for a gun: the ammunition record loaded (0: none)
    std::uint32_t ammo = 0;
    std::uint8_t grade = 0;
    /// held in two hands: the second hand's part (the
    /// first is its Location's slot); 255 when it isn't
    /// (items.md version 2, section 6)
    std::uint8_t second = 255;
};

/// One pocket's rules, the player's own (items.md version
/// 2, section 4: CDDA's pocket settings, saved with the
/// item in the world).
struct PocketRule
{
    /// higher fills first when the engine picks
    std::int32_t priority = 0;
    /// item record ids or categories: only these go in on
    /// their own
    std::vector<std::string> allow;
    /// item record ids or categories that never go in on
    /// their own
    std::vector<std::string> block;
    /// the engine never fills it on its own
    bool manual = false;

    friend bool
    operator==(const PocketRule &, const PocketRule &)
        = default;
};

/// An item's pockets' rules, by pocket number.
struct PocketRules
{
    std::vector<PocketRule> pockets;
};

/// A loadout's hand: what it holds and how.
struct LoadoutHand
{
    WorldId item = 0;
    /// the hand's part index
    std::uint8_t hand = 0;
    /// held in both hands
    bool both = false;
};

/// Where an item goes when a loadout is switched in.
struct LoadoutHome
{
    WorldId item = 0;
    WorldId holder = 0;
    std::uint8_t pocket = 0;
};

/// A named set of what the hands hold (items.md version
/// 2, section 9).
struct Loadout
{
    std::string name;
    std::vector<LoadoutHand> hands;
    std::vector<LoadoutHome> put_away;
};

/// A being's hands: its primary hand, whether both work
/// as one, its loadouts (items.md version 2, sections 6
/// and 9).
struct Hands
{
    /// its primary hand's part; -1: its body plan's
    std::int8_t primary = -1;
    bool ambidextrous = false;
    std::vector<Loadout> loadouts;
};

/// What resists a hit (damage.md, section 3).
struct Resist
{
    /// on top of the record's own (a creature's natural
    /// armour, a fitted plate)
    Resistance extra;
    Pool sdc;
    bool sensitive = false;
    bool broken = false;
};

/// Tissue state bits of one part, per layer.
enum class TissueState : std::uint8_t
{
    skin_cut = 1,
    flesh_cut = 2,
    bone_broken = 4,
    organs_hit = 8,
    burnt = 16,
    severed = 32,
    disabled = 64,
};

enum class Injury : std::uint8_t
{
    bruised,
    cut,
    broken,
    severed,
    burnt,
    internal,
};

template <>
struct Names<Injury>
{
    static constexpr std::array<std::string_view, 6> all{
        "bruised",
        "cut",
        "broken",
        "severed",
        "burnt",
        "internal"};
};

/// An injury or a wound on a part (entity-model.md,
/// section 5).
struct Mark
{
    std::uint8_t part = 0;
    Injury kind = Injury::bruised;
    /// a wound (PDC) or an injury (HP)
    bool wound = false;
    bool treated = false;
    /// the turn it was made
    std::int64_t at = 0;

    friend constexpr bool
    operator==(const Mark &, const Mark &) = default;
};

struct Body
{
    /// the body plan's number
    std::uint32_t plan = 0;
    /// TissueState bits per part
    std::vector<std::uint8_t> state;
    std::vector<Mark> marks;

    [[nodiscard]] bool
    is(std::size_t part, TissueState s) const noexcept
    {
        return part < state.size()
               && (state[part]
                   & static_cast<std::uint8_t>(s))
                      != 0;
    }

    void
    set(std::size_t part, TissueState s)
    {
        if (part < state.size())
        {
            state[part] = static_cast<std::uint8_t>(
                state[part] | static_cast<std::uint8_t>(s));
        }
    }
};

/// The engine's conditions (entity-model.md, section 5):
/// every universe has them.
enum class Condition : std::uint8_t
{
    injured,
    wounded,
    bleeding,
    pain,
    fatigued,
    exhausted,
    mental_fog,
    infected,
    prone,
    hypoxia,
    vacuum,
    incapacitated,
};

template <>
struct Names<Condition>
{
    static constexpr std::array<std::string_view, 12> all{
        "injured",
        "wounded",
        "bleeding",
        "pain",
        "fatigued",
        "exhausted",
        "mental_fog",
        "infected",
        "prone",
        "hypoxia",
        "vacuum",
        "incapacitated"};
};

struct ConditionAt
{
    Condition kind = Condition::injured;
    std::uint16_t stacks = 1;
    /// turns left; -1 until treated
    std::int32_t turns = -1;

    friend constexpr bool
    operator==(const ConditionAt &, const ConditionAt &)
        = default;
};

struct Conditions
{
    std::vector<ConditionAt> list;

    [[nodiscard]] std::int32_t
    stacks(Condition c) const noexcept
    {
        std::int32_t n = 0;
        for (const ConditionAt &a : list)
        {
            if (a.kind == c)
            {
                n += a.stacks;
            }
        }
        return n;
    }

    /// Add `n` stacks of `c`, with `turns` (-1: until
    /// treated).
    void
    add(Condition c,
        std::int32_t n = 1,
        std::int32_t turns = -1);

    /// Take up to `n` stacks of `c` off; how many.
    std::int32_t
    remove(Condition c, std::int32_t n = 1);

    /// Set a condition on or off (no stacking).
    void
    set(Condition c, bool on, std::int32_t turns = -1);
};

struct Pools
{
    Pool hp;
    Pool pdc;
    Pool focus;
    Pool stamina;
    Pool energy;
    Meter stamina_meter;
    Meter focus_meter;
    /// turns since Stamina and Focus were last spent
    std::int32_t stamina_rest = 0;
    std::int32_t focus_rest = 0;
    /// the bleed has drained HP once, and left its one
    /// injury (damage.md, section 7)
    bool bleed_injury = false;
};

/// Proficiencies, as bits (skills.md, section 8).
enum class Proficiency : std::uint8_t
{
    combat_reflexes,
    warning_sensor,
    /// off-hand weapons: no off-hand penalty (items.md
    /// version 2, section 6)
    off_hand,
};

struct Sheet
{
    std::uint32_t species = 0;
    Attributes potential;
    Attributes current;
    Skills skills;
    std::uint32_t proficiencies = 0;
    std::int64_t age_days = 0;

    [[nodiscard]] bool
    has(Proficiency p) const noexcept
    {
        return (proficiencies
                & (1u << static_cast<unsigned>(p)))
               != 0;
    }

    void
    grant(Proficiency p) noexcept
    {
        proficiencies |= 1u << static_cast<unsigned>(p);
    }
};

/// Who chooses its acts.
enum class Controller : std::uint8_t
{
    player,
    simple,
    mind,
    none,
};

/// One move of a planned activity: an item to a place,
/// at its cost (items.md version 2, sections 8 and 9).
struct PlanStep
{
    Verb verb = Verb::wait;
    WorldId item = 0;
    Location to;
    /// held in both hands: the second hand (255: none)
    std::uint8_t second = 255;
    std::int32_t cost = 0;
};

/// An act running past its actor's turn (verbs.md,
/// section 2).
struct Activity
{
    Verb verb = Verb::wait;
    WorldId target = 0;
    std::uint8_t part = 0;
    /// action points still to spend
    std::int32_t remaining = 0;
    /// a planned activity's moves (putting on under an
    /// outer layer, a loadout's switch), done in order as
    /// their points are spent
    std::vector<PlanStep> plan;
    /// moves of the plan done
    std::uint8_t done = 0;
};

struct ActorState
{
    /// points left this turn (may be below zero: debt)
    std::int32_t points = 0;
    /// the budget each turn
    std::int32_t budget = 100;
    Reaction stance = Reaction::dodge;
    Controller controller = Controller::simple;
    std::int32_t recoil = 0;
    std::int32_t aim = 0;
    WorldId aim_at = 0;
    /// the next reaction this turn has this term (a
    /// feint's -4)
    std::int32_t reaction_term = 0;
    bool moved_this_turn = false;
    bool running = false;
    /// its next diagonal step is the second of a pair and
    /// costs double: diagonals alternate normal and double
    /// cost, the tabletop rule (Jesse, Dec 23: "do
    /// alternating"). Straight steps keep the count; any
    /// other act, or a turn without a step, ends the walk
    /// and resets it (ours).
    bool diagonal_used = false;
    std::optional<Activity> activity;
    /// a squad leader whose orders it takes (0: none)
    WorldId leader = 0;
    /// faction: beings of different factions are hostile
    /// (Sprint 3's stand-in for Sprint 9's ties; ours)
    std::uint16_t faction = 0;
};

/// A creature's hard-coded behaviour (behaviour.md,
/// section 2).
struct SimpleMind
{
    Behaviour behaviour = Behaviour::wander;
    TileAbs home;
    std::int32_t radius = 8;
    std::uint32_t prey = 0;
    std::int32_t flee_below = 0;
    WorldId target = 0;
    WorldId fleeing = 0;
};

/// The place an agent last perceived another being.
struct Seen
{
    WorldId who = 0;
    TileAbs cell;
    std::uint32_t grid = 0;
    std::int64_t turn = 0;
    bool saw = false;
};

/// One consideration's line in a decision trace.
struct TraceLine
{
    std::uint16_t offer = 0;
    WorldId target = 0;
    OfferBand band = OfferBand::idle;
    std::int32_t score = 0;
    bool won = false;
    /// each consideration: signal value, curve, weight
    std::vector<std::array<std::int32_t, 3>> parts;
};

struct Trace
{
    std::int64_t turn = 0;
    Domain domain = Domain::rest;
    OfferBand band = OfferBand::idle;
    std::int32_t steps = 0;
    bool fast = false;
    std::vector<TraceLine> lines;
};

enum class Tier : std::uint8_t
{
    background,
    named,
    cast,
    player,
};

struct Goal
{
    Verb verb = Verb::wait;
    WorldId target = 0;
    TileAbs place;
};

/// An agent's mind (behaviour.md, section 3).
struct Mind
{
    /// one per trait dimension, engine's then universe's,
    /// -100 to 100
    std::vector<std::int16_t> traits;
    std::int32_t fear = 0;
    std::int32_t anger = 0;
    std::vector<Goal> goals;
    Tier tier = Tier::named;
    Domain domain = Domain::rest;
    TileAbs post;
    std::vector<Seen> seen;
    /// last turn's winning offer, for fast thinking
    std::int32_t habit_offer = -1;
    WorldId habit_target = 0;
    /// an order from its leader, as an act
    std::optional<std::pair<Verb, WorldId>> order;
    /// the last 8 decisions
    std::deque<Trace> traces;
    /// steps spent toward the next Focus point
    std::int32_t focus_steps = 0;
};

/// A vehicle's state (vehicles.md); its parts are its
/// vessel grid's installed entities.
struct Vehicle
{
    /// the vessel grid's number
    std::uint32_t grid = 0;
    /// velocity in whole tiles per turn, forward positive
    std::int32_t velocity = 0;
    /// -1, 0 or +1, set by `drive`
    std::int32_t throttle = 0;
    /// steering asked: -3 to +3 steps
    std::int32_t steer = 0;
    /// space offset in its parent cell, per axis
    std::array<std::int64_t, 3> offset_mm{};
    WorldId driver = 0;
};

/// What an entity in the bubble costs, roughly.
struct EntityBytes
{
    std::size_t components = 0;
    std::size_t heap = 0;
};

/// The single-place error a move found, or none.
enum class MoveError : std::uint8_t
{
    none,
    stale,
    no_holder,
    cycle,
};

namespace detail
{

/// A dense table of one component type, indexed through
/// the slot (a sparse set).
template <class C>
class Table
{
public:
    [[nodiscard]] C *
    get(std::uint32_t slot) noexcept
    {
        if (slot >= index_.size() || index_[slot] == none)
        {
            return nullptr;
        }
        return &data_[index_[slot]];
    }

    [[nodiscard]] const C *
    get(std::uint32_t slot) const noexcept
    {
        if (slot >= index_.size() || index_[slot] == none)
        {
            return nullptr;
        }
        return &data_[index_[slot]];
    }

    C &
    put(std::uint32_t slot, C value)
    {
        if (slot >= index_.size())
        {
            index_.resize(slot + 1, none);
        }
        if (index_[slot] != none)
        {
            data_[index_[slot]] = std::move(value);
            return data_[index_[slot]];
        }
        index_[slot]
            = static_cast<std::uint32_t>(data_.size());
        data_.push_back(std::move(value));
        slots_.push_back(slot);
        return data_.back();
    }

    void
    erase(std::uint32_t slot)
    {
        if (slot >= index_.size() || index_[slot] == none)
        {
            return;
        }
        const std::uint32_t i = index_[slot];
        const std::uint32_t last
            = static_cast<std::uint32_t>(data_.size() - 1);
        if (i != last)
        {
            data_[i] = std::move(data_[last]);
            slots_[i] = slots_[last];
            index_[slots_[i]] = i;
        }
        data_.pop_back();
        slots_.pop_back();
        index_[slot] = none;
    }

    [[nodiscard]] std::size_t
    size() const noexcept
    {
        return data_.size();
    }

    [[nodiscard]] std::span<const std::uint32_t>
    slots() const noexcept
    {
        return slots_;
    }

    [[nodiscard]] std::size_t
    bytes() const noexcept
    {
        return data_.capacity() * sizeof(C)
               + index_.capacity() * 4
               + slots_.capacity() * 4;
    }

private:
    static constexpr std::uint32_t none = 0xffffffffu;
    std::vector<C> data_;
    std::vector<std::uint32_t> slots_;
    std::vector<std::uint32_t> index_;
};

} // namespace detail

/// What a holder has: carried, worn and wielded things.
struct Held
{
    Handle what;
    PlaceKind how = PlaceKind::carried;
    std::uint8_t slot = 0;
};

/// The summary an entity leaves when it goes out of
/// detail (entity-model.md, section 8).
struct Summary
{
    WorldId id = 0;
    std::uint32_t templ = 0;
    EntityKind kind = EntityKind::object;
    bool is_vehicle = false;
    Location place;
    std::int32_t hp = 0;
    std::int32_t pdc = 0;
    /// injuries as (part, kind)
    std::vector<std::pair<std::uint8_t, Injury>> injuries;
    /// carried stacks as (item record, count)
    std::vector<std::pair<std::uint32_t, std::uint32_t>>
        carried;
    Tier tier = Tier::background;
    Domain domain = Domain::rest;
    bool has_mind = false;

    /// Its bytes, as saved.
    [[nodiscard]] std::vector<std::byte>
    bytes() const;

    [[nodiscard]] static std::optional<Summary>
    from(std::span<const std::byte> b);

    friend bool
    operator==(const Summary &, const Summary &) = default;
};

/// Every entity of a game.
class Store
{
public:
    /// A new entity of `kind`; a new world id unless
    /// `id` is given (one read from a save).
    Handle
    create(
        EntityKind kind,
        std::uint32_t templ,
        WorldId id = 0);

    /// Destroy it and everything it holds; its slot is
    /// reused with a new generation.
    void
    destroy(Handle h);

    [[nodiscard]] bool
    alive(Handle h) const noexcept;

    /// The live entity with world id `id`, or none.
    [[nodiscard]] Handle
    find(WorldId id) const;

    [[nodiscard]] Identity &
    identity(Handle h);

    [[nodiscard]] const Identity &
    identity(Handle h) const;

    [[nodiscard]] WorldId
    id(Handle h) const
    {
        return identity(h).id;
    }

    [[nodiscard]] const Location &
    place(Handle h) const;

    /// Move to `to`: out of its old place and into the new
    /// one in one step. Refuses a holder that is missing,
    /// or one inside the thing moved (no cycles).
    MoveError
    move(Handle h, Location to);

    /// The entities whose footprint covers a cell.
    [[nodiscard]] std::span<const Handle>
    at(std::uint32_t grid, TileAbs cell) const;

    /// What a holder carries, wears and wields.
    [[nodiscard]] std::span<const Held>
    held_by(Handle holder) const;

    /// Every cell its footprint covers.
    [[nodiscard]] std::vector<TileAbs>
    cells_of(Handle h) const;

    /// The holder at the top of a chain of holders (the
    /// entity itself if on a grid).
    [[nodiscard]] Handle
    outermost(Handle h) const;

    /// The kind changes, the world id stays: a raise from
    /// creature to agent, or death to an object.
    void
    set_kind(Handle h, EntityKind k);

    template <class C>
    [[nodiscard]] C *
    get(Handle h) noexcept
    {
        return alive(h) ? table<C>().get(h.slot) : nullptr;
    }

    template <class C>
    [[nodiscard]] const C *
    get(Handle h) const noexcept
    {
        return alive(h) ? table<C>().get(h.slot) : nullptr;
    }

    template <class C>
    C &
    add(Handle h, C value)
    {
        if constexpr (std::is_same_v<C, Footprint>)
        {
            // A footprint change moves its cells in the
            // index.
            const Location p = place(h);
            unindex(h);
            C &out
                = table<C>().put(h.slot, std::move(value));
            if (p.kind == PlaceKind::grid)
            {
                index(h);
            }
            return out;
        }
        else
        {
            return table<C>().put(h.slot, std::move(value));
        }
    }

    template <class C>
    void
    remove(Handle h)
    {
        table<C>().erase(h.slot);
    }

    /// Every live entity, by slot.
    [[nodiscard]] std::vector<Handle>
    all() const;

    /// Entities that have component C.
    template <class C>
    [[nodiscard]] std::vector<Handle>
    with() const
    {
        std::vector<Handle> out;
        for (const std::uint32_t s : table<C>().slots())
        {
            out.push_back(Handle{s, gens_[s]});
        }
        std::ranges::sort(
            out,
            {},
            [](const Handle &h) { return h.slot; });
        return out;
    }

    [[nodiscard]] std::size_t
    count() const noexcept
    {
        return live_;
    }

    /// The next world id to hand out (saved).
    [[nodiscard]] WorldId
    next_id() const noexcept
    {
        return next_id_;
    }

    void
    set_next_id(WorldId n) noexcept
    {
        next_id_ = n;
    }

    /// A summary of an entity (full detail stays).
    [[nodiscard]] Summary
    summary(Handle h) const;

    /// Every entity and component, as bytes: the store's
    /// save form, by world id (handles are never saved).
    [[nodiscard]] std::vector<std::byte>
    write() const;

    /// The store from write()'s bytes, or why not.
    [[nodiscard]] static std::expected<Store, std::string>
    read(std::span<const std::byte> bytes);

    /// What one entity's components hold in RAM.
    [[nodiscard]] EntityBytes
    bytes_of(Handle h) const;

    /// Bytes of every table and index.
    [[nodiscard]] std::size_t
    bytes() const noexcept;

private:
    using Tables = std::tuple<
        detail::Table<Footprint>,
        detail::Table<Item>,
        detail::Table<PocketRules>,
        detail::Table<Hands>,
        detail::Table<Resist>,
        detail::Table<Body>,
        detail::Table<Pools>,
        detail::Table<Sheet>,
        detail::Table<Conditions>,
        detail::Table<ActorState>,
        detail::Table<SimpleMind>,
        detail::Table<Mind>,
        detail::Table<Vehicle>>;

    template <class C>
    detail::Table<C> &
    table() noexcept
    {
        return std::get<detail::Table<C>>(tables_);
    }

    template <class C>
    const detail::Table<C> &
    table() const noexcept
    {
        return std::get<detail::Table<C>>(tables_);
    }

    void
    index(Handle h);

    void
    unindex(Handle h);

    static std::uint64_t
    cell_key(std::uint32_t grid, TileAbs c) noexcept;

    std::vector<std::uint32_t> gens_;
    std::vector<Identity> ids_;
    std::vector<Location> places_;
    std::vector<std::uint32_t> free_;
    std::unordered_map<WorldId, std::uint32_t> by_id_;
    std::unordered_map<std::uint64_t, std::vector<Handle>>
        cells_;
    std::unordered_map<std::uint32_t, std::vector<Held>>
        held_;
    Tables tables_;
    WorldId next_id_ = 1;
    std::size_t live_ = 0;
};

} // namespace sqgame

namespace sqgame
{

void
Conditions::add(
    Condition c,
    std::int32_t n,
    std::int32_t turns)
{
    for (ConditionAt &a : list)
    {
        if (a.kind == c && a.turns == turns)
        {
            a.stacks = static_cast<std::uint16_t>(
                std::min(a.stacks + n, 0xffff));
            return;
        }
    }
    list.push_back(
        ConditionAt{
            c,
            static_cast<std::uint16_t>(n),
            turns});
}

std::int32_t
Conditions::remove(Condition c, std::int32_t n)
{
    std::int32_t taken = 0;
    for (ConditionAt &a : list)
    {
        if (a.kind == c && taken < n)
        {
            const std::int32_t t = std::min<std::int32_t>(
                a.stacks,
                n - taken);
            a.stacks
                = static_cast<std::uint16_t>(a.stacks - t);
            taken += t;
        }
    }
    std::erase_if(
        list,
        [](const ConditionAt &a) { return a.stacks == 0; });
    return taken;
}

void
Conditions::set(Condition c, bool on, std::int32_t turns)
{
    std::erase_if(
        list,
        [c](const ConditionAt &a) { return a.kind == c; });
    if (on)
    {
        list.push_back(ConditionAt{c, 1, turns});
    }
}

std::uint64_t
Store::cell_key(std::uint32_t grid, TileAbs c) noexcept
{
    // grid: 16 bits, z: 8, y: 20, x: 20 (a bubble's and
    // a vessel's cells fit; planet coordinates wrap
    // well inside 2^20 for an index key's purpose).
    return (std::uint64_t{grid & 0xffffu} << 48)
           | (std::uint64_t{static_cast<std::uint8_t>(c.z)}
              << 40)
           | (std::uint64_t{
                  static_cast<std::uint32_t>(c.y)
                  & 0xfffffu}
              << 20)
           | (std::uint64_t{
               static_cast<std::uint32_t>(c.x) & 0xfffffu});
}

Handle
Store::create(
    EntityKind kind,
    std::uint32_t templ,
    WorldId id)
{
    std::uint32_t slot = 0;
    if (!free_.empty())
    {
        slot = free_.back();
        free_.pop_back();
    }
    else
    {
        slot = static_cast<std::uint32_t>(gens_.size());
        gens_.push_back(0);
        ids_.emplace_back();
        places_.emplace_back();
    }
    gens_[slot] = gens_[slot] + 1;
    if (gens_[slot] == 0)
    {
        gens_[slot] = 1;
    }
    if (id == 0)
    {
        id = next_id_++;
    }
    else if (id >= next_id_)
    {
        next_id_ = id + 1;
    }
    ids_[slot]
        = Identity{id, kind, templ, false, Detail::full};
    places_[slot] = Location{};
    by_id_[id] = slot;
    ++live_;
    return Handle{slot, gens_[slot]};
}

bool
Store::alive(Handle h) const noexcept
{
    return h.gen != 0 && h.slot < gens_.size()
           && gens_[h.slot] == h.gen
           && ids_[h.slot].id != 0;
}

Handle
Store::find(WorldId id) const
{
    const auto it = by_id_.find(id);
    if (it == by_id_.end())
    {
        return {};
    }
    return Handle{it->second, gens_[it->second]};
}

Identity &
Store::identity(Handle h)
{
    if (!alive(h))
    {
        throw std::logic_error(
            "sqgame: a stale entity handle");
    }
    return ids_[h.slot];
}

const Identity &
Store::identity(Handle h) const
{
    if (!alive(h))
    {
        throw std::logic_error(
            "sqgame: a stale entity handle");
    }
    return ids_[h.slot];
}

const Location &
Store::place(Handle h) const
{
    if (!alive(h))
    {
        throw std::logic_error(
            "sqgame: a stale entity handle");
    }
    return places_[h.slot];
}

void
Store::destroy(Handle h)
{
    if (!alive(h))
    {
        return;
    }
    // What it holds goes with it.
    if (auto it = held_.find(h.slot); it != held_.end())
    {
        const std::vector<Held> inside = it->second;
        for (const Held &x : inside)
        {
            destroy(x.what);
        }
    }
    move(h, Location{});
    std::apply(
        [&](auto &...t) { (t.erase(h.slot), ...); },
        tables_);
    by_id_.erase(ids_[h.slot].id);
    ids_[h.slot] = Identity{};
    held_.erase(h.slot);
    free_.push_back(h.slot);
    --live_;
}

std::vector<TileAbs>
Store::cells_of(Handle h) const
{
    std::vector<TileAbs> out;
    const Location &p = place(h);
    if (p.kind != PlaceKind::grid)
    {
        return out;
    }
    const Footprint *f = get<Footprint>(h);
    const std::int32_t side = f ? f->side : 1;
    const std::int32_t height = f ? f->height : 1;
    for (std::int32_t z = 0; z < height; ++z)
    {
        for (std::int32_t y = 0; y < side; ++y)
        {
            for (std::int32_t x = 0; x < side; ++x)
            {
                out.push_back(
                    TileAbs{
                        p.cell.x + x,
                        p.cell.y + y,
                        static_cast<std::int8_t>(
                            p.cell.z + z)});
            }
        }
    }
    return out;
}

void
Store::index(Handle h)
{
    for (const TileAbs c : cells_of(h))
    {
        cells_[cell_key(places_[h.slot].grid, c)].push_back(
            h);
    }
}

void
Store::unindex(Handle h)
{
    if (places_[h.slot].kind != PlaceKind::grid)
    {
        return;
    }
    for (const TileAbs c : cells_of(h))
    {
        const auto key = cell_key(places_[h.slot].grid, c);
        auto it = cells_.find(key);
        if (it != cells_.end())
        {
            std::erase(it->second, h);
            if (it->second.empty())
            {
                cells_.erase(it);
            }
        }
    }
}

Handle
Store::outermost(Handle h) const
{
    Handle at = h;
    for (int guard = 0; guard < 64 && alive(at); ++guard)
    {
        const Location &p = places_[at.slot];
        if (p.kind == PlaceKind::carried
            || p.kind == PlaceKind::worn
            || p.kind == PlaceKind::wielded)
        {
            const Handle outer = find(p.holder);
            if (!outer)
            {
                return at;
            }
            at = outer;
            continue;
        }
        return at;
    }
    return at;
}

MoveError
Store::move(Handle h, Location to)
{
    if (!alive(h))
    {
        return MoveError::stale;
    }
    Handle holder;
    const bool held_place
        = to.kind == PlaceKind::carried
          || to.kind == PlaceKind::worn
          || to.kind == PlaceKind::wielded;
    if (held_place)
    {
        holder = find(to.holder);
        if (!holder)
        {
            return MoveError::no_holder;
        }
        // No cycles: the holder must not be h or inside h.
        for (Handle at = holder; alive(at);)
        {
            if (at == h)
            {
                return MoveError::cycle;
            }
            const Location &p = places_[at.slot];
            if (p.kind != PlaceKind::carried
                && p.kind != PlaceKind::worn
                && p.kind != PlaceKind::wielded)
            {
                break;
            }
            at = find(p.holder);
        }
    }
    // Out of the old place.
    const Location &from = places_[h.slot];
    if (from.kind == PlaceKind::grid)
    {
        unindex(h);
    }
    else if (
        from.kind == PlaceKind::carried
        || from.kind == PlaceKind::worn
        || from.kind == PlaceKind::wielded)
    {
        const Handle old = find(from.holder);
        if (old)
        {
            auto &list = held_[old.slot];
            std::erase_if(
                list,
                [&](const Held &x) { return x.what == h; });
        }
    }
    // Out of the hands: no second hand (items.md version
    // 2, section 6).
    if (to.kind != PlaceKind::wielded)
    {
        if (Item *it = get<Item>(h))
        {
            it->second = 255;
        }
    }
    // Into the new one.
    places_[h.slot] = to;
    if (to.kind == PlaceKind::grid)
    {
        index(h);
    }
    else if (held_place)
    {
        held_[holder.slot].push_back(
            Held{h, to.kind, to.slot});
    }
    return MoveError::none;
}

std::span<const Handle>
Store::at(std::uint32_t grid, TileAbs cell) const
{
    const auto it = cells_.find(cell_key(grid, cell));
    if (it == cells_.end())
    {
        return {};
    }
    return it->second;
}

std::span<const Held>
Store::held_by(Handle holder) const
{
    if (!alive(holder))
    {
        return {};
    }
    const auto it = held_.find(holder.slot);
    if (it == held_.end())
    {
        return {};
    }
    return it->second;
}

void
Store::set_kind(Handle h, EntityKind k)
{
    identity(h).kind = k;
}

std::vector<Handle>
Store::all() const
{
    std::vector<Handle> out;
    for (std::uint32_t s = 0; s < gens_.size(); ++s)
    {
        if (ids_[s].id != 0)
        {
            out.push_back(Handle{s, gens_[s]});
        }
    }
    return out;
}

Summary
Store::summary(Handle h) const
{
    Summary s;
    const Identity &i = identity(h);
    s.id = i.id;
    s.templ = i.templ;
    s.kind = i.kind;
    s.is_vehicle = i.is_vehicle;
    s.place = place(h);
    if (const Pools *p = get<Pools>(h))
    {
        s.hp = p->hp.cur;
        s.pdc = p->pdc.cur;
    }
    if (const Body *b = get<Body>(h))
    {
        for (const Mark &m : b->marks)
        {
            if (!m.wound)
            {
                s.injuries.emplace_back(m.part, m.kind);
            }
        }
    }
    for (const Held &x : held_by(h))
    {
        if (const Item *it = get<Item>(x.what))
        {
            auto f = std::ranges::find_if(
                s.carried,
                [&](const auto &c)
                { return c.first == it->kind; });
            if (f != s.carried.end())
            {
                f->second += it->count;
            }
            else
            {
                s.carried.emplace_back(it->kind, it->count);
            }
        }
    }
    if (const Mind *m = get<Mind>(h))
    {
        s.has_mind = true;
        s.tier = m->tier;
        s.domain = m->domain;
    }
    return s;
}

namespace
{

void
put_place(ByteWriter &w, const Location &p)
{
    w.u8(static_cast<std::uint8_t>(p.kind));
    w.u32(p.grid);
    w.i32(p.cell.x);
    w.i32(p.cell.y);
    w.i8(p.cell.z);
    w.u8(p.facing);
    w.u64(p.holder);
    w.u8(p.slot);
}

Location
get_place(ByteReader &r)
{
    Location p;
    p.kind = static_cast<PlaceKind>(r.u8());
    p.grid = r.u32();
    p.cell.x = r.i32();
    p.cell.y = r.i32();
    p.cell.z = r.i8();
    p.facing = r.u8();
    p.holder = r.u64();
    p.slot = r.u8();
    return p;
}

void
put_pool(ByteWriter &w, const Pool &p)
{
    w.i32(p.cur);
    w.i32(p.max);
}

Pool
get_pool(ByteReader &r)
{
    Pool p;
    p.cur = r.i32();
    p.max = r.i32();
    return p;
}

void
put_attrs(ByteWriter &w, const Attributes &a)
{
    for (const std::int16_t s : a.score)
    {
        w.u16(static_cast<std::uint16_t>(s));
    }
    w.u8(a.absent);
}

Attributes
get_attrs(ByteReader &r)
{
    Attributes a;
    for (std::int16_t &s : a.score)
    {
        s = static_cast<std::int16_t>(r.u16());
    }
    a.absent = r.u8();
    return a;
}

void
put_resistance(ByteWriter &w, const Resistance &x)
{
    for (const std::int8_t s : x.step)
    {
        w.i8(s);
    }
}

Resistance
get_resistance(ByteReader &r)
{
    Resistance x;
    for (std::int8_t &s : x.step)
    {
        s = r.i8();
    }
    return x;
}

/// Component tags in the save form.
enum class Tag : std::uint8_t
{
    end = 0,
    footprint = 1,
    item = 2,
    resist = 3,
    body = 4,
    pools = 5,
    sheet = 6,
    conditions = 7,
    actor = 8,
    simple_mind = 9,
    mind = 10,
    vehicle = 11,
    /// version 2: an item held in both hands' second hand
    grip = 12,
    pocket_rules = 13,
    hands = 14,
    /// an activity's planned moves, after its actor's
    plan = 15,
};

constexpr std::uint32_t store_magic = 0x53514554; // "TEQS"
/// 2: grips, pocket rules, hands, planned activities
/// (items.md version 2); version 1 stores read as they are.
constexpr std::uint16_t store_version = 2;

} // namespace

std::vector<std::byte>
Summary::bytes() const
{
    ByteWriter w;
    w.u64(id);
    w.u32(templ);
    w.u8(
        static_cast<std::uint8_t>(kind)
        | (is_vehicle ? 0x80 : 0));
    // A summary's place: grid, cell, or the holder.
    w.u8(static_cast<std::uint8_t>(place.kind));
    if (place.kind == PlaceKind::grid
        || place.kind == PlaceKind::installed)
    {
        w.u32(place.grid);
        w.i32(place.cell.x);
        w.i32(place.cell.y);
        w.i8(place.cell.z);
    }
    else if (place.kind != PlaceKind::nowhere)
    {
        w.u64(place.holder);
    }
    w.u16(static_cast<std::uint16_t>(hp));
    w.u16(static_cast<std::uint16_t>(pdc));
    w.u8(static_cast<std::uint8_t>(injuries.size()));
    for (const auto &[part, k] : injuries)
    {
        w.u8(part);
        w.u8(static_cast<std::uint8_t>(k));
    }
    w.u8(static_cast<std::uint8_t>(carried.size()));
    for (const auto &[k, n] : carried)
    {
        w.u32(k);
        w.u32(n);
    }
    w.u8(
        static_cast<std::uint8_t>(
            (has_mind ? 0x80 : 0)
            | (static_cast<unsigned>(tier) << 4)
            | static_cast<unsigned>(domain)));
    return w.take();
}

std::optional<Summary>
Summary::from(std::span<const std::byte> b)
{
    ByteReader r(b);
    Summary s;
    s.id = r.u64();
    s.templ = r.u32();
    const std::uint8_t k = r.u8();
    s.kind = static_cast<EntityKind>(k & 0x7f);
    s.is_vehicle = (k & 0x80) != 0;
    s.place.kind = static_cast<PlaceKind>(r.u8());
    if (s.place.kind == PlaceKind::grid
        || s.place.kind == PlaceKind::installed)
    {
        s.place.grid = r.u32();
        s.place.cell.x = r.i32();
        s.place.cell.y = r.i32();
        s.place.cell.z = r.i8();
    }
    else if (s.place.kind != PlaceKind::nowhere)
    {
        s.place.holder = r.u64();
    }
    s.hp = r.u16();
    s.pdc = r.u16();
    const std::uint8_t ni = r.u8();
    for (std::uint8_t i = 0; i < ni; ++i)
    {
        const std::uint8_t part = r.u8();
        s.injuries.emplace_back(
            part,
            static_cast<Injury>(r.u8()));
    }
    const std::uint8_t nc = r.u8();
    for (std::uint8_t i = 0; i < nc; ++i)
    {
        const std::uint32_t kind = r.u32();
        s.carried.emplace_back(kind, r.u32());
    }
    const std::uint8_t m = r.u8();
    s.has_mind = (m & 0x80) != 0;
    s.tier = static_cast<Tier>((m >> 4) & 7);
    s.domain = static_cast<Domain>(m & 15);
    if (!r.ok())
    {
        return std::nullopt;
    }
    return s;
}

std::vector<std::byte>
Store::write() const
{
    ByteWriter w;
    w.u32(store_magic);
    w.u16(store_version);
    w.u64(next_id_);
    // Holders before what they hold: by world id, which
    // is also creation order. A holder made after its
    // contents is handled by places read after all
    // entities exist.
    std::vector<Handle> hs = all();
    std::ranges::sort(
        hs,
        {},
        [&](Handle h) { return ids_[h.slot].id; });
    w.u32(static_cast<std::uint32_t>(hs.size()));
    for (const Handle h : hs)
    {
        const Identity &i = ids_[h.slot];
        w.u64(i.id);
        w.u8(static_cast<std::uint8_t>(i.kind));
        w.u32(i.templ);
        w.u8(i.is_vehicle ? 1 : 0);
        w.u8(static_cast<std::uint8_t>(i.detail));
        put_place(w, places_[h.slot]);
        if (const Footprint *f = get<Footprint>(h))
        {
            w.u8(static_cast<std::uint8_t>(Tag::footprint));
            w.u8(static_cast<std::uint8_t>(f->size));
            w.u8(f->side);
            w.u8(f->height);
            w.u8(f->blocks ? 1 : 0);
        }
        if (const Item *x = get<Item>(h))
        {
            w.u8(static_cast<std::uint8_t>(Tag::item));
            w.u32(x->kind);
            w.u32(x->count);
            w.u32(x->charges);
            w.u32(x->ammo);
            w.u8(x->grade);
            if (x->second != 255)
            {
                w.u8(static_cast<std::uint8_t>(Tag::grip));
                w.u8(x->second);
            }
        }
        if (const PocketRules *x = get<PocketRules>(h))
        {
            w.u8(static_cast<std::uint8_t>(Tag::pocket_rules));
            w.u8(static_cast<std::uint8_t>(x->pockets.size()));
            for (const PocketRule &p : x->pockets)
            {
                w.i32(p.priority);
                w.u8(p.manual ? 1 : 0);
                for (const auto *list : {&p.allow, &p.block})
                {
                    w.u8(static_cast<std::uint8_t>(list->size()));
                    for (const std::string &e : *list)
                    {
                        w.text(e);
                    }
                }
            }
        }
        if (const Hands *x = get<Hands>(h))
        {
            w.u8(static_cast<std::uint8_t>(Tag::hands));
            w.i8(x->primary);
            w.u8(x->ambidextrous ? 1 : 0);
            w.u8(static_cast<std::uint8_t>(x->loadouts.size()));
            for (const Loadout &l : x->loadouts)
            {
                w.text(l.name);
                w.u8(static_cast<std::uint8_t>(l.hands.size()));
                for (const LoadoutHand &e : l.hands)
                {
                    w.u64(e.item);
                    w.u8(e.hand);
                    w.u8(e.both ? 1 : 0);
                }
                w.u8(static_cast<std::uint8_t>(l.put_away.size()));
                for (const LoadoutHome &e : l.put_away)
                {
                    w.u64(e.item);
                    w.u64(e.holder);
                    w.u8(e.pocket);
                }
            }
        }
        if (const Resist *x = get<Resist>(h))
        {
            w.u8(static_cast<std::uint8_t>(Tag::resist));
            put_resistance(w, x->extra);
            put_pool(w, x->sdc);
            w.u8(
                static_cast<std::uint8_t>(
                    (x->sensitive ? 1 : 0)
                    | (x->broken ? 2 : 0)));
        }
        if (const Body *x = get<Body>(h))
        {
            w.u8(static_cast<std::uint8_t>(Tag::body));
            w.u32(x->plan);
            w.u8(
                static_cast<std::uint8_t>(x->state.size()));
            for (const std::uint8_t s : x->state)
            {
                w.u8(s);
            }
            w.u16(
                static_cast<std::uint16_t>(
                    x->marks.size()));
            for (const Mark &m : x->marks)
            {
                w.u8(m.part);
                w.u8(static_cast<std::uint8_t>(m.kind));
                w.u8(
                    static_cast<std::uint8_t>(
                        (m.wound ? 1 : 0)
                        | (m.treated ? 2 : 0)));
                w.i64(m.at);
            }
        }
        if (const Pools *x = get<Pools>(h))
        {
            w.u8(static_cast<std::uint8_t>(Tag::pools));
            for (const Pool *p :
                 {&x->hp,
                  &x->pdc,
                  &x->focus,
                  &x->stamina,
                  &x->energy})
            {
                put_pool(w, *p);
            }
            w.i32(x->stamina_meter.count);
            w.u8(x->stamina_meter.was_exhausted ? 1 : 0);
            w.i32(x->focus_meter.count);
            w.u8(x->focus_meter.was_exhausted ? 1 : 0);
            w.i32(x->stamina_rest);
            w.i32(x->focus_rest);
            w.u8(x->bleed_injury ? 1 : 0);
        }
        if (const Sheet *x = get<Sheet>(h))
        {
            w.u8(static_cast<std::uint8_t>(Tag::sheet));
            w.u32(x->species);
            put_attrs(w, x->potential);
            put_attrs(w, x->current);
            const auto e = x->skills.entries();
            w.u16(static_cast<std::uint16_t>(e.size()));
            for (const SkillEntry &s : e)
            {
                w.u16(s.skill);
                w.u8(s.specialization);
                w.u8(s.theory);
                w.u32(s.practice_xp);
                w.u32(s.last_used);
                w.u8(s.peak);
            }
            w.u32(x->proficiencies);
            w.i64(x->age_days);
        }
        if (const Conditions *x = get<Conditions>(h))
        {
            w.u8(
                static_cast<std::uint8_t>(Tag::conditions));
            w.u16(
                static_cast<std::uint16_t>(x->list.size()));
            for (const ConditionAt &c : x->list)
            {
                w.u8(static_cast<std::uint8_t>(c.kind));
                w.u16(c.stacks);
                w.i32(c.turns);
            }
        }
        if (const ActorState *x = get<ActorState>(h))
        {
            w.u8(static_cast<std::uint8_t>(Tag::actor));
            w.i32(x->points);
            w.i32(x->budget);
            w.u8(static_cast<std::uint8_t>(x->stance));
            w.u8(static_cast<std::uint8_t>(x->controller));
            w.i32(x->recoil);
            w.i32(x->aim);
            w.u64(x->aim_at);
            w.i32(x->reaction_term);
            w.u8(
                static_cast<std::uint8_t>(
                    (x->moved_this_turn ? 1 : 0)
                    | (x->running ? 2 : 0)
                    | (x->diagonal_used ? 4 : 0)));
            w.u8(x->activity ? 1 : 0);
            if (x->activity)
            {
                w.u8(
                    static_cast<std::uint8_t>(
                        x->activity->verb));
                w.u64(x->activity->target);
                w.u8(x->activity->part);
                w.i32(x->activity->remaining);
            }
            w.u64(x->leader);
            w.u16(x->faction);
            if (x->activity && !x->activity->plan.empty())
            {
                w.u8(static_cast<std::uint8_t>(Tag::plan));
                w.u8(x->activity->done);
                w.u8(static_cast<std::uint8_t>(
                    x->activity->plan.size()));
                for (const PlanStep &p : x->activity->plan)
                {
                    w.u8(static_cast<std::uint8_t>(p.verb));
                    w.u64(p.item);
                    put_place(w, p.to);
                    w.u8(p.second);
                    w.i32(p.cost);
                }
            }
        }
        if (const SimpleMind *x = get<SimpleMind>(h))
        {
            w.u8(
                static_cast<std::uint8_t>(
                    Tag::simple_mind));
            w.u8(static_cast<std::uint8_t>(x->behaviour));
            w.i32(x->home.x);
            w.i32(x->home.y);
            w.i8(x->home.z);
            w.i32(x->radius);
            w.u32(x->prey);
            w.i32(x->flee_below);
            w.u64(x->target);
            w.u64(x->fleeing);
        }
        if (const Mind *x = get<Mind>(h))
        {
            // Saved: traits, state, goals, tier, post. Not
            // saved: what it saw (rebuilt as it looks), its
            // habit and its traces (RAM only, behaviour.md
            // section 6).
            w.u8(static_cast<std::uint8_t>(Tag::mind));
            w.u16(
                static_cast<std::uint16_t>(
                    x->traits.size()));
            for (const std::int16_t t : x->traits)
            {
                w.u16(static_cast<std::uint16_t>(t));
            }
            w.i32(x->fear);
            w.i32(x->anger);
            w.u8(
                static_cast<std::uint8_t>(x->goals.size()));
            for (const Goal &g : x->goals)
            {
                w.u8(static_cast<std::uint8_t>(g.verb));
                w.u64(g.target);
                w.i32(g.place.x);
                w.i32(g.place.y);
                w.i8(g.place.z);
            }
            w.u8(static_cast<std::uint8_t>(x->tier));
            w.u8(static_cast<std::uint8_t>(x->domain));
            w.i32(x->post.x);
            w.i32(x->post.y);
            w.i8(x->post.z);
            w.i32(x->focus_steps);
        }
        if (const Vehicle *x = get<Vehicle>(h))
        {
            w.u8(static_cast<std::uint8_t>(Tag::vehicle));
            w.u32(x->grid);
            w.i32(x->velocity);
            w.i32(x->throttle);
            w.i32(x->steer);
            for (const std::int64_t o : x->offset_mm)
            {
                w.i64(o);
            }
            w.u64(x->driver);
        }
        w.u8(static_cast<std::uint8_t>(Tag::end));
    }
    return w.take();
}

std::expected<Store, std::string>
Store::read(std::span<const std::byte> bytes)
{
    ByteReader r(bytes);
    if (r.u32() != store_magic)
    {
        return std::unexpected("not an entity store");
    }
    const std::uint16_t version = r.u16();
    if (version < 1 || version > store_version)
    {
        return std::unexpected(
            std::format(
                "entity store version {} (this engine "
                "reads {})",
                version,
                store_version));
    }
    Store s;
    const WorldId next = r.u64();
    const std::uint32_t n = r.u32();
    std::vector<std::pair<Handle, Location>> places;
    for (std::uint32_t k = 0; k < n && r.ok(); ++k)
    {
        const WorldId id = r.u64();
        const auto kind = static_cast<EntityKind>(r.u8());
        const std::uint32_t templ = r.u32();
        const Handle h = s.create(kind, templ, id);
        Identity &i = s.identity(h);
        i.is_vehicle = r.u8() != 0;
        i.detail = static_cast<Detail>(r.u8());
        places.emplace_back(h, get_place(r));
        for (;;)
        {
            const auto tag = static_cast<Tag>(r.u8());
            if (tag == Tag::end || !r.ok())
            {
                break;
            }
            switch (tag)
            {
                case Tag::footprint:
                {
                    Footprint f;
                    f.size = static_cast<SizeClass>(r.u8());
                    f.side = r.u8();
                    f.height = r.u8();
                    f.blocks = r.u8() != 0;
                    s.table<Footprint>().put(h.slot, f);
                    break;
                }
                case Tag::item:
                {
                    Item x;
                    x.kind = r.u32();
                    x.count = r.u32();
                    x.charges = r.u32();
                    x.ammo = r.u32();
                    x.grade = r.u8();
                    s.add(h, x);
                    break;
                }
                case Tag::grip:
                {
                    const std::uint8_t second = r.u8();
                    if (Item *x = s.get<Item>(h))
                    {
                        x->second = second;
                    }
                    break;
                }
                case Tag::pocket_rules:
                {
                    PocketRules x;
                    x.pockets.resize(r.u8());
                    for (PocketRule &p : x.pockets)
                    {
                        p.priority = r.i32();
                        p.manual = r.u8() != 0;
                        for (auto *list : {&p.allow, &p.block})
                        {
                            const std::uint8_t m = r.u8();
                            for (std::uint8_t e = 0; e < m && r.ok(); ++e)
                            {
                                list->push_back(r.text());
                            }
                        }
                    }
                    s.add(h, std::move(x));
                    break;
                }
                case Tag::hands:
                {
                    Hands x;
                    x.primary = r.i8();
                    x.ambidextrous = r.u8() != 0;
                    x.loadouts.resize(r.u8());
                    for (Loadout &l : x.loadouts)
                    {
                        l.name = r.text();
                        l.hands.resize(r.u8());
                        for (LoadoutHand &e : l.hands)
                        {
                            e.item = r.u64();
                            e.hand = r.u8();
                            e.both = r.u8() != 0;
                        }
                        l.put_away.resize(r.u8());
                        for (LoadoutHome &e : l.put_away)
                        {
                            e.item = r.u64();
                            e.holder = r.u64();
                            e.pocket = r.u8();
                        }
                    }
                    s.add(h, std::move(x));
                    break;
                }
                case Tag::plan:
                {
                    ActorState *x = s.get<ActorState>(h);
                    const std::uint8_t done = r.u8();
                    const std::uint8_t m = r.u8();
                    std::vector<PlanStep> plan(m);
                    for (PlanStep &p : plan)
                    {
                        p.verb = static_cast<Verb>(r.u8());
                        p.item = r.u64();
                        p.to = get_place(r);
                        p.second = r.u8();
                        p.cost = r.i32();
                    }
                    if (x != nullptr && x->activity)
                    {
                        x->activity->done = done;
                        x->activity->plan = std::move(plan);
                    }
                    break;
                }
                case Tag::resist:
                {
                    Resist x;
                    x.extra = get_resistance(r);
                    x.sdc = get_pool(r);
                    const std::uint8_t f = r.u8();
                    x.sensitive = (f & 1) != 0;
                    x.broken = (f & 2) != 0;
                    s.add(h, x);
                    break;
                }
                case Tag::body:
                {
                    Body x;
                    x.plan = r.u32();
                    x.state.resize(r.u8());
                    for (std::uint8_t &b : x.state)
                    {
                        b = r.u8();
                    }
                    const std::uint16_t m = r.u16();
                    for (std::uint16_t j = 0;
                         j < m && r.ok();
                         ++j)
                    {
                        Mark mk;
                        mk.part = r.u8();
                        mk.kind
                            = static_cast<Injury>(r.u8());
                        const std::uint8_t f = r.u8();
                        mk.wound = (f & 1) != 0;
                        mk.treated = (f & 2) != 0;
                        mk.at = r.i64();
                        x.marks.push_back(mk);
                    }
                    s.add(h, std::move(x));
                    break;
                }
                case Tag::pools:
                {
                    Pools x;
                    for (Pool *p :
                         {&x.hp,
                          &x.pdc,
                          &x.focus,
                          &x.stamina,
                          &x.energy})
                    {
                        *p = get_pool(r);
                    }
                    x.stamina_meter.count = r.i32();
                    x.stamina_meter.was_exhausted
                        = r.u8() != 0;
                    x.focus_meter.count = r.i32();
                    x.focus_meter.was_exhausted
                        = r.u8() != 0;
                    x.stamina_rest = r.i32();
                    x.focus_rest = r.i32();
                    x.bleed_injury = r.u8() != 0;
                    s.add(h, x);
                    break;
                }
                case Tag::sheet:
                {
                    Sheet x;
                    x.species = r.u32();
                    x.potential = get_attrs(r);
                    x.current = get_attrs(r);
                    const std::uint16_t m = r.u16();
                    std::vector<SkillEntry> e;
                    for (std::uint16_t j = 0;
                         j < m && r.ok();
                         ++j)
                    {
                        SkillEntry se;
                        se.skill = r.u16();
                        se.specialization = r.u8();
                        se.theory = r.u8();
                        se.practice_xp = r.u32();
                        se.last_used = r.u32();
                        se.peak = r.u8();
                        e.push_back(se);
                    }
                    x.skills.restore(std::move(e));
                    x.proficiencies = r.u32();
                    x.age_days = r.i64();
                    s.add(h, std::move(x));
                    break;
                }
                case Tag::conditions:
                {
                    Conditions x;
                    const std::uint16_t m = r.u16();
                    for (std::uint16_t j = 0;
                         j < m && r.ok();
                         ++j)
                    {
                        ConditionAt c;
                        c.kind = static_cast<Condition>(
                            r.u8());
                        c.stacks = r.u16();
                        c.turns = r.i32();
                        x.list.push_back(c);
                    }
                    s.add(h, std::move(x));
                    break;
                }
                case Tag::actor:
                {
                    ActorState x;
                    x.points = r.i32();
                    x.budget = r.i32();
                    x.stance
                        = static_cast<Reaction>(r.u8());
                    x.controller
                        = static_cast<Controller>(r.u8());
                    x.recoil = r.i32();
                    x.aim = r.i32();
                    x.aim_at = r.u64();
                    x.reaction_term = r.i32();
                    const std::uint8_t f = r.u8();
                    x.moved_this_turn = (f & 1) != 0;
                    x.running = (f & 2) != 0;
                    x.diagonal_used = (f & 4) != 0;
                    if (r.u8() != 0)
                    {
                        Activity a;
                        a.verb = static_cast<Verb>(r.u8());
                        a.target = r.u64();
                        a.part = r.u8();
                        a.remaining = r.i32();
                        x.activity = a;
                    }
                    x.leader = r.u64();
                    x.faction = r.u16();
                    s.add(h, x);
                    break;
                }
                case Tag::simple_mind:
                {
                    SimpleMind x;
                    x.behaviour
                        = static_cast<Behaviour>(r.u8());
                    x.home.x = r.i32();
                    x.home.y = r.i32();
                    x.home.z = r.i8();
                    x.radius = r.i32();
                    x.prey = r.u32();
                    x.flee_below = r.i32();
                    x.target = r.u64();
                    x.fleeing = r.u64();
                    s.add(h, x);
                    break;
                }
                case Tag::mind:
                {
                    Mind x;
                    const std::uint16_t m = r.u16();
                    for (std::uint16_t j = 0;
                         j < m && r.ok();
                         ++j)
                    {
                        x.traits.push_back(
                            static_cast<std::int16_t>(
                                r.u16()));
                    }
                    x.fear = r.i32();
                    x.anger = r.i32();
                    const std::uint8_t g = r.u8();
                    for (std::uint8_t j = 0;
                         j < g && r.ok();
                         ++j)
                    {
                        Goal goal;
                        goal.verb
                            = static_cast<Verb>(r.u8());
                        goal.target = r.u64();
                        goal.place.x = r.i32();
                        goal.place.y = r.i32();
                        goal.place.z = r.i8();
                        x.goals.push_back(goal);
                    }
                    x.tier = static_cast<Tier>(r.u8());
                    x.domain = static_cast<Domain>(r.u8());
                    x.post.x = r.i32();
                    x.post.y = r.i32();
                    x.post.z = r.i8();
                    x.focus_steps = r.i32();
                    s.add(h, std::move(x));
                    break;
                }
                case Tag::vehicle:
                {
                    Vehicle x;
                    x.grid = r.u32();
                    x.velocity = r.i32();
                    x.throttle = r.i32();
                    x.steer = r.i32();
                    for (std::int64_t &o : x.offset_mm)
                    {
                        o = r.i64();
                    }
                    x.driver = r.u64();
                    s.add(h, x);
                    break;
                }
                default:
                    return std::unexpected(
                        std::format(
                            "entity {}: an unknown "
                            "component tag {}",
                            id,
                            static_cast<int>(tag)));
            }
        }
    }
    if (!r.ok())
    {
        return std::unexpected(
            "the entity store is cut short");
    }
    // Places last, once every holder exists, in world id
    // order, so a holder's list comes back in the same
    // order.
    for (const auto &[h, p] : places)
    {
        if (s.move(h, p) != MoveError::none)
        {
            return std::unexpected(
                std::format(
                    "entity {}: its place names a holder "
                    "that isn't there",
                    s.id(h)));
        }
    }
    s.next_id_ = std::max(s.next_id_, next);
    return s;
}

EntityBytes
Store::bytes_of(Handle h) const
{
    EntityBytes b;
    b.components = sizeof(Identity) + sizeof(Location) + 8;
    if (get<Footprint>(h))
    {
        b.components += sizeof(Footprint);
    }
    if (get<Item>(h))
    {
        b.components += sizeof(Item);
    }
    if (get<Resist>(h))
    {
        b.components += sizeof(Resist);
    }
    if (const Body *x = get<Body>(h))
    {
        b.components += sizeof(Body);
        b.heap += x->state.capacity()
                  + x->marks.capacity() * sizeof(Mark);
    }
    if (get<Pools>(h))
    {
        b.components += sizeof(Pools);
    }
    if (const Sheet *x = get<Sheet>(h))
    {
        b.components += sizeof(Sheet);
        b.heap += x->skills.entries().size()
                  * sizeof(SkillEntry);
    }
    if (const Conditions *x = get<Conditions>(h))
    {
        b.components += sizeof(Conditions);
        b.heap += x->list.capacity() * sizeof(ConditionAt);
    }
    if (get<ActorState>(h))
    {
        b.components += sizeof(ActorState);
    }
    if (get<SimpleMind>(h))
    {
        b.components += sizeof(SimpleMind);
    }
    if (const Mind *x = get<Mind>(h))
    {
        b.components += sizeof(Mind);
        b.heap += x->traits.capacity() * 2
                  + x->goals.capacity() * sizeof(Goal)
                  + x->seen.capacity() * sizeof(Seen);
        for (const Trace &t : x->traces)
        {
            b.heap
                += sizeof(Trace)
                   + t.lines.capacity() * sizeof(TraceLine);
            for (const TraceLine &l : t.lines)
            {
                b.heap += l.parts.capacity()
                          * sizeof(l.parts[0]);
            }
        }
    }
    if (get<Vehicle>(h))
    {
        b.components += sizeof(Vehicle);
    }
    return b;
}

std::size_t
Store::bytes() const noexcept
{
    std::size_t n = gens_.capacity() * 4
                    + ids_.capacity() * sizeof(Identity)
                    + places_.capacity() * sizeof(Location)
                    + free_.capacity() * 4;
    std::apply(
        [&](const auto &...t) { ((n += t.bytes()), ...); },
        tables_);
    return n;
}

} // namespace sqgame
