// sqgame.game: the state Sprint 3's systems share, and the
// small queries they all ask.
//
// A Game holds the map it plays on, the entity store,
// the catalog, the random stream, the clock and a log of
// what happened (every act, hit and point of damage), so
// headless tests can check a fight turn by turn. The
// systems (sqgame.combat, sqgame.vessels, sqgame.verbs,
// sqgame.minds, sqgame.play) work on it.

export module sqgame.game;

import std;
import sqgame.catalog;
import sqgame.chance;
import sqgame.coords;
import sqgame.entities;
import sqgame.kinds;
import sqgame.lists;
import sqgame.map;
import sqgame.records;
import sqgame.rules;
import sqgame.units;

export namespace sqgame
{

/// What the log records.
enum class EventKind : std::uint8_t
{
    act,
    refused,
    attack,
    reaction,
    hit,
    miss,
    damage,
    injury,
    wound,
    bleed,
    death,
    incapacitated,
    fled,
    crash,
    skid,
    turned,
    breach,
    vent,
    crossed,
    pulled,
    decided,
};

template <>
struct Names<EventKind>
{
    static constexpr std::array<std::string_view, 21> all{
        "act",    "refused", "attack",  "reaction",
        "hit",    "miss",    "damage",  "injury",
        "wound",  "bleed",   "death",   "incapacitated",
        "fled",   "crash",   "skid",    "turned",
        "breach", "vent",    "crossed", "pulled",
        "decided"};
};

/// Which pool damage came off.
enum class PoolHit : std::uint8_t
{
    none,
    hp,
    pdc,
    sdc,
    cell,
};

/// One line of the log.
struct Event
{
    std::int64_t turn = 0;
    EventKind kind = EventKind::act;
    WorldId who = 0;
    WorldId whom = 0;
    /// a verb, a damage type, an injury kind: the event's
    /// own number
    std::int32_t what = 0;
    std::int32_t amount = 0;
    PoolHit pool = PoolHit::none;
    std::int32_t part = -1;
    std::string note;
};

/// The air of one compartment of a vessel (vehicles.md,
/// section 8).
struct Compartment
{
    std::vector<TileAbs> cells;
    std::int64_t air_ml = 0;
    std::int64_t volume_ml = 0;
    /// per-mille of standard pressure
    std::int32_t pressure = 1000;
    /// its cells that open to vacuum
    std::vector<TileAbs> breaches;
};

/// A vessel grid's own state beside its cells.
struct VesselState
{
    /// the vehicle object (0: a station with no motion)
    WorldId vehicle = 0;
    /// the vehicle record it was built from
    std::uint32_t type = 0;
    std::vector<Compartment> compartments;
    /// recompute compartments before the next use
    bool dirty = true;
};

/// The game being played.
class Game
{
public:
    Game(
        const Catalog &catalog,
        Map &map,
        std::uint64_t seed = 1);

    const Catalog &catalog;
    Map &map;
    TileTypes types;
    Store store;
    Random rng;
    Tuning tuning;
    std::int64_t turn = 0;
    /// The newest events. A play session runs for hours, so
    /// the oldest are dropped at the end of a turn once there
    /// are twice log_keep (trim_log); readers keep their
    /// place as a count from the first event ever noted
    /// (log_end), not an index into this.
    std::vector<Event> log;
    /// Events dropped from the front of `log`.
    std::uint64_t log_dropped = 0;
    static constexpr std::size_t log_keep = 16384;

    /// How many events were ever noted: where a reader's
    /// place goes when it has read them all.
    [[nodiscard]] std::uint64_t
    log_end() const noexcept
    {
        return log_dropped + log.size();
    }

    /// Where a reader at `place` starts: at the oldest kept
    /// event when the ones it had not read were dropped.
    [[nodiscard]] std::uint64_t
    log_from(std::uint64_t place) const noexcept
    {
        return std::max(place, log_dropped);
    }

    /// The event at `place` (log_from(place) <= place <
    /// log_end()).
    [[nodiscard]] const Event &
    log_at(std::uint64_t place) const noexcept
    {
        return log[static_cast<std::size_t>(place - log_dropped)];
    }

    /// Keep the newest `keep` events once the log holds
    /// twice as many (so the copy is rare).
    void
    trim_log(std::size_t keep = log_keep);
    /// Keep each agent's last 8 decision traces
    /// (behaviour.md, section 6). On for tests and the
    /// agent inspector; a crowd's traces cost far more than
    /// its minds, so play can turn them off (ours).
    bool tracing = true;
    /// A debug command's: this being takes no damage (0:
    /// none; the debug build's `god`).
    WorldId god = 0;
    /// A debug command's: this being walks through walls
    /// and closed doors (0: none; `walk_through`, test
    /// play's power, test-play.md section 6).
    WorldId walk_through = 0;
    /// SDC left of damaged cells: grid, cell (the grid with
    /// its top bit set: the cell's furniture)
    std::
        map<std::pair<std::uint32_t, TileAbs>, std::int32_t>
            cell_sdc;
    /// vessel grids' state, by grid number
    std::map<std::uint32_t, VesselState> vessels;
    /// the local space grid (0: none) and the vessel it
    /// was made around
    std::uint32_t local_space = 0;
    /// the space offset local space's origin stands for
    std::array<std::int64_t, 3> local_origin_mm{};

    /// Add to the log.
    void
    note(Event e);

    /// The day, for skills' last use and rust.
    [[nodiscard]] std::uint32_t
    day() const noexcept
    {
        return static_cast<std::uint32_t>(turn / 86400);
    }

    // -- beings and things --------------------------------

    /// A creature (or an agent, with `agent`) of
    /// `species` on a grid.
    Handle
    spawn(
        std::uint32_t species,
        Location where,
        std::uint16_t faction,
        bool agent = false);

    /// Swap a creature's simple mind for a full mind
    /// (entity-model.md, section 3).
    void
    raise(Handle h);

    /// A stack of an item.
    Handle
    spawn_item(
        std::uint32_t item,
        Location where,
        std::uint32_t count = 1);

    /// Its species, or null.
    [[nodiscard]] const Species *
    species_of(Handle h) const;

    [[nodiscard]] const BodyPlan *
    plan_of(Handle h) const;

    [[nodiscard]] const ItemType *
    item_of(Handle h) const;

    /// Its values from its current sheet.
    [[nodiscard]] Derived
    derived(Handle h) const;

    /// Its action points per turn, after conditions
    /// (attributes.md, section 6).
    [[nodiscard]] std::int32_t
    budget(Handle h) const;

    /// Alive and able to act: it has a sheet and isn't
    /// incapacitated.
    [[nodiscard]] bool
    can_act(Handle h) const;

    [[nodiscard]] bool
    is_living(Handle h) const;

    /// Of different factions, both living.
    [[nodiscard]] bool
    hostile(Handle a, Handle b) const;

    /// Death: the being becomes an object, a corpse, and
    /// keeps its world id, body and things.
    void
    kill(Handle h, WorldId by);

    /// Its weapon in hand (none: unarmed): what its
    /// primary hand holds, else what any hand holds.
    [[nodiscard]] Handle
    wielded(Handle h) const;

    /// Its hands (items.md version 2, section 6): the
    /// body plan's parts that manipulate, not severed or
    /// broken, by part index.
    [[nodiscard]] std::vector<std::int32_t>
    hand_parts(Handle h) const;

    /// Its primary hand's part (-1: none).
    [[nodiscard]] std::int32_t
    primary_hand(Handle h) const;

    /// Both hands work as the primary.
    [[nodiscard]] bool
    ambidextrous(Handle h) const;

    /// What hand `part` holds (in one hand or two).
    [[nodiscard]] Handle
    in_hand(Handle h, std::int32_t part) const;

    /// Grams it carries, worn and wielded included.
    [[nodiscard]] std::int64_t
    carried_g(Handle h) const;

    /// Mass of a stack and everything inside it.
    [[nodiscard]] std::int64_t
    mass_g(Handle item) const;

    /// Volume a stack takes: a soft pocket adds its
    /// contents', a rigid one doesn't.
    [[nodiscard]] std::int64_t
    volume_ml(Handle item) const;

    // -- the map ------------------------------------------

    [[nodiscard]] Cell
    cell(std::uint32_t grid, TileAbs t) const;

    [[nodiscard]] const TileResist &
    terrain_of(Cell c) const
    {
        return catalog.terrain(c.terrain);
    }

    [[nodiscard]] bool
    has_flag(Cell c, std::string_view flag) const;

    /// Moves to cross a cell: 0 can't be crossed.
    [[nodiscard]] std::int32_t
    move_cost(std::uint32_t grid, TileAbs t) const;

    /// A cell's sight is not blocked.
    [[nodiscard]] bool
    see_through(std::uint32_t grid, TileAbs t) const;

    /// Every cell from a to b blocks no sight (the ends
    /// excluded).
    [[nodiscard]] bool
    line_of_sight(std::uint32_t grid, TileAbs a, TileAbs b)
        const;

    /// The tiles on the line from a to b, b included, a
    /// not (Bresenham, on one level).
    [[nodiscard]] static std::vector<TileAbs>
    line(TileAbs a, TileAbs b);

    /// Steps between two cells (Chebyshev).
    [[nodiscard]] static std::int32_t
    steps(TileAbs a, TileAbs b) noexcept;

    /// Steps between two beings' nearest cells.
    [[nodiscard]] std::int32_t
    distance(Handle a, Handle b) const;

    /// What a being perceives of another (resolution.md,
    /// section 7).
    enum class Awareness : std::uint8_t
    {
        unaware,
        around,
        knows_where,
        sees,
    };

    [[nodiscard]] Awareness
    awareness(Handle who, Handle of) const;

    /// Its sight and hearing ranges now.
    [[nodiscard]] std::pair<std::int32_t, std::int32_t>
    senses(Handle h) const;

    /// Who answers a reaction when a controller should
    /// (the HUD for the player, a test): given the
    /// defender, the attacker and whether the attack is
    /// ranged; nothing lets the stance answer
    /// (resolution.md, section 6).
    std::function<
        std::optional<Reaction>(Handle, Handle, bool)>
        ask_reaction;

    /// Spend Stamina (or Focus) and count a depletion
    /// toward fatigue (attributes.md, section 5).
    void
    spend_pool(Handle h, bool focus, std::int32_t n);

    /// The tolerance of its Stamina (or Focus) meter.
    [[nodiscard]] std::int32_t
    pool_tolerance(Handle h, bool focus) const;

    /// Set a cell, keeping its flags from its records.
    void
    set_cell(
        std::uint32_t grid,
        TileAbs t,
        std::uint32_t terrain,
        std::uint32_t furniture = 0);
};

} // namespace sqgame

namespace sqgame
{

Game::Game(const Catalog &c, Map &m, std::uint64_t seed)
    : catalog(c)
    , map(m)
    , types(TileTypes::of(c.content()))
    , rng(seed)
{
}

void
Game::note(Event e)
{
    e.turn = turn;
    log.push_back(std::move(e));
}

void
Game::trim_log(std::size_t keep)
{
    if (log.size() < keep * 2)
    {
        return;
    }
    const std::size_t drop = log.size() - keep;
    log.erase(log.begin(), log.begin() + static_cast<std::ptrdiff_t>(drop));
    log_dropped += drop;
}

const Species *
Game::species_of(Handle h) const
{
    const Sheet *s = store.get<Sheet>(h);
    if (s == nullptr || s->species == 0)
    {
        return nullptr;
    }
    return &catalog.species(s->species);
}

const BodyPlan *
Game::plan_of(Handle h) const
{
    const Body *b = store.get<Body>(h);
    if (b == nullptr || b->plan == 0)
    {
        return nullptr;
    }
    return &catalog.plan(b->plan);
}

const ItemType *
Game::item_of(Handle h) const
{
    const Item *i = store.get<Item>(h);
    if (i == nullptr || i->kind == 0)
    {
        return nullptr;
    }
    return &catalog.item(i->kind);
}

Derived
Game::derived(Handle h) const
{
    const Sheet *s = store.get<Sheet>(h);
    if (s == nullptr)
    {
        return {};
    }
    const Species *sp = species_of(h);
    return sqgame::derive(
        s->current,
        sp ? sp->bases : Bases{},
        tuning);
}

std::int32_t
Game::budget(Handle h) const
{
    const Derived d = derived(h);
    std::int32_t ap = d.ap;
    if (const Conditions *c = store.get<Conditions>(h))
    {
        ap -= 5 * c->stacks(Condition::injured);
        ap -= c->stacks(Condition::pain);
        ap -= 10
              * std::min(1, c->stacks(Condition::fatigued));
        ap -= 10
              * std::min(
                  1,
                  c->stacks(Condition::mental_fog));
        ap -= 30
              * std::min(
                  1,
                  c->stacks(Condition::exhausted));
    }
    if (const Sheet *s = store.get<Sheet>(h);
        s && s->current.zero(Attr::speed))
    {
        return 0;
    }
    return std::max(ap, std::min(d.ap, tuning.ap_floor));
}

bool
Game::is_living(Handle h) const
{
    return store.alive(h) && store.get<Pools>(h) != nullptr
           && store.identity(h).kind != EntityKind::object;
}

bool
Game::can_act(Handle h) const
{
    if (!is_living(h))
    {
        return false;
    }
    const Sheet *s = store.get<Sheet>(h);
    if (s && incapacity(s->current).helpless())
    {
        return false;
    }
    const Conditions *c = store.get<Conditions>(h);
    return c == nullptr
           || c->stacks(Condition::incapacitated) == 0;
}

bool
Game::hostile(Handle a, Handle b) const
{
    const ActorState *x = store.get<ActorState>(a);
    const ActorState *y = store.get<ActorState>(b);
    return x && y && is_living(a) && is_living(b)
           && x->faction != y->faction;
}

Handle
Game::spawn(
    std::uint32_t species,
    Location where,
    std::uint16_t faction,
    bool agent)
{
    const Species &sp = catalog.species(species);
    const Handle h = store.create(
        agent ? EntityKind::agent : EntityKind::creature,
        species);
    Footprint f;
    f.size = sp.size;
    f.side = static_cast<std::uint8_t>(sp.side);
    f.height = static_cast<std::uint8_t>(sp.height);
    f.blocks = sp.size != SizeClass::tiny;
    store.add(h, f);
    Sheet sheet;
    sheet.species = species;
    sheet.potential = sp.attributes;
    sheet.current = sp.attributes;
    if (!sp.stages.empty())
    {
        // Grown: the adult stage, or the last below it.
        sheet.age_days = sp.stages.size() > 2
                             ? sp.stages[2].start_days
                             : sp.stages.back().start_days;
    }
    store.add(h, std::move(sheet));
    const Derived d = derived(h);
    Pools p;
    p.hp = Pool{d.hp_max, d.hp_max};
    p.pdc = Pool{d.pdc_max, d.pdc_max};
    p.focus = Pool{d.focus_max, d.focus_max};
    p.stamina = Pool{d.stamina_max, d.stamina_max};
    store.add(h, p);
    Body body;
    body.plan = sp.plan;
    body.state.assign(
        catalog.plan(sp.plan).parts.size(),
        0);
    store.add(h, std::move(body));
    Resist r;
    r.extra = sp.natural;
    store.add(h, r);
    store.add(h, Conditions{});
    Hands hands;
    hands.ambidextrous = sp.ambidextrous;
    store.add(h, std::move(hands));
    ActorState a;
    a.budget = d.ap;
    a.points = 0;
    a.faction = faction;
    a.controller
        = agent ? Controller::mind : Controller::simple;
    store.add(h, a);
    if (agent)
    {
        Mind m;
        m.traits.assign(catalog.traits().size(), 0);
        m.post = where.cell;
        store.add(h, std::move(m));
    }
    else
    {
        SimpleMind m;
        m.behaviour = sp.behaviour;
        m.home = where.cell;
        m.radius = sp.radius;
        m.prey = sp.prey;
        m.flee_below = sp.flee_below;
        store.add(h, m);
    }
    store.move(h, where);
    return h;
}

void
Game::raise(Handle h)
{
    const SimpleMind *s = store.get<SimpleMind>(h);
    Mind m;
    m.traits.assign(catalog.traits().size(), 0);
    m.post = s ? s->home : store.place(h).cell;
    store.remove<SimpleMind>(h);
    store.add(h, std::move(m));
    store.set_kind(h, EntityKind::agent);
    if (ActorState *a = store.get<ActorState>(h))
    {
        a->controller = Controller::mind;
    }
}

Handle
Game::spawn_item(
    std::uint32_t item,
    Location where,
    std::uint32_t count)
{
    const ItemType &t = catalog.item(item);
    const Handle h = store.create(EntityKind::object, item);
    Item i;
    i.kind = item;
    i.count = count;
    store.add(h, i);
    Resist r;
    const std::int32_t sdc
        = t.armour ? t.armour->sdc : t.sdc;
    r.sdc = Pool{sdc, sdc};
    r.sensitive = t.sensitive;
    store.add(h, r);
    Footprint f;
    f.size = SizeClass::tiny;
    f.blocks = false;
    store.add(h, f);
    // Into a hand (items.md version 2, section 6): a slot
    // that is no hand of the holder means the primary, else
    // a free hand; a two-handed item takes a second free
    // hand too.
    std::uint8_t second = 255;
    if (where.kind == PlaceKind::wielded)
    {
        const Handle holder = store.find(where.holder);
        const std::vector<std::int32_t> hands = hand_parts(holder);
        std::vector<std::int32_t> free;
        for (const std::int32_t k : hands)
        {
            if (!in_hand(holder, k))
            {
                free.push_back(k);
            }
        }
        std::ranges::stable_sort(free, {}, [&](std::int32_t k) { return k == primary_hand(holder) ? 0 : 1; });
        if (!std::ranges::contains(free, where.slot) && !free.empty())
        {
            where.slot = static_cast<std::uint8_t>(free.front());
        }
        if (t.hands >= 2)
        {
            for (const std::int32_t k : free)
            {
                if (k != where.slot)
                {
                    second = static_cast<std::uint8_t>(k);
                    break;
                }
            }
        }
    }
    store.move(h, where);
    if (second != 255)
    {
        store.get<Item>(h)->second = second;
    }
    return h;
}

void
Game::kill(Handle h, WorldId by)
{
    if (!is_living(h))
    {
        return;
    }
    note(
        Event{
            0,
            EventKind::death,
            store.id(h),
            by,
            0,
            0,
            PoolHit::none,
            -1,
            {}});
    store.set_kind(h, EntityKind::object);
    store.remove<ActorState>(h);
    store.remove<Pools>(h);
    store.remove<Mind>(h);
    store.remove<SimpleMind>(h);
    if (Footprint *f = store.get<Footprint>(h))
    {
        Footprint g = *f;
        g.blocks = false;
        store.add(h, g);
    }
}

Handle
Game::wielded(Handle h) const
{
    const std::int32_t primary = primary_hand(h);
    Handle any;
    for (const Held &x : store.held_by(h))
    {
        if (x.how == PlaceKind::wielded)
        {
            const Item *i = store.get<Item>(x.what);
            if (x.slot == primary
                || (i != nullptr && i->second == primary))
            {
                return x.what;
            }
            if (!any)
            {
                any = x.what;
            }
        }
    }
    return any;
}

std::vector<std::int32_t>
Game::hand_parts(Handle h) const
{
    std::vector<std::int32_t> out;
    const BodyPlan *plan = plan_of(h);
    const Body *b = store.get<Body>(h);
    if (plan == nullptr || b == nullptr)
    {
        return out;
    }
    for (std::size_t i = 0; i < plan->parts.size(); ++i)
    {
        if (plan->parts[i].does(BodyFunction::manipulate)
            && !b->is(i, TissueState::severed)
            && !b->is(i, TissueState::bone_broken))
        {
            out.push_back(static_cast<std::int32_t>(i));
        }
    }
    return out;
}

std::int32_t
Game::primary_hand(Handle h) const
{
    if (const Hands *x = store.get<Hands>(h);
        x != nullptr && x->primary >= 0)
    {
        return x->primary;
    }
    const BodyPlan *plan = plan_of(h);
    return plan != nullptr ? plan->primary : -1;
}

bool
Game::ambidextrous(Handle h) const
{
    const Hands *x = store.get<Hands>(h);
    return x != nullptr && x->ambidextrous;
}

Handle
Game::in_hand(Handle h, std::int32_t part) const
{
    if (part < 0)
    {
        return {};
    }
    for (const Held &x : store.held_by(h))
    {
        if (x.how != PlaceKind::wielded)
        {
            continue;
        }
        const Item *i = store.get<Item>(x.what);
        if (x.slot == part
            || (i != nullptr && i->second == part))
        {
            return x.what;
        }
    }
    return {};
}

std::int64_t
Game::mass_g(Handle item) const
{
    std::int64_t g = 0;
    if (const ItemType *t = item_of(item))
    {
        const Item *i = store.get<Item>(item);
        if (t->ammo || t->stack_max > 1)
        {
            g += t->mass_g * i->count;
        }
        else
        {
            g += t->mass_g;
        }
        if (i->ammo != 0 && i->charges > 0)
        {
            g += catalog.item(i->ammo).mass_g * i->charges;
        }
    }
    for (const Held &x : store.held_by(item))
    {
        g += mass_g(x.what);
    }
    return g;
}

std::int64_t
Game::volume_ml(Handle item) const
{
    const ItemType *t = item_of(item);
    if (t == nullptr)
    {
        return 0;
    }
    const Item *i = store.get<Item>(item);
    std::int64_t v
        = t->volume_ml * (t->stack_max > 1 ? i->count : 1);
    // A soft pocket adds its contents' volume, a rigid one
    // doesn't (items.md, section 4), pocket by pocket.
    for (const Held &x : store.held_by(item))
    {
        const bool rigid
            = x.slot < t->pockets.size()
              && t->pockets[x.slot].rigid;
        if (!rigid)
        {
            v += volume_ml(x.what);
        }
    }
    return v;
}

std::int64_t
Game::carried_g(Handle h) const
{
    std::int64_t g = 0;
    for (const Held &x : store.held_by(h))
    {
        g += mass_g(x.what);
    }
    return g;
}

Cell
Game::cell(std::uint32_t grid, TileAbs t) const
{
    const Grid *g = map.grid(grid);
    return g ? g->at(t) : off_map_cell;
}

bool
Game::has_flag(Cell c, std::string_view flag) const
{
    return (c.flags & tile_flag_bit(flag)) != 0;
}

std::int32_t
Game::move_cost(std::uint32_t grid, TileAbs t) const
{
    const Cell c = cell(grid, t);
    if (c == off_map_cell)
    {
        return 0;
    }
    const TileResist &tr = catalog.terrain(c.terrain);
    if (tr.move_cost <= 0)
    {
        // In space an open cell is floated through (ours:
        // a spacewalk costs a step, as on a floor).
        const Grid *g = map.grid(grid);
        if (tr.open && g != nullptr
            && g->kind() == GridKind::space)
        {
            return 100;
        }
        return 0;
    }
    if (c.state
            == static_cast<std::uint8_t>(CellState::broken)
        && tr.broken == 0)
    {
        return tr.move_cost;
    }
    std::int32_t cost = tr.move_cost;
    if (c.furniture != 0)
    {
        cost += catalog.furniture(c.furniture).move_cost;
    }
    return cost;
}

bool
Game::see_through(std::uint32_t grid, TileAbs t) const
{
    const Cell c = cell(grid, t);
    if (c == off_map_cell)
    {
        return false;
    }
    return !has_flag(c, "opaque");
}

std::vector<TileAbs>
Game::line(TileAbs a, TileAbs b)
{
    std::vector<TileAbs> out;
    std::int32_t x = a.x;
    std::int32_t y = a.y;
    const std::int32_t dx = std::abs(b.x - a.x);
    const std::int32_t dy = -std::abs(b.y - a.y);
    const std::int32_t sx = a.x < b.x ? 1 : -1;
    const std::int32_t sy = a.y < b.y ? 1 : -1;
    std::int32_t err = dx + dy;
    while (x != b.x || y != b.y)
    {
        const std::int32_t e2 = 2 * err;
        if (e2 >= dy)
        {
            err += dy;
            x += sx;
        }
        if (e2 <= dx)
        {
            err += dx;
            y += sy;
        }
        out.push_back(TileAbs{x, y, b.z});
    }
    return out;
}

std::int32_t
Game::steps(TileAbs a, TileAbs b) noexcept
{
    return std::max(
        std::abs(a.x - b.x),
        std::abs(a.y - b.y));
}

std::int32_t
Game::distance(Handle a, Handle b) const
{
    std::int32_t best
        = std::numeric_limits<std::int32_t>::max();
    const Location &pa = store.place(store.outermost(a));
    const Location &pb = store.place(store.outermost(b));
    if (pa.kind != PlaceKind::grid
        || pb.kind != PlaceKind::grid || pa.grid != pb.grid)
    {
        return best;
    }
    for (const TileAbs x :
         store.cells_of(store.outermost(a)))
    {
        for (const TileAbs y :
             store.cells_of(store.outermost(b)))
        {
            best = std::min(
                best,
                steps(x, y) + std::abs(x.z - y.z));
        }
    }
    return best;
}

bool
Game::line_of_sight(
    std::uint32_t grid,
    TileAbs a,
    TileAbs b) const
{
    if (a.z != b.z)
    {
        return false;
    }
    const auto path = line(a, b);
    for (std::size_t i = 0; i + 1 < path.size(); ++i)
    {
        if (!see_through(grid, path[i]))
        {
            return false;
        }
    }
    return true;
}

std::pair<std::int32_t, std::int32_t>
Game::senses(Handle h) const
{
    const Species *sp = species_of(h);
    const Sheet *s = store.get<Sheet>(h);
    const Pools *p = store.get<Pools>(h);
    if (sp == nullptr || s == nullptr || p == nullptr)
    {
        return {0, 0};
    }
    const std::int32_t per
        = perception(s->current, p->focus.modifier());
    return {
        sense_range(sp->sight, per),
        sense_range(sp->hearing, per)};
}

Game::Awareness
Game::awareness(Handle who, Handle of) const
{
    if (!can_act(who) || !store.alive(of))
    {
        return Awareness::unaware;
    }
    const Location &pw = store.place(store.outermost(who));
    const Location &po = store.place(store.outermost(of));
    if (pw.kind != PlaceKind::grid
        || po.kind != PlaceKind::grid || pw.grid != po.grid)
    {
        return Awareness::unaware;
    }
    const auto [sight, hearing] = senses(who);
    const std::int32_t d = distance(who, of);
    // A warning sensor: knows where inside its range
    // (resolution.md, section 7; ours for the range: its
    // hearing).
    const Sheet *s = store.get<Sheet>(who);
    if (d <= sight)
    {
        for (const TileAbs a :
             store.cells_of(store.outermost(who)))
        {
            for (const TileAbs b :
                 store.cells_of(store.outermost(of)))
            {
                if (line_of_sight(pw.grid, a, b))
                {
                    return Awareness::sees;
                }
            }
        }
    }
    if (d <= 1)
    {
        // Touching: felt.
        return Awareness::knows_where;
    }
    if (d <= hearing)
    {
        return Awareness::knows_where;
    }
    if (s && s->has(Proficiency::warning_sensor)
        && d <= 2 * hearing)
    {
        return Awareness::knows_where;
    }
    if (d <= 2 * hearing)
    {
        return Awareness::around;
    }
    return Awareness::unaware;
}

std::int32_t
Game::pool_tolerance(Handle h, bool focus) const
{
    const Sheet *s = store.get<Sheet>(h);
    if (s == nullptr)
    {
        return 0;
    }
    std::int32_t shift = 0;
    if (const Species *sp = species_of(h))
    {
        for (const Stage &st : sp->stages)
        {
            if (s->age_days >= st.start_days)
            {
                shift = focus ? st.focus_tolerance
                              : st.stamina_tolerance;
            }
        }
    }
    return tolerance(
        s->current[focus ? Attr::will : Attr::endurance],
        s->skills.level(
            focus ? skill::concentration
                  : skill::conditioning),
        shift);
}

void
Game::spend_pool(Handle h, bool focus, std::int32_t n)
{
    Pools *p = store.get<Pools>(h);
    Conditions *c = store.get<Conditions>(h);
    if (p == nullptr || n <= 0)
    {
        return;
    }
    Pool &pool = focus ? p->focus : p->stamina;
    Meter &meter
        = focus ? p->focus_meter : p->stamina_meter;
    pool.spend(n);
    (focus ? p->focus_rest : p->stamina_rest) = 0;
    if (note_depletion(meter, pool) && c != nullptr)
    {
        const Weariness w = weariness(
            meter.count,
            pool_tolerance(h, focus));
        c->set(
            focus ? Condition::mental_fog
                  : Condition::fatigued,
            w == Weariness::tired);
        if (w == Weariness::exhausted)
        {
            c->set(
                focus ? Condition::mental_fog
                      : Condition::fatigued,
                false);
            c->set(Condition::exhausted, true);
        }
    }
}

void
Game::set_cell(
    std::uint32_t grid,
    TileAbs t,
    std::uint32_t terrain,
    std::uint32_t furniture)
{
    if (Grid *g = map.grid(grid))
    {
        g->set(
            t,
            types.cell(
                static_cast<std::uint16_t>(terrain),
                static_cast<std::uint16_t>(furniture)));
    }
    cell_sdc.erase({grid, t});
    // The furniture's, kept with the grid's top bit (combat).
    cell_sdc.erase({grid | 0x80000000u, t});
    if (auto it = vessels.find(grid); it != vessels.end())
    {
        it->second.dirty = true;
    }
}

} // namespace sqgame
