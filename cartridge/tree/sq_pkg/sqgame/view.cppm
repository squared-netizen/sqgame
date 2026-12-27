// sqgame.view: the bubble view snapshot (bubble-view.md,
// sections 4 to 6).
//
// What the model gives the screen: what the player
// character sees and remembers, and what happened since
// the last snapshot, as one block of little-endian
// integers. Record ids, never sprites: the renderer maps
// them through the tileset. The model never knows about
// pixels; the renderer never reads the model's tables.

export module sqgame.view;

import std;
import sqgame.catalog;
import sqgame.coords;
import sqgame.entities;
import sqgame.game;
import sqgame.map;
import sqgame.memory;
import sqgame.rules;
import sqgame.sight;

export namespace sqgame
{

inline constexpr std::uint16_t view_version = 1;
inline constexpr std::size_t view_header_bytes = 64;
inline constexpr std::size_t view_cell_bytes = 8;
inline constexpr std::size_t view_entity_bytes = 24;
inline constexpr std::size_t view_item_bytes = 12;
inline constexpr std::size_t view_event_bytes = 32;
inline constexpr std::size_t view_hud_bytes = 64;
inline constexpr std::size_t view_log_bytes = 16;

/// The margin of cells around the screen's (ours).
inline constexpr std::int32_t view_margin = 4;

/// A cell's visibility (2 bits of its state byte).
enum class Visibility : std::uint8_t
{
    unseen,
    remembered,
    visible,
};

/// Header flags.
enum class ViewFlag : std::uint16_t
{
    activity = 1,
    dead = 2,
    menu = 4,
};

/// A cell of the snapshot.
struct ViewCell
{
    std::uint16_t terrain = 0;
    std::uint16_t furniture = 0;
    /// terrain N, E, S, W in bits 0 to 3; furniture's in
    /// bits 4 to 7
    std::uint8_t masks = 0;
    std::uint8_t field = 0;
    std::uint8_t light = 0;
    /// bits 0-1 Visibility; 2-4 CellState; 5 open; 6 a known
    /// trigger
    std::uint8_t state = 0;

    [[nodiscard]] Visibility
    seen() const noexcept
    {
        return static_cast<Visibility>(state & 3);
    }

    [[nodiscard]] std::uint8_t
    damage() const noexcept
    {
        return static_cast<std::uint8_t>((state >> 2) & 7);
    }

    [[nodiscard]] bool
    open() const noexcept
    {
        return (state & 32) != 0;
    }

    friend constexpr bool
    operator==(const ViewCell &, const ViewCell &)
        = default;
};

enum class Relation : std::uint8_t
{
    self,
    ally,
    neutral,
    hostile,
};

enum class Pose : std::uint8_t
{
    standing,
    prone,
    crouched,
    dead,
};

/// What an entity line draws.
enum class Drawn : std::uint8_t
{
    species,
    item,
};

struct ViewEntity
{
    WorldId id = 0;
    /// a species or an item record number, by `drawn`
    std::uint16_t kind = 0;
    /// in the window: x, y, and the level (0: the
    /// player's, 1 below it, ...)
    std::uint16_t x = 0;
    std::uint16_t y = 0;
    std::uint16_t level = 0;
    std::uint8_t facing = 0;
    std::uint8_t size = 1;
    Relation relation = Relation::neutral;
    /// 0 unhurt to 4 down (ours: by HP left)
    std::uint8_t health = 0;
    Pose pose = Pose::standing;
    std::uint8_t clip = 0;
    Drawn drawn = Drawn::species;

    friend constexpr bool
    operator==(const ViewEntity &, const ViewEntity &)
        = default;
};

struct ViewItem
{
    std::uint16_t x = 0;
    std::uint16_t y = 0;
    std::uint16_t level = 0;
    std::uint16_t kind = 0;
    std::uint32_t count = 0;

    friend constexpr bool
    operator==(const ViewItem &, const ViewItem &)
        = default;
};

enum class ViewEventKind : std::uint8_t
{
    moved,
    attacked,
    shot,
    hit,
    died,
    opened,
    closed,
    noise,
    text,
};

/// One event: its cells relative to the window's corner
/// (they may lie outside it).
struct ViewEvent
{
    ViewEventKind kind = ViewEventKind::text;
    /// attacked: the verb; hit: the damage type; text: 0
    std::uint8_t what = 0;
    /// attacked: the result band + 8; noise: the band
    std::uint8_t band = 0;
    /// attacked, hit: the injury tier
    std::uint8_t tier = 0;
    WorldId who = 0;
    WorldId whom = 0;
    std::int16_t fx = 0;
    std::int16_t fy = 0;
    std::int16_t fz = 0;
    std::int16_t tx = 0;
    std::int16_t ty = 0;
    std::int16_t tz = 0;

    friend constexpr bool
    operator==(const ViewEvent &, const ViewEvent &)
        = default;
};

/// The HUD's numbers: pools as current and full.
struct ViewHud
{
    std::array<std::int32_t, 2> hp{};
    std::array<std::int32_t, 2> pdc{};
    std::array<std::int32_t, 2> stamina{};
    std::array<std::int32_t, 2> focus{};
    std::array<std::int32_t, 2> energy{};
    std::array<std::int32_t, 2> mana{};
    std::int32_t points = 0;
    std::int32_t debt = 0;
    /// the turn's budget of action points (points' most)
    std::int32_t budget = 0;
    std::uint8_t mode = 0;
    std::uint8_t facing = 0;
    std::uint8_t light = 0;
    std::uint8_t running = 0;

    friend constexpr bool
    operator==(const ViewHud &, const ViewHud &) = default;
};

/// A log line: a message id (the game log's event kind)
/// and integer arguments; the UI writes the words.
struct ViewLog
{
    std::uint16_t message = 0;
    /// the species (or item) of who and whom
    std::uint16_t who_kind = 0;
    std::uint16_t whom_kind = 0;
    /// bit 0: who is the player character; bit 1: whom is
    std::uint8_t player = 0;
    std::int8_t part = -1;
    std::int32_t what = 0;
    std::int32_t amount = 0;

    friend constexpr bool
    operator==(const ViewLog &, const ViewLog &) = default;
};

/// A snapshot, read (the renderer's side and the tests').
struct View
{
    std::uint16_t version = 0;
    std::uint16_t flags = 0;
    std::uint32_t sequence = 0;
    std::int64_t turn = 0;
    WorldId player = 0;
    std::uint32_t grid = 0;
    TileAbs corner;
    std::uint8_t levels_below = 0;
    std::uint16_t width = 0;
    std::uint16_t height = 0;
    std::vector<ViewCell> cells;
    std::vector<ViewEntity> entities;
    std::vector<ViewItem> items;
    std::vector<ViewEvent> events;
    ViewHud hud;
    std::vector<ViewLog> log;

    [[nodiscard]] const ViewCell &
    cell(
        std::int32_t x,
        std::int32_t y,
        std::int32_t level = 0) const;

    friend bool
    operator==(const View &, const View &) = default;
};

/// Read a snapshot's bytes; why not, when they aren't one.
[[nodiscard]] std::expected<View, std::string>
read_view(std::span<const std::byte> bytes);

/// Read a snapshot's bytes into `v`, reusing its vectors'
/// storage: once a view of this size has been read, reading
/// another allocates nothing. `v` is unspecified when it
/// fails.
[[nodiscard]] std::expected<void, std::string>
read_view_into(View &v, std::span<const std::byte> bytes);

/// Write a view as bytes (the model's side; tests).
[[nodiscard]] std::vector<std::byte>
write_view(const View &v);

/// How many bytes a view of this size needs.
[[nodiscard]] std::size_t
view_bytes(const View &v);

/// Builds the player character's views turn by turn:
/// sight, memory, and what happened since the last one.
class ViewBuilder
{
public:
    /// The window: the screen's cells plus the margin.
    std::int32_t width = 83;
    std::int32_t height = 42;

    /// Look, remember, and build the view of `pc`.
    [[nodiscard]] View
    build(
        Game &g,
        Handle pc,
        Memory &memory,
        std::uint16_t flags = 0);

    /// The last sight cast (for checks: interruptions).
    [[nodiscard]] const Sight &
    sight() const noexcept
    {
        return sight_;
    }

    /// Start again: no events carried over (after a load).
    void
    reset(const Game &g);

private:
    Sight sight_;
    std::uint32_t sequence_ = 0;
    std::uint64_t log_seen_ = 0;
    std::map<WorldId, std::pair<std::uint32_t, TileAbs>>
        last_;
};

/// Joins: which neighbours of a cell share its terrain's
/// (and furniture's) connect group, among cells known to
/// the player character: N, E, S, W in bits 0 to 3.
[[nodiscard]] std::uint8_t
connections(
    const Catalog &c,
    std::uint16_t terrain,
    std::uint16_t furniture,
    const std::array<
        std::pair<std::uint16_t, std::uint16_t>,
        4> &around,
    const std::array<bool, 4> &known);

} // namespace sqgame

namespace sqgame
{

namespace
{

struct Out
{
    std::vector<std::byte> &b;

    void
    u(std::uint64_t v, int n)
    {
        for (int i = 0; i < n; ++i)
        {
            b.push_back(
                static_cast<std::byte>(
                    (v >> (8 * i)) & 0xff));
        }
    }

    void
    i(std::int64_t v, int n)
    {
        u(static_cast<std::uint64_t>(v), n);
    }
};

struct In
{
    std::span<const std::byte> b;
    std::size_t at = 0;
    bool ok = true;

    std::uint64_t
    u(int n)
    {
        if (at + static_cast<std::size_t>(n) > b.size())
        {
            ok = false;
            return 0;
        }
        std::uint64_t v = 0;
        for (int i = 0; i < n; ++i)
        {
            v |= std::uint64_t{std::to_integer<
                     std::uint8_t>(b[at++])}
                 << (8 * i);
        }
        return v;
    }

    std::int64_t
    i(int n)
    {
        const std::uint64_t v = u(n);
        const int shift = 64 - 8 * n;
        return static_cast<std::int64_t>(v << shift)
               >> shift;
    }

    void
    skip(std::size_t n)
    {
        if (at + n > b.size())
        {
            ok = false;
            return;
        }
        at += n;
    }
};

std::uint8_t
health_of(const Game &g, Handle h)
{
    if (!g.is_living(h))
    {
        return 4;
    }
    const Pools *p = g.store.get<Pools>(h);
    if (p == nullptr || p->hp.max <= 0)
    {
        return 0;
    }
    const std::int64_t left
        = std::int64_t{p->hp.cur} * 100 / p->hp.max;
    if (!g.can_act(h))
    {
        return 4;
    }
    return left > 75   ? 0
           : left > 50 ? 1
           : left > 25 ? 2
                       : 3;
}

Pose
pose_of(const Game &g, Handle h)
{
    if (!g.is_living(h))
    {
        return Pose::dead;
    }
    if (const Conditions *c = g.store.get<Conditions>(h);
        c != nullptr && c->stacks(Condition::prone) > 0)
    {
        return Pose::prone;
    }
    return Pose::standing;
}

} // namespace

const ViewCell &
View::cell(
    std::int32_t x,
    std::int32_t y,
    std::int32_t level) const
{
    return cells.at(
        static_cast<std::size_t>(
            (level * height + y) * width + x));
}

std::size_t
view_bytes(const View &v)
{
    return view_header_bytes
           + v.cells.size() * view_cell_bytes
           + v.entities.size() * view_entity_bytes
           + v.items.size() * view_item_bytes
           + v.events.size() * view_event_bytes
           + view_hud_bytes + v.log.size() * view_log_bytes;
}

std::vector<std::byte>
write_view(const View &v)
{
    std::vector<std::byte> b;
    b.reserve(view_bytes(v));
    Out o{b};
    // Header: 64 bytes.
    o.u(v.version, 2);
    o.u(v.flags, 2);
    o.u(v.sequence, 4);
    o.i(v.turn, 8);
    o.u(v.player, 8);
    o.u(v.grid, 4);
    o.i(v.corner.x, 4);
    o.i(v.corner.y, 4);
    o.i(v.corner.z, 1);
    o.u(v.levels_below, 1);
    o.u(v.width, 2);
    o.u(v.height, 2);
    o.u(v.cells.size(), 4);
    o.u(v.entities.size(), 2);
    o.u(v.items.size(), 2);
    o.u(v.events.size(), 2);
    o.u(v.log.size(), 2);
    while (b.size() < view_header_bytes)
    {
        o.u(0, 1);
    }
    for (const ViewCell &c : v.cells)
    {
        o.u(c.terrain, 2);
        o.u(c.furniture, 2);
        o.u(c.masks, 1);
        o.u(c.field, 1);
        o.u(c.light, 1);
        o.u(c.state, 1);
    }
    for (const ViewEntity &e : v.entities)
    {
        o.u(e.id, 8);
        o.u(e.kind, 2);
        o.u(e.x, 2);
        o.u(e.y, 2);
        o.u(e.level, 2);
        o.u(e.facing, 1);
        o.u(e.size, 1);
        o.u(static_cast<std::uint8_t>(e.relation), 1);
        o.u(e.health, 1);
        o.u(static_cast<std::uint8_t>(e.pose), 1);
        o.u(e.clip, 1);
        o.u(static_cast<std::uint8_t>(e.drawn), 1);
        o.u(0, 1);
    }
    for (const ViewItem &it : v.items)
    {
        o.u(it.x, 2);
        o.u(it.y, 2);
        o.u(it.level, 2);
        o.u(it.kind, 2);
        o.u(it.count, 4);
    }
    for (const ViewEvent &e : v.events)
    {
        o.u(static_cast<std::uint8_t>(e.kind), 1);
        o.u(e.what, 1);
        o.u(e.band, 1);
        o.u(e.tier, 1);
        o.u(e.who, 8);
        o.u(e.whom, 8);
        o.i(e.fx, 2);
        o.i(e.fy, 2);
        o.i(e.fz, 2);
        o.i(e.tx, 2);
        o.i(e.ty, 2);
        o.i(e.tz, 2);
    }
    const ViewHud &h = v.hud;
    for (const auto *p :
         {&h.hp,
          &h.pdc,
          &h.stamina,
          &h.focus,
          &h.energy,
          &h.mana})
    {
        o.i((*p)[0], 4);
        o.i((*p)[1], 4);
    }
    o.i(h.points, 4);
    o.i(h.debt, 4);
    o.u(h.mode, 1);
    o.u(h.facing, 1);
    o.u(h.light, 1);
    o.u(h.running, 1);
    o.i(h.budget, 4);
    for (const ViewLog &l : v.log)
    {
        o.u(l.message, 2);
        o.u(l.who_kind, 2);
        o.u(l.whom_kind, 2);
        o.u(l.player, 1);
        o.i(l.part, 1);
        o.i(l.what, 4);
        o.i(l.amount, 4);
    }
    return b;
}

std::expected<View, std::string>
read_view(std::span<const std::byte> bytes)
{
    View v;
    if (auto r = read_view_into(v, bytes); !r)
    {
        return std::unexpected(std::move(r.error()));
    }
    return v;
}

std::expected<void, std::string>
read_view_into(View &v, std::span<const std::byte> bytes)
{
    In in{bytes};
    v.version = static_cast<std::uint16_t>(in.u(2));
    if (!in.ok || v.version != view_version)
    {
        return std::unexpected(
            std::format(
                "view version {}; this reads {}",
                v.version,
                view_version));
    }
    v.flags = static_cast<std::uint16_t>(in.u(2));
    v.sequence = static_cast<std::uint32_t>(in.u(4));
    v.turn = in.i(8);
    v.player = in.u(8);
    v.grid = static_cast<std::uint32_t>(in.u(4));
    v.corner.x = static_cast<std::int32_t>(in.i(4));
    v.corner.y = static_cast<std::int32_t>(in.i(4));
    v.corner.z = static_cast<std::int8_t>(in.i(1));
    v.levels_below = static_cast<std::uint8_t>(in.u(1));
    v.width = static_cast<std::uint16_t>(in.u(2));
    v.height = static_cast<std::uint16_t>(in.u(2));
    const auto cells = in.u(4);
    const auto entities = in.u(2);
    const auto items = in.u(2);
    const auto events = in.u(2);
    const auto log = in.u(2);
    in.skip(view_header_bytes - in.at);
    if (!in.ok
        || cells
               != std::uint64_t{v.width} * v.height
                      * (std::uint64_t{v.levels_below} + 1))
    {
        return std::unexpected(
            "view: the cells don't fill its window");
    }
    const std::size_t need
        = view_header_bytes + cells * view_cell_bytes
          + entities * view_entity_bytes
          + items * view_item_bytes
          + events * view_event_bytes + view_hud_bytes
          + log * view_log_bytes;
    if (need != bytes.size())
    {
        return std::unexpected(
            std::format(
                "view: {} bytes, its counts say {}",
                bytes.size(),
                need));
    }
    v.cells.resize(cells);
    for (ViewCell &c : v.cells)
    {
        c.terrain = static_cast<std::uint16_t>(in.u(2));
        c.furniture = static_cast<std::uint16_t>(in.u(2));
        c.masks = static_cast<std::uint8_t>(in.u(1));
        c.field = static_cast<std::uint8_t>(in.u(1));
        c.light = static_cast<std::uint8_t>(in.u(1));
        c.state = static_cast<std::uint8_t>(in.u(1));
    }
    v.entities.resize(entities);
    for (ViewEntity &e : v.entities)
    {
        e.id = in.u(8);
        e.kind = static_cast<std::uint16_t>(in.u(2));
        e.x = static_cast<std::uint16_t>(in.u(2));
        e.y = static_cast<std::uint16_t>(in.u(2));
        e.level = static_cast<std::uint16_t>(in.u(2));
        e.facing = static_cast<std::uint8_t>(in.u(1));
        e.size = static_cast<std::uint8_t>(in.u(1));
        e.relation = static_cast<Relation>(in.u(1));
        e.health = static_cast<std::uint8_t>(in.u(1));
        e.pose = static_cast<Pose>(in.u(1));
        e.clip = static_cast<std::uint8_t>(in.u(1));
        e.drawn = static_cast<Drawn>(in.u(1));
        in.skip(1);
    }
    v.items.resize(items);
    for (ViewItem &it : v.items)
    {
        it.x = static_cast<std::uint16_t>(in.u(2));
        it.y = static_cast<std::uint16_t>(in.u(2));
        it.level = static_cast<std::uint16_t>(in.u(2));
        it.kind = static_cast<std::uint16_t>(in.u(2));
        it.count = static_cast<std::uint32_t>(in.u(4));
    }
    v.events.resize(events);
    for (ViewEvent &e : v.events)
    {
        e.kind = static_cast<ViewEventKind>(in.u(1));
        e.what = static_cast<std::uint8_t>(in.u(1));
        e.band = static_cast<std::uint8_t>(in.u(1));
        e.tier = static_cast<std::uint8_t>(in.u(1));
        e.who = in.u(8);
        e.whom = in.u(8);
        e.fx = static_cast<std::int16_t>(in.i(2));
        e.fy = static_cast<std::int16_t>(in.i(2));
        e.fz = static_cast<std::int16_t>(in.i(2));
        e.tx = static_cast<std::int16_t>(in.i(2));
        e.ty = static_cast<std::int16_t>(in.i(2));
        e.tz = static_cast<std::int16_t>(in.i(2));
    }
    ViewHud &h = v.hud;
    for (auto *p :
         {&h.hp,
          &h.pdc,
          &h.stamina,
          &h.focus,
          &h.energy,
          &h.mana})
    {
        (*p)[0] = static_cast<std::int32_t>(in.i(4));
        (*p)[1] = static_cast<std::int32_t>(in.i(4));
    }
    h.points = static_cast<std::int32_t>(in.i(4));
    h.debt = static_cast<std::int32_t>(in.i(4));
    h.mode = static_cast<std::uint8_t>(in.u(1));
    h.facing = static_cast<std::uint8_t>(in.u(1));
    h.light = static_cast<std::uint8_t>(in.u(1));
    h.running = static_cast<std::uint8_t>(in.u(1));
    h.budget = static_cast<std::int32_t>(in.i(4));
    v.log.resize(log);
    for (ViewLog &l : v.log)
    {
        l.message = static_cast<std::uint16_t>(in.u(2));
        l.who_kind = static_cast<std::uint16_t>(in.u(2));
        l.whom_kind = static_cast<std::uint16_t>(in.u(2));
        l.player = static_cast<std::uint8_t>(in.u(1));
        l.part = static_cast<std::int8_t>(in.i(1));
        l.what = static_cast<std::int32_t>(in.i(4));
        l.amount = static_cast<std::int32_t>(in.i(4));
    }
    if (!in.ok || in.at != bytes.size())
    {
        return std::unexpected("view: cut short");
    }
    return {};
}

std::uint8_t
connections(
    const Catalog &c,
    std::uint16_t terrain,
    std::uint16_t furniture,
    const std::array<
        std::pair<std::uint16_t, std::uint16_t>,
        4> &around,
    const std::array<bool, 4> &known)
{
    const std::uint8_t tg
        = terrain != 0 ? c.terrain(terrain).connect : 0;
    const std::uint8_t fg
        = furniture != 0 ? c.furniture(furniture).connect
                         : 0;
    std::uint8_t m = 0;
    for (std::size_t s = 0; s < 4; ++s)
    {
        if (!known[s])
        {
            continue;
        }
        const auto [t, f] = around[s];
        if (tg != 0 && t != 0 && c.terrain(t).connect == tg)
        {
            m = static_cast<std::uint8_t>(m | (1u << s));
        }
        if (fg != 0 && f != 0
            && c.furniture(f).connect == fg)
        {
            m = static_cast<std::uint8_t>(
                m | (1u << (s + 4)));
        }
    }
    return m;
}

void
ViewBuilder::reset(const Game &g)
{
    log_seen_ = g.log_end();
    last_.clear();
}

View
ViewBuilder::build(
    Game &g,
    Handle pc,
    Memory &memory,
    std::uint16_t flags)
{
    View v;
    v.version = view_version;
    v.flags = flags;
    v.sequence = ++sequence_;
    v.turn = g.turn;
    v.player = g.store.id(pc);
    const Viewer viewer = viewer_of(g, pc);
    v.grid = viewer.grid;
    v.width
        = static_cast<std::uint16_t>(std::max(1, width));
    v.height
        = static_cast<std::uint16_t>(std::max(1, height));
    sight_ = look(g, viewer, v.width, v.height);
    memory.update(g, sight_);
    v.corner = sight_.corner();
    v.levels_below
        = static_cast<std::uint8_t>(sight_.levels() - 1);
    if (!g.is_living(pc))
    {
        v.flags = static_cast<std::uint16_t>(
            v.flags
            | static_cast<std::uint16_t>(ViewFlag::dead));
    }
    const std::size_t per_level
        = std::size_t{v.width} * v.height;
    v.cells.resize(
        per_level * (std::size_t{v.levels_below} + 1));
    // Pass 1: what is known of each cell.
    std::vector<std::uint8_t> known(v.cells.size(), 0);
    for (std::int32_t d = 0; d <= v.levels_below; ++d)
    {
        for (std::int32_t y = 0; y < v.height; ++y)
        {
            for (std::int32_t x = 0; x < v.width; ++x)
            {
                const std::size_t i
                    = static_cast<std::size_t>(
                        (d * v.height + y) * v.width + x);
                const TileAbs t{
                    v.corner.x + x,
                    v.corner.y + y,
                    static_cast<std::int8_t>(
                        v.corner.z - d)};
                ViewCell &c = v.cells[i];
                if (sight_.sees(t))
                {
                    const Cell m = g.cell(v.grid, t);
                    c.terrain = m.terrain;
                    c.furniture = m.furniture;
                    c.light = light_at(g, v.grid, t);
                    c.state = static_cast<std::uint8_t>(
                        Visibility::visible);
                    c.state = static_cast<std::uint8_t>(
                        c.state | ((m.state & 7) << 2));
                    if (m.terrain != 0
                        && g.catalog.terrain(m.terrain)
                                   .closes_to
                               != 0)
                    {
                        c.state = static_cast<std::uint8_t>(
                            c.state | 32);
                    }
                    known[i] = 1;
                }
                else if (
                    const auto r = memory.at(v.grid, t))
                {
                    c.terrain = r->terrain;
                    c.furniture = r->furniture;
                    c.state = static_cast<std::uint8_t>(
                        Visibility::remembered);
                    if (r->terrain != 0
                        && g.catalog.terrain(r->terrain)
                                   .closes_to
                               != 0)
                    {
                        c.state = static_cast<std::uint8_t>(
                            c.state | 32);
                    }
                    known[i] = 1;
                }
            }
        }
    }
    // Fields, on visible cells: from the chunks the window
    // covers.
    if (const Grid *grid = g.map.grid(v.grid))
    {
        const ChunkAbs c0 = chunk_of(v.corner);
        const ChunkAbs c1 = chunk_of(
            TileAbs{
                v.corner.x + v.width - 1,
                v.corner.y + v.height - 1,
                v.corner.z});
        for (std::int32_t cy = c0.y; cy <= c1.y; ++cy)
        {
            for (std::int32_t cx = c0.x; cx <= c1.x; ++cx)
            {
                const Chunk *ch
                    = grid->chunk(ChunkAbs{cx, cy, 0});
                if (ch == nullptr)
                {
                    continue;
                }
                for (const FieldAt &f : ch->fields)
                {
                    const TileAbs t = tile_at(
                        ChunkAbs{cx, cy, 0},
                        f.tile);
                    const std::int32_t d = v.corner.z - t.z;
                    const std::int32_t x = t.x - v.corner.x;
                    const std::int32_t y = t.y - v.corner.y;
                    if (d < 0 || d > v.levels_below || x < 0
                        || y < 0 || x >= v.width
                        || y >= v.height || !sight_.sees(t))
                    {
                        continue;
                    }
                    v.cells[static_cast<std::size_t>(
                                (d * v.height + y) * v.width
                                + x)]
                        .field
                        = static_cast<std::uint8_t>(f.kind);
                }
            }
        }
    }
    // Pass 2: joins, from known neighbours (memory outside
    // the window).
    for (std::int32_t d = 0; d <= v.levels_below; ++d)
    {
        for (std::int32_t y = 0; y < v.height; ++y)
        {
            for (std::int32_t x = 0; x < v.width; ++x)
            {
                const std::size_t i
                    = static_cast<std::size_t>(
                        (d * v.height + y) * v.width + x);
                if (known[i] == 0)
                {
                    continue;
                }
                ViewCell &c = v.cells[i];
                std::array<
                    std::pair<std::uint16_t, std::uint16_t>,
                    4>
                    around{};
                std::array<bool, 4> is_known{};
                for (std::size_t s = 0; s < 4; ++s)
                {
                    const std::int32_t nx = x + sides[s].x;
                    const std::int32_t ny = y + sides[s].y;
                    if (nx >= 0 && ny >= 0 && nx < v.width
                        && ny < v.height)
                    {
                        const std::size_t j
                            = static_cast<std::size_t>(
                                (d * v.height + ny)
                                    * v.width
                                + nx);
                        is_known[s] = known[j] != 0;
                        around[s]
                            = {v.cells[j].terrain,
                               v.cells[j].furniture};
                    }
                    else
                    {
                        const TileAbs t{
                            v.corner.x + nx,
                            v.corner.y + ny,
                            static_cast<std::int8_t>(
                                v.corner.z - d)};
                        if (const auto r
                            = memory.at(v.grid, t))
                        {
                            is_known[s] = true;
                            around[s]
                                = {r->terrain,
                                   r->furniture};
                        }
                    }
                }
                c.masks = connections(
                    g.catalog,
                    c.terrain,
                    c.furniture,
                    around,
                    is_known);
            }
        }
    }
    // Beings in sight; items on known cells (the top one,
    // with the stack's count).
    std::set<WorldId> placed;
    for (std::int32_t d = 0; d <= v.levels_below; ++d)
    {
        for (std::int32_t y = 0; y < v.height; ++y)
        {
            for (std::int32_t x = 0; x < v.width; ++x)
            {
                const TileAbs t{
                    v.corner.x + x,
                    v.corner.y + y,
                    static_cast<std::int8_t>(
                        v.corner.z - d)};
                const bool visible = sight_.sees(t);
                bool item_done = false;
                if (visible)
                {
                    for (const Handle h :
                         g.store.at(v.grid, t))
                    {
                        const WorldId id = g.store.id(h);
                        const Location &p
                            = g.store.place(h);
                        if (p.kind != PlaceKind::grid
                            || p.cell != t)
                        {
                            continue;
                        }
                        if (const Sheet *sh
                            = g.store.get<Sheet>(h))
                        {
                            if (!placed.insert(id).second)
                            {
                                continue;
                            }
                            ViewEntity e;
                            e.id = id;
                            e.kind = static_cast<
                                std::uint16_t>(sh->species);
                            e.x = static_cast<
                                std::uint16_t>(x);
                            e.y = static_cast<
                                std::uint16_t>(y);
                            e.level = static_cast<
                                std::uint16_t>(d);
                            e.facing = p.facing;
                            const Footprint *f
                                = g.store.get<Footprint>(h);
                            e.size = f ? f->side : 1;
                            e.relation
                                = h == pc ? Relation::self
                                  : g.hostile(pc, h)
                                      ? Relation::hostile
                                  : g.store.get<ActorState>(
                                        h)
                                          && g.store.get<
                                              ActorState>(
                                              pc)
                                          && g.store.get<
                                                        ActorState>(
                                                        h)
                                                     ->faction
                                                 == g.store
                                                        .get<
                                                            ActorState>(
                                                            pc)
                                                        ->faction
                                      ? Relation::ally
                                      : Relation::neutral;
                            e.health = health_of(g, h);
                            e.pose = pose_of(g, h);
                            v.entities.push_back(e);
                        }
                        else if (
                            const Item *it
                            = g.store.get<Item>(h);
                            it && !item_done)
                        {
                            ViewItem vi;
                            vi.x = static_cast<
                                std::uint16_t>(x);
                            vi.y = static_cast<
                                std::uint16_t>(y);
                            vi.level = static_cast<
                                std::uint16_t>(d);
                            vi.kind = static_cast<
                                std::uint16_t>(it->kind);
                            vi.count = it->count;
                            v.items.push_back(vi);
                            item_done = true;
                        }
                    }
                }
                else if (
                    const auto r = memory.at(v.grid, t);
                    r && r->item != 0)
                {
                    ViewItem vi;
                    vi.x = static_cast<std::uint16_t>(x);
                    vi.y = static_cast<std::uint16_t>(y);
                    vi.level
                        = static_cast<std::uint16_t>(d);
                    vi.kind = r->item;
                    vi.count = 0;
                    v.items.push_back(vi);
                }
            }
        }
    }
    // Events: moves of beings seen, from the last view.
    auto rel = [&](TileAbs t,
                   std::int16_t &x,
                   std::int16_t &y,
                   std::int16_t &z)
    {
        x = static_cast<std::int16_t>(t.x - v.corner.x);
        y = static_cast<std::int16_t>(t.y - v.corner.y);
        z = static_cast<std::int16_t>(v.corner.z - t.z);
    };
    std::map<WorldId, std::pair<std::uint32_t, TileAbs>>
        now;
    for (const ViewEntity &e : v.entities)
    {
        const TileAbs at{
            v.corner.x + e.x,
            v.corner.y + e.y,
            static_cast<std::int8_t>(v.corner.z - e.level)};
        now[e.id] = {v.grid, at};
        const auto it = last_.find(e.id);
        if (it != last_.end() && it->second.first == v.grid
            && it->second.second != at)
        {
            ViewEvent ev;
            ev.kind = ViewEventKind::moved;
            ev.who = e.id;
            rel(it->second.second, ev.fx, ev.fy, ev.fz);
            rel(at, ev.tx, ev.ty, ev.tz);
            v.events.push_back(ev);
        }
    }
    last_ = std::move(now);
    // The game's log since the last view: what concerns the
    // player character or a being it sees.
    const WorldId me = v.player;
    auto concerns = [&](WorldId who, WorldId whom)
    {
        return who == me || whom == me
               || placed.contains(who)
               || placed.contains(whom);
    };
    auto kind_of = [&](WorldId id) -> std::uint16_t
    {
        const Handle h = g.store.find(id);
        if (const Sheet *sh = g.store.get<Sheet>(h))
        {
            return static_cast<std::uint16_t>(sh->species);
        }
        if (const Item *it = g.store.get<Item>(h))
        {
            return static_cast<std::uint16_t>(it->kind);
        }
        return 0;
    };
    auto cell_of = [&](WorldId id) -> std::optional<TileAbs>
    {
        const Handle h = g.store.find(id);
        if (!g.store.alive(h))
        {
            return std::nullopt;
        }
        const Location &p
            = g.store.place(g.store.outermost(h));
        if (p.kind != PlaceKind::grid)
        {
            return std::nullopt;
        }
        return p.cell;
    };
    if (log_seen_ > g.log_end())
    {
        log_seen_ = 0;
    }
    for (std::uint64_t n = g.log_from(log_seen_); n < g.log_end(); ++n)
    {
        const Event &e = g.log_at(n);
        if (!concerns(e.who, e.whom))
        {
            continue;
        }
        if (e.kind == EventKind::act
            || e.kind == EventKind::decided)
        {
            continue;
        }
        ViewLog l;
        l.message = static_cast<std::uint16_t>(e.kind);
        l.who_kind = kind_of(e.who);
        l.whom_kind = kind_of(e.whom);
        l.player = static_cast<std::uint8_t>(
            (e.who == me ? 1 : 0) | (e.whom == me ? 2 : 0));
        l.part = static_cast<std::int8_t>(
            std::clamp(e.part, -1, 127));
        l.what = e.what;
        l.amount = e.amount;
        if (e.kind == EventKind::refused && e.who != me)
        {
            continue;
        }
        v.log.push_back(l);
        ViewEvent ev;
        ev.who = e.who;
        ev.whom = e.whom;
        bool add = true;
        switch (e.kind)
        {
            case EventKind::attack:
                ev.kind = ViewEventKind::attacked;
                ev.what = static_cast<std::uint8_t>(
                    e.what & 0xff);
                break;
            case EventKind::hit:
                ev.kind = ViewEventKind::hit;
                ev.what = static_cast<std::uint8_t>(
                    e.what & 0xff);
                break;
            case EventKind::death:
                ev.kind = ViewEventKind::died;
                break;
            default:
                add = false;
                break;
        }
        if (!add)
        {
            continue;
        }
        if (const auto a = cell_of(e.who))
        {
            rel(*a, ev.fx, ev.fy, ev.fz);
        }
        if (const auto b
            = cell_of(e.whom != 0 ? e.whom : e.who))
        {
            rel(*b, ev.tx, ev.ty, ev.tz);
        }
        v.events.push_back(ev);
    }
    log_seen_ = g.log_end();
    // The HUD.
    if (const Pools *p = g.store.get<Pools>(pc))
    {
        v.hud.hp = {p->hp.cur, p->hp.max};
        v.hud.pdc = {p->pdc.cur, p->pdc.max};
        v.hud.stamina = {p->stamina.cur, p->stamina.max};
        v.hud.focus = {p->focus.cur, p->focus.max};
        v.hud.energy = {p->energy.cur, p->energy.max};
    }
    if (const ActorState *a = g.store.get<ActorState>(pc))
    {
        v.hud.points = std::max(0, a->points);
        v.hud.debt = std::max(0, -a->points);
        v.hud.budget = a->budget;
        v.hud.running = a->running ? 1 : 0;
        if (a->activity)
        {
            v.flags = static_cast<std::uint16_t>(
                v.flags
                | static_cast<std::uint16_t>(
                    ViewFlag::activity));
        }
    }
    const Location &here = g.store.place(pc);
    v.hud.facing = here.facing;
    v.hud.light = static_cast<std::uint8_t>(
        band_of(light_at(g, v.grid, here.cell)));
    return v;
}

} // namespace sqgame
