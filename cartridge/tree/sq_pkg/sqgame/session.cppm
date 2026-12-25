// sqgame.session: a game being played (player-app.md,
// sections 2a and 4 to 6).
//
// The world, its entities, the player character and its
// memory, and the loop: the model waits for the player
// character's act, runs everyone else, and stops again;
// no turn passes while it waits. Walks along a route and
// rests are activities that run a turn at a time until
// they end or are interrupted. Saves happen at a turn's
// boundary.

export module sqgame.session;

import std;
import sq.data;
import sqgame.catalog;
import sqgame.cartridge;
import sqgame.chance;
import sqgame.combat;
import sqgame.coords;
import sqgame.entities;
import sqgame.game;
import sqgame.inventory;
import sqgame.lists;
import sqgame.map;
import sqgame.memory;
import sqgame.play;
import sqgame.records;
import sqgame.rules;
import sqgame.save;
import sqgame.sight;
import sqgame.verbs;
import sqgame.view;

export namespace sqgame
{

/// Why an activity of the player character stopped
/// (player-app.md, section 5).
enum class Interrupt : std::uint8_t
{
    none,
    /// it ended by itself: the route walked, the rest done
    finished,
    hostile_seen,
    hurt,
    noise,
    blocked,
    /// a tap, the console, a sheet
    asked,
    /// a step refused
    refused,
    dead,
};

template <>
struct Names<Interrupt>
{
    static constexpr std::array<std::string_view, 9> all{
        "none",
        "finished",
        "hostile_seen",
        "hurt",
        "noise",
        "blocked",
        "asked",
        "refused",
        "dead"};
};

/// What the player character is doing beyond one act.
enum class Doing : std::uint8_t
{
    nothing,
    walking,
    resting,
    /// a long act of Sprint 3's (first aid)
    activity,
};

/// A route over cells the player character knows.
struct Route
{
    std::vector<TileAbs> cells;
    /// each step's cost when planned
    std::vector<std::int32_t> costs;
};

/// The answer to a player character's act.
struct Answer
{
    bool done = false;
    /// it needed more points than were left: the turn ends
    /// and it runs first in the next (ours)
    bool queued = false;
    Reason reason = Reason::none;
    std::int32_t cost = 0;
    /// what the act told (an inspection's description)
    std::string text{};
};

/// How the attack window lists the player character's
/// attacks and stances (Jesse, 2026-12-24: "Attacks and stances
/// can be rearranged and hidden (so a long game with a lot of
/// opens doesnt clutter the interface)"): their order and the
/// hidden ones, by label, kept in the save
/// (entities/attack_view.txt).
struct AttackView
{
    std::vector<std::string> order;
    std::vector<std::string> hidden;

    [[nodiscard]] std::vector<std::byte>
    write() const
    {
        std::string text;
        for (const std::string &l : order)
        {
            text += "order\t" + l + "\n";
        }
        for (const std::string &l : hidden)
        {
            text += "hidden\t" + l + "\n";
        }
        std::vector<std::byte> out(text.size());
        std::memcpy(out.data(), text.data(), text.size());
        return out;
    }

    [[nodiscard]] static AttackView
    read(std::span<const std::byte> bytes)
    {
        AttackView v;
        const std::string_view text(reinterpret_cast<const char *>(bytes.data()), bytes.size());
        std::size_t at = 0;
        while (at < text.size())
        {
            const std::size_t nl = text.find('\n', at);
            const std::string_view line = text.substr(at, nl == std::string_view::npos ? std::string_view::npos : nl - at);
            at = nl == std::string_view::npos ? text.size() : nl + 1;
            const std::size_t tab = line.find('\t');
            if (tab == std::string_view::npos)
            {
                continue;
            }
            const std::string label(line.substr(tab + 1));
            if (line.substr(0, tab) == "order")
            {
                v.order.push_back(label);
            }
            else if (line.substr(0, tab) == "hidden")
            {
                v.hidden.push_back(label);
            }
        }
        return v;
    }
};

/// The player character's life in numbers, for the death
/// screen and its export (death.md, section 2): tallied from
/// the event log as it is read, and kept in the save
/// (entities/life.bin) so a loaded game goes on counting.
struct LifeStats
{
    /// the turn the life's play began (a new game's start)
    std::int64_t born_turn = 0;
    /// the turn it died; -1 while it lives
    std::int64_t died_turn = -1;
    std::uint32_t attacks = 0;
    std::uint32_t hits = 0;
    std::uint32_t misses = 0;
    /// blows that landed on it
    std::uint32_t hit_by = 0;
    std::int64_t damage_dealt = 0;
    std::int64_t damage_taken = 0;
    std::uint32_t steps = 0;
    /// beings it killed, by species number
    std::map<std::uint32_t, std::uint32_t> kills;
    /// what killed it: its species (0: nothing living), and
    /// the last damage's type and note ("bleed")
    std::uint32_t killer_species = 0;
    std::int32_t last_damage_type = -1;
    std::string last_damage_note;

    [[nodiscard]] std::uint32_t
    total_kills() const noexcept
    {
        std::uint32_t n = 0;
        for (const auto &[species, count] : kills)
        {
            n += count;
        }
        return n;
    }

    [[nodiscard]] std::vector<std::byte>
    write() const;
    /// A save's; nothing (all zero) when it is not one.
    [[nodiscard]] static LifeStats
    read(std::span<const std::byte> bytes);
};

/// Where a new game's site lies: its corner on its grid,
/// its size in cells and its storeys (test play's place
/// and reveal, test-play.md sections 4 and 6). Empty
/// (width 0) for a game read back from a save.
struct SiteBox
{
    std::string id;
    std::uint32_t grid = 0;
    TileAbs corner{};
    std::int32_t width = 0;
    std::int32_t height = 0;
    std::int8_t low = 0;
    std::int8_t high = 0;
};

/// A game in play. It holds the map the Game points at,
/// so it is never moved: made and kept by pointer.
class Session
{
public:
    /// A new game at the campaign's starting site (the
    /// first `site` with `start`, or the one named).
    [[nodiscard]] static std::
        expected<std::unique_ptr<Session>, std::string>
        start(
            const Catalog &catalog,
            std::string_view site = {},
            std::uint64_t seed = 1);

    /// A game read back from a save.
    [[nodiscard]] static std::
        expected<std::unique_ptr<Session>, std::string>
        load(const Catalog &catalog, const Save &save);

    Session(const Session &) = delete;
    Session &
    operator=(const Session &) = delete;

    /// Write it, at a boundary (now, on this thread).
    std::expected<void, std::string>
    write(Save &save);

    /// What a write would carry, taken into the world
    /// (for a background write).
    void
    prepare_write();

    [[nodiscard]] Game &
    game() noexcept
    {
        return *game_;
    }

    [[nodiscard]] const Game &
    game() const noexcept
    {
        return *game_;
    }

    [[nodiscard]] World &
    world() noexcept
    {
        return world_;
    }

    [[nodiscard]] Memory &
    memory() noexcept
    {
        return memory_;
    }

    [[nodiscard]] Handle
    player() const;

    [[nodiscard]] WorldId
    player_id() const noexcept
    {
        return player_;
    }

    /// The player character's place.
    [[nodiscard]] Location
    where() const;

    /// The site a new game was built from.
    [[nodiscard]] const SiteBox &
    site() const noexcept
    {
        return site_;
    }

    /// Put the player character on `cell`, counted from
    /// the site's corner, its storey as the site counts
    /// them (test play's Run here); why not when it can't.
    std::expected<void, std::string>
    place_player(TileAbs cell);

    /// What loading the save changed (items.md version 2,
    /// section 12: loose items given one place), a line
    /// each.
    [[nodiscard]] const std::vector<std::string> &
    load_notes() const noexcept
    {
        return load_notes_;
    }

    /// Every cell of the site, on each of its storeys, into
    /// the player character's memory (test play's reveal);
    /// how many.
    std::int64_t
    reveal_site();

    // -- the loop -----------------------------------------

    /// The player character's turn has come and it has
    /// points: the game waits for an act.
    [[nodiscard]] bool
    waiting() const;

    [[nodiscard]] bool
    dead() const;

    /// The player character's life so far (the log read up
    /// to now first).
    [[nodiscard]] const LifeStats &
    life();

    [[nodiscard]] Doing
    doing() const noexcept
    {
        return doing_;
    }

    /// Why the last activity stopped.
    [[nodiscard]] Interrupt
    last_interrupt() const noexcept
    {
        return interrupt_;
    }

    /// The player character acts (its actor is set here).
    /// Refused: nothing spent. A step onto stairs goes on
    /// up or down (verbs.md, section 4).
    Answer
    act(Act a);

    /// Run until the player character must act, at most
    /// `turns` turns (an activity runs a turn at a time:
    /// pass 1 and call again). Returns turns passed.
    std::int32_t
    run(std::int32_t turns = 1);

    /// Walk to `goal` along a route through known cells,
    /// as an activity. False when there is no way there.
    bool
    walk_to(TileAbs goal);

    /// Rest until something happens, or `turns` pass.
    void
    rest(std::int32_t turns = 600);

    /// Stop an activity (a tap, the console, a sheet).
    void
    stop(Interrupt why = Interrupt::asked);

    /// The route to `goal` over cells the player character
    /// has seen or remembers; empty when none. A being's
    /// cell routes to the nearest cell beside it.
    [[nodiscard]] Route
    route_to(TileAbs goal) const;

    /// The route being walked.
    [[nodiscard]] const Route &
    route() const noexcept
    {
        return route_;
    }

    /// Turns since the last save.
    [[nodiscard]] std::int64_t
    turns_unsaved() const noexcept
    {
        return game_->turn - saved_turn_;
    }

    // -- the view -----------------------------------------

    ViewBuilder views;
    /// the attack window's order and hidden lines (the
    /// player's choice, saved with the game)
    AttackView attack_view;

    /// The view now: look, remember, build.
    [[nodiscard]] View
    view();

    /// Cells of the window as the UI wants them.
    void
    set_window(std::int32_t width, std::int32_t height);

private:
    Session() = default;

    void
    begin_activity(Doing d);

    /// Check the interruptions after a turn of an
    /// activity; true when it must stop.
    bool
    check_interrupts();

    /// Run the queue until the player character must act
    /// or the turn ends; true when the turn ended.
    bool
    run_queue();

    /// The next act of an activity, or nothing (stop).
    std::optional<Act>
    next_auto_act();

    void
    after_step(Handle pc, const Location &before);

    World world_;
    std::optional<Game> game_;
    Memory memory_;
    SiteBox site_;
    WorldId player_ = 0;
    std::vector<std::string> load_notes_;
    std::int64_t saved_turn_ = 0;

    // The turn in progress.
    std::vector<Handle> queue_;
    std::size_t pos_ = 0;
    bool started_ = false;
    bool pc_began_ = false;

    // An activity.
    Doing doing_ = Doing::nothing;
    Interrupt interrupt_ = Interrupt::none;
    Route route_;
    std::size_t route_at_ = 0;
    /// a climb a step onto stairs owes, when the step left
    /// no points for it: taken at the next chance
    std::int32_t pending_climb_ = -1;
    /// an act that waits for the next turn's points
    std::optional<Act> pending_act_;
    std::int32_t rest_left_ = 0;
    std::set<WorldId> hostiles_at_start_;
    std::uint64_t log_at_start_ = 0;

    // The life's numbers, and how far the log is read.
    LifeStats life_;
    std::uint64_t life_seen_ = 0;
    void
    tally();
};

/// Build a site's rows, beings and items on `g`'s map
/// (the player character is made only when `with_player`).
/// Returns the player character, or none.
std::expected<void, std::string>
check_save(
    const std::filesystem::path &path,
    std::span<const Cartridge *const> installed)
{
    auto save = Cartridge::open(path);
    if (!save.has_value())
    {
        return std::unexpected(save.error());
    }
    if (save->manifest().kind != CartridgeKind::save)
    {
        return std::unexpected(
            path.filename().string() + " is not a save");
    }
    std::vector<const Cartridge *> set(
        installed.begin(),
        installed.end());
    set.push_back(&*save);
    if (auto order = load_order(set); !order.has_value())
    {
        return std::unexpected(order.error());
    }
    return {};
}

std::expected<Handle, std::string>
build_site(
    Game &g,
    World &world,
    const Record &site,
    bool with_player);

/// Whether the save at `path` can be loaded with the
/// installed cartridges: its exact versions against theirs
/// (save-format.md, section 6). Why not, when it can't.
[[nodiscard]] std::expected<void, std::string>
check_save(
    const std::filesystem::path &path,
    std::span<const Cartridge *const> installed);

/// The heading (0 to 7) from a cell to a neighbour, or -1.
[[nodiscard]] std::int32_t
heading_to(TileAbs from, TileAbs to) noexcept;

} // namespace sqgame

namespace sqgame
{

namespace
{

using sq::data::JsonValue;

std::int64_t
int_at(
    const JsonValue *v,
    std::string_view key,
    std::int64_t fallback = 0)
{
    if (v == nullptr)
    {
        return fallback;
    }
    const JsonValue *x = v->find(key);
    if (x == nullptr)
    {
        return fallback;
    }
    if (const auto *s = x->signed_integer_if())
    {
        return *s;
    }
    if (const auto *u = x->unsigned_integer_if())
    {
        return static_cast<std::int64_t>(*u);
    }
    return fallback;
}

std::string
text_at(const JsonValue *v, std::string_view key)
{
    if (v == nullptr)
    {
        return {};
    }
    const JsonValue *x = v->find(key);
    if (x == nullptr || x->string_if() == nullptr)
    {
        return {};
    }
    return *x->string_if();
}

std::span<const JsonValue>
list_at(const JsonValue *v, std::string_view key)
{
    if (v == nullptr)
    {
        return {};
    }
    const JsonValue *x = v->find(key);
    if (x == nullptr || x->array_if() == nullptr)
    {
        return {};
    }
    return *x->array_if();
}

std::int64_t
int_of(const JsonValue &v)
{
    if (const auto *s = v.signed_integer_if())
    {
        return *s;
    }
    if (const auto *u = v.unsigned_integer_if())
    {
        return static_cast<std::int64_t>(*u);
    }
    return 0;
}

/// [x, y, z] from a corner.
TileAbs
at_of(const JsonValue *v, TileAbs corner)
{
    const auto xs = list_at(v, "at");
    const std::int64_t x
        = xs.size() > 0 ? int_of(xs[0]) : 0;
    const std::int64_t y
        = xs.size() > 1 ? int_of(xs[1]) : 0;
    const std::int64_t z
        = xs.size() > 2 ? int_of(xs[2]) : 0;
    return TileAbs{
        corner.x + static_cast<std::int32_t>(x),
        corner.y + static_cast<std::int32_t>(y),
        static_cast<std::int8_t>(corner.z + z)};
}

void
put_u64(std::vector<std::byte> &out, std::uint64_t v)
{
    for (int i = 0; i < 8; ++i)
    {
        out.push_back(
            static_cast<std::byte>((v >> (8 * i)) & 0xff));
    }
}

std::uint64_t
get_u64(
    std::span<const std::byte> b,
    std::size_t &at,
    bool &ok)
{
    if (at + 8 > b.size())
    {
        ok = false;
        return 0;
    }
    std::uint64_t v = 0;
    for (int i = 0; i < 8; ++i)
    {
        v |= std::uint64_t{std::to_integer<std::uint8_t>(
                 b[at++])}
             << (8 * i);
    }
    return v;
}

constexpr std::uint64_t game_magic
    = 0x31454d4147515351ULL; // "QSQGAME1"
constexpr std::uint64_t life_magic
    = 0x3146494c47515351ULL; // "QSQGLIF1"

/// The bytes of the session's own state
/// (entities/game.bin): the clock, the random stream, the
/// player character, and the damaged cells' SDC.
std::vector<std::byte>
game_bytes(const Game &g, WorldId player)
{
    std::vector<std::byte> b;
    put_u64(b, game_magic);
    put_u64(b, static_cast<std::uint64_t>(g.turn));
    const auto [state, inc] = g.rng.raw();
    put_u64(b, state);
    put_u64(b, inc);
    put_u64(b, player);
    put_u64(b, g.cell_sdc.size());
    for (const auto &[k, sdc] : g.cell_sdc)
    {
        put_u64(b, k.first);
        put_u64(b, static_cast<std::uint32_t>(k.second.x));
        put_u64(b, static_cast<std::uint32_t>(k.second.y));
        put_u64(b, static_cast<std::uint8_t>(k.second.z));
        put_u64(b, static_cast<std::uint32_t>(sdc));
    }
    return b;
}

/// The move cost of a remembered cell (0: not walkable).
std::int32_t
known_cost(const Catalog &c, const Remembered &r)
{
    if (r.terrain == 0)
    {
        return 0;
    }
    const TileResist &t = c.terrain(r.terrain);
    if (t.move_cost <= 0)
    {
        return 0;
    }
    std::int32_t cost = t.move_cost;
    if (r.furniture != 0)
    {
        cost += c.furniture(r.furniture).move_cost;
    }
    return cost;
}

} // namespace

std::int32_t
heading_to(TileAbs from, TileAbs to) noexcept
{
    const Delta d = to - from;
    for (std::int32_t h = 0; h < 8; ++h)
    {
        if (headings[static_cast<std::size_t>(h)]
                == Delta{d.x, d.y, 0}
            && d.z == 0)
        {
            return h;
        }
    }
    return -1;
}

std::expected<Handle, std::string>
build_site(
    Game &g,
    World &world,
    const Record &site,
    bool with_player)
{
    const Content &content = g.catalog.content();
    const std::string world_id(site.text("world"));
    const Record *w = content.find("world", world_id);
    if (w == nullptr)
    {
        return std::unexpected(
            "site " + site.full_id + ": no world "
            + world_id);
    }
    Grid *grid = nullptr;
    for (const Grid *gr : world.map.grids())
    {
        if (gr->record() == w->full_id)
        {
            grid = world.map.grid(gr->number());
        }
    }
    if (grid == nullptr)
    {
        auto made = world.map.make_grid(*w, content);
        if (!made.has_value())
        {
            return std::unexpected(made.error());
        }
        grid = *made;
    }
    const auto at = list_at(&site.fields, "at");
    const TileAbs corner{
        static_cast<std::int32_t>(
            at.size() > 0 ? int_of(at[0]) : 0),
        static_cast<std::int32_t>(
            at.size() > 1 ? int_of(at[1]) : 0),
        0};
    struct Brush
    {
        std::uint32_t terrain = 0;
        std::uint32_t furniture = 0;
        std::uint8_t light = 0;
    };
    std::map<char, Brush> palette;
    for (const JsonValue &p :
         list_at(&site.fields, "palette"))
    {
        const std::string sym = text_at(&p, "symbol");
        if (sym.size() != 1)
        {
            return std::unexpected(
                "site " + site.full_id
                + ": a palette symbol is one character");
        }
        Brush b;
        if (const std::string t = text_at(&p, "terrain");
            !t.empty())
        {
            b.terrain = content.number("terrain", t);
        }
        if (const std::string f = text_at(&p, "furniture");
            !f.empty())
        {
            b.furniture = content.number("furniture", f);
        }
        b.light = static_cast<std::uint8_t>(
            std::clamp<std::int64_t>(
                int_at(&p, "light"),
                0,
                255));
        palette[sym[0]] = b;
    }
    for (const JsonValue &level :
         list_at(&site.fields, "levels"))
    {
        const auto z
            = static_cast<std::int8_t>(int_at(&level, "z"));
        std::int32_t y = 0;
        for (const JsonValue &row : list_at(&level, "rows"))
        {
            const std::string *text = row.string_if();
            if (text == nullptr)
            {
                continue;
            }
            for (std::size_t x = 0; x < text->size(); ++x)
            {
                const char ch = (*text)[x];
                if (ch == ' ')
                {
                    continue;
                }
                const auto it = palette.find(ch);
                if (it == palette.end())
                {
                    return std::unexpected(
                        std::format(
                            "site {}: '{}' is not in its "
                            "palette",
                            site.full_id,
                            ch));
                }
                const TileAbs t{
                    corner.x + static_cast<std::int32_t>(x),
                    corner.y + y,
                    z};
                const Brush &b = it->second;
                if (b.terrain != 0)
                {
                    g.set_cell(
                        grid->number(),
                        t,
                        b.terrain,
                        b.furniture);
                }
                Cell c = grid->at(t);
                c.light = b.light;
                if (b.terrain == 0 && b.furniture != 0)
                {
                    c.furniture
                        = static_cast<std::uint16_t>(
                            b.furniture);
                }
                grid->set(t, c);
            }
            ++y;
        }
    }
    Handle pc;
    if (with_player)
    {
        if (const JsonValue *p = site.field("player");
            p != nullptr && p->object_if() != nullptr)
        {
            const std::uint32_t species = content.number(
                "species",
                text_at(p, "species"));
            pc = g.spawn(
                species,
                on_grid(grid->number(), at_of(p, corner)),
                static_cast<std::uint16_t>(
                    int_at(p, "faction", 1)),
                false);
            if (ActorState *st
                = g.store.get<ActorState>(pc))
            {
                st->controller = Controller::player;
            }
            g.store.remove<SimpleMind>(pc);
            for (const JsonValue &i : list_at(p, "items"))
            {
                const std::string place
                    = text_at(&i, "place");
                const PlaceKind how
                    = place == "worn" ? PlaceKind::worn
                      : place == "wielded"
                          ? PlaceKind::wielded
                          : PlaceKind::carried;
                (void)g.spawn_item(
                    content.number(
                        "item",
                        text_at(&i, "item")),
                    held(how, g.store.id(pc)),
                    static_cast<std::uint32_t>(
                        std::max<std::int64_t>(
                            1,
                            int_at(&i, "count", 1))));
            }
        }
    }
    for (const JsonValue &b :
         list_at(&site.fields, "beings"))
    {
        const JsonValue *agent = b.find("agent");
        (void)g.spawn(
            content.number(
                "species",
                text_at(&b, "species")),
            on_grid(grid->number(), at_of(&b, corner)),
            static_cast<std::uint16_t>(
                int_at(&b, "faction", 2)),
            agent != nullptr
                && agent->boolean_if() != nullptr
                && *agent->boolean_if());
    }
    for (const JsonValue &i :
         list_at(&site.fields, "items"))
    {
        (void)g.spawn_item(
            content.number("item", text_at(&i, "item")),
            on_grid(grid->number(), at_of(&i, corner)),
            static_cast<std::uint32_t>(
                std::max<std::int64_t>(
                    1,
                    int_at(&i, "count", 1))));
    }
    return pc;
}

std::expected<std::unique_ptr<Session>, std::string>
Session::start(
    const Catalog &catalog,
    std::string_view site,
    std::uint64_t seed)
{
    const Content &content = catalog.content();
    const Record *where = nullptr;
    for (const Record &r : content.records("site"))
    {
        if (site.empty()
                ? r.flag("start")
                : (r.full_id == site || r.id == site))
        {
            where = &r;
            break;
        }
    }
    if (where == nullptr)
    {
        return std::unexpected(
            site.empty() ? std::string(
                               "no starting site in the "
                               "loaded cartridges")
                         : "no site " + std::string(site));
    }
    std::unique_ptr<Session> s(new Session());
    s->world_.content = &content;
    s->game_.emplace(catalog, s->world_.map, seed);
    s->game_->tracing = false;
    auto pc
        = build_site(*s->game_, s->world_, *where, true);
    if (!pc.has_value())
    {
        return std::unexpected(pc.error());
    }
    // A site's "carried" things go where they fit.
    settle_loose(*s->game_);
    if (!s->game_->store.alive(*pc))
    {
        return std::unexpected(
            "site " + where->full_id
            + " has no player character");
    }
    s->player_ = s->game_->store.id(*pc);
    // The site's box: its corner, its widest row, its rows
    // and its storeys.
    {
        SiteBox &box = s->site_;
        box.id = where->full_id;
        box.grid = s->game_->store.place(*pc).grid;
        const auto at = list_at(&where->fields, "at");
        box.corner = TileAbs{
            static_cast<std::int32_t>(
                at.size() > 0 ? int_of(at[0]) : 0),
            static_cast<std::int32_t>(
                at.size() > 1 ? int_of(at[1]) : 0),
            0};
        bool first = true;
        for (const JsonValue &level :
             list_at(&where->fields, "levels"))
        {
            const auto z = static_cast<std::int8_t>(
                int_at(&level, "z"));
            box.low = first ? z : std::min(box.low, z);
            box.high = first ? z : std::max(box.high, z);
            first = false;
            const auto rows = list_at(&level, "rows");
            box.height = std::max(
                box.height,
                static_cast<std::int32_t>(rows.size()));
            for (const JsonValue &row : rows)
            {
                if (const std::string *t = row.string_if())
                {
                    box.width = std::max(
                        box.width,
                        static_cast<std::int32_t>(t->size()));
                }
            }
        }
    }
    // Morning on the first day: 8:00 (ours).
    s->game_->turn = 8 * 3600;
    s->saved_turn_ = s->game_->turn;
    s->views.reset(*s->game_);
    s->life_.born_turn = s->game_->turn;
    s->life_seen_ = s->game_->log_end();
    return s;
}

std::expected<void, std::string>
Session::place_player(TileAbs cell)
{
    Game &g = *game_;
    const Handle pc = player();
    if (!g.store.alive(pc))
    {
        return std::unexpected("there is no player character");
    }
    if (site_.width == 0)
    {
        return std::unexpected("this game has no site to count from");
    }
    if (cell.x < 0 || cell.y < 0 || cell.x >= site_.width
        || cell.y >= site_.height || cell.z < site_.low
        || cell.z > site_.high)
    {
        return std::unexpected(std::format(
            "{} {} {} is outside {} ({} by {}, storeys {} to {})",
            cell.x,
            cell.y,
            cell.z,
            site_.id,
            site_.width,
            site_.height,
            site_.low,
            site_.high));
    }
    const TileAbs at{
        site_.corner.x + cell.x,
        site_.corner.y + cell.y,
        static_cast<std::int8_t>(site_.corner.z + cell.z)};
    if (g.store.move(pc, on_grid(site_.grid, at))
        != MoveError::none)
    {
        return std::unexpected(std::format(
            "the player character can't be put on {} {} {}",
            cell.x,
            cell.y,
            cell.z));
    }
    views.reset(g);
    return {};
}

std::int64_t
Session::reveal_site()
{
    std::int64_t n = 0;
    for (std::int32_t z = site_.low; z <= site_.high; ++z)
    {
        for (std::int32_t y = 0; y < site_.height; ++y)
        {
            for (std::int32_t x = 0; x < site_.width; ++x)
            {
                const TileAbs t{
                    site_.corner.x + x,
                    site_.corner.y + y,
                    static_cast<std::int8_t>(site_.corner.z + z)};
                memory_.remember(
                    site_.grid,
                    t,
                    as_remembered(*game_, site_.grid, t));
                ++n;
            }
        }
    }
    return n;
}

std::expected<std::unique_ptr<Session>, std::string>
Session::load(const Catalog &catalog, const Save &save)
{
    auto w = save.load(catalog.content());
    if (!w.has_value())
    {
        return std::unexpected(w.error());
    }
    std::unique_ptr<Session> s(new Session());
    s->world_ = std::move(*w);
    s->game_.emplace(catalog, s->world_.map, 1);
    s->game_->tracing = false;
    Game &g = *s->game_;
    const auto store
        = s->world_.blobs.find("entities/store.bin");
    if (store == s->world_.blobs.end())
    {
        return std::unexpected("the save has no entities");
    }
    auto read = Store::read(store->second);
    if (!read.has_value())
    {
        return std::unexpected("entities: " + read.error());
    }
    g.store = std::move(*read);
    // Version 1's loose items: one place each (items.md
    // version 2, section 12).
    settle_loose(g, &s->load_notes_);
    const auto state
        = s->world_.blobs.find("entities/game.bin");
    if (state == s->world_.blobs.end())
    {
        return std::unexpected(
            "the save has no game state");
    }
    {
        const auto &b = state->second;
        std::size_t at = 0;
        bool ok = true;
        if (get_u64(b, at, ok) != game_magic)
        {
            return std::unexpected(
                "entities/game.bin: not the game's state");
        }
        g.turn
            = static_cast<std::int64_t>(get_u64(b, at, ok));
        const std::uint64_t st = get_u64(b, at, ok);
        const std::uint64_t inc = get_u64(b, at, ok);
        g.rng.set_raw(st, inc);
        s->player_ = get_u64(b, at, ok);
        const std::uint64_t n = get_u64(b, at, ok);
        for (std::uint64_t i = 0; i < n && ok; ++i)
        {
            const auto grid = static_cast<std::uint32_t>(
                get_u64(b, at, ok));
            const auto x = static_cast<std::int32_t>(
                static_cast<std::uint32_t>(
                    get_u64(b, at, ok)));
            const auto y = static_cast<std::int32_t>(
                static_cast<std::uint32_t>(
                    get_u64(b, at, ok)));
            const auto z = static_cast<std::int8_t>(
                static_cast<std::uint8_t>(
                    get_u64(b, at, ok)));
            const auto sdc = static_cast<std::int32_t>(
                static_cast<std::uint32_t>(
                    get_u64(b, at, ok)));
            g.cell_sdc[{grid, TileAbs{x, y, z}}] = sdc;
        }
        if (!ok || at != b.size())
        {
            return std::unexpected(
                "entities/game.bin: cut short");
        }
    }
    for (const auto &[path, bytes] : s->world_.blobs)
    {
        if (path.starts_with("state/memory/"))
        {
            if (auto r = s->memory_.read_region(bytes);
                !r.has_value())
            {
                return std::unexpected(
                    path + ": " + r.error());
            }
        }
    }
    (void)s->memory_.take_changed();
    if (const auto av = s->world_.blobs.find("entities/attack_view.txt");
        av != s->world_.blobs.end())
    {
        s->attack_view = AttackView::read(av->second);
    }
    if (const auto life = s->world_.blobs.find("entities/life.bin");
        life != s->world_.blobs.end())
    {
        s->life_ = LifeStats::read(life->second);
    }
    else
    {
        // A save from before the life was counted: from now.
        s->life_.born_turn = g.turn;
    }
    s->world_.blobs.clear();
    if (!g.store.alive(g.store.find(s->player_)))
    {
        return std::unexpected(
            "the save's player character is missing");
    }
    s->saved_turn_ = g.turn;
    s->views.reset(g);
    s->life_seen_ = g.log_end();
    return s;
}

void
Session::prepare_write()
{
    Game &g = *game_;
    world_.blobs["entities/store.bin"] = g.store.write();
    tally();
    world_.blobs["entities/life.bin"] = life_.write();
    world_.blobs["entities/attack_view.txt"] = attack_view.write();
    world_.blobs["entities/game.bin"]
        = game_bytes(g, player_);
    for (const auto &[grid, rx, ry] :
         memory_.take_changed())
    {
        world_.blobs[std::format(
            "state/memory/{}/{}.{}.bin",
            grid,
            rx,
            ry)] = memory_.write_region(grid, rx, ry);
    }
    const Location p = where();
    world_.player_grid = p.grid;
    world_.player = p.cell;
    world_.turns.clock.set(g.turn);
    saved_turn_ = g.turn;
}

std::expected<void, std::string>
Session::write(Save &save)
{
    prepare_write();
    return save.write_now(world_);
}

Handle
Session::player() const
{
    return game_->store.find(player_);
}

Location
Session::where() const
{
    const Handle pc = player();
    if (!game_->store.alive(pc))
    {
        return {};
    }
    return game_->store.place(game_->store.outermost(pc));
}

bool
Session::dead() const
{
    return !game_->is_living(player());
}

const LifeStats &
Session::life()
{
    tally();
    return life_;
}

void
Session::tally()
{
    const Game &g = *game_;
    const WorldId me = player_;
    const auto species = [&g](WorldId id) -> std::uint32_t
    {
        const Sheet *s = g.store.get<Sheet>(g.store.find(id));
        return s != nullptr ? s->species : 0;
    };
    for (std::uint64_t n = g.log_from(life_seen_); n < g.log_end(); ++n)
    {
        const Event &e = g.log_at(n);
        switch (e.kind)
        {
            case EventKind::act:
                if (e.who == me
                    && e.what == static_cast<std::int32_t>(Verb::move))
                {
                    ++life_.steps;
                }
                break;
            case EventKind::attack:
                life_.attacks += e.who == me ? 1U : 0U;
                break;
            case EventKind::hit:
                life_.hits += e.who == me ? 1U : 0U;
                life_.hit_by += e.whom == me ? 1U : 0U;
                break;
            case EventKind::miss:
                life_.misses += e.who == me ? 1U : 0U;
                break;
            case EventKind::damage:
                if (e.who == me && e.whom != me)
                {
                    life_.damage_dealt += e.amount;
                }
                if (e.whom == me)
                {
                    life_.damage_taken += e.amount;
                    life_.last_damage_type = e.what;
                    life_.last_damage_note = e.note;
                    life_.killer_species = e.who != 0 && e.who != me ? species(e.who) : 0;
                }
                break;
            case EventKind::death:
                // who died, whom killed it
                if (e.whom == me && e.who != me)
                {
                    ++life_.kills[species(e.who)];
                }
                if (e.who == me && life_.died_turn < 0)
                {
                    life_.died_turn = e.turn;
                    if (e.whom != 0 && e.whom != me)
                    {
                        life_.killer_species = species(e.whom);
                    }
                }
                break;
            default:
                break;
        }
    }
    life_seen_ = g.log_end();
}

std::vector<std::byte>
LifeStats::write() const
{
    std::vector<std::byte> b;
    put_u64(b, life_magic);
    for (const std::int64_t v :
         {born_turn,
          died_turn,
          std::int64_t{attacks},
          std::int64_t{hits},
          std::int64_t{misses},
          std::int64_t{hit_by},
          damage_dealt,
          damage_taken,
          std::int64_t{steps},
          std::int64_t{killer_species},
          std::int64_t{last_damage_type}})
    {
        put_u64(b, static_cast<std::uint64_t>(v));
    }
    put_u64(b, kills.size());
    for (const auto &[s, n] : kills)
    {
        put_u64(b, s);
        put_u64(b, n);
    }
    put_u64(b, last_damage_note.size());
    for (const char c : last_damage_note)
    {
        b.push_back(static_cast<std::byte>(c));
    }
    return b;
}

LifeStats
LifeStats::read(std::span<const std::byte> bytes)
{
    std::size_t at = 0;
    bool ok = true;
    if (get_u64(bytes, at, ok) != life_magic || !ok)
    {
        return {};
    }
    LifeStats l;
    std::array<std::int64_t, 11> v{};
    for (std::int64_t &x : v)
    {
        x = static_cast<std::int64_t>(get_u64(bytes, at, ok));
    }
    l.born_turn = v[0];
    l.died_turn = v[1];
    l.attacks = static_cast<std::uint32_t>(v[2]);
    l.hits = static_cast<std::uint32_t>(v[3]);
    l.misses = static_cast<std::uint32_t>(v[4]);
    l.hit_by = static_cast<std::uint32_t>(v[5]);
    l.damage_dealt = v[6];
    l.damage_taken = v[7];
    l.steps = static_cast<std::uint32_t>(v[8]);
    l.killer_species = static_cast<std::uint32_t>(v[9]);
    l.last_damage_type = static_cast<std::int32_t>(v[10]);
    const std::uint64_t kinds = get_u64(bytes, at, ok);
    for (std::uint64_t i = 0; ok && i < kinds && i < 4096; ++i)
    {
        const auto s = static_cast<std::uint32_t>(get_u64(bytes, at, ok));
        const auto n = static_cast<std::uint32_t>(get_u64(bytes, at, ok));
        if (ok)
        {
            l.kills[s] = n;
        }
    }
    const std::uint64_t note = get_u64(bytes, at, ok);
    if (ok && note <= 256 && at + note <= bytes.size())
    {
        for (std::uint64_t i = 0; i < note; ++i)
        {
            l.last_damage_note.push_back(
                static_cast<char>(std::to_integer<std::uint8_t>(bytes[at++])));
        }
    }
    return ok ? l : LifeStats{};
}

bool
Session::waiting() const
{
    if (dead() || doing_ != Doing::nothing)
    {
        return false;
    }
    if (!started_ || pos_ >= queue_.size()
        || queue_[pos_] != player())
    {
        return false;
    }
    const ActorState *st
        = game_->store.get<ActorState>(player());
    return st != nullptr && st->points > 0 && !st->activity
           && game_->can_act(player());
}

void
Session::after_step(Handle pc, const Location &before)
{
    // A step onto stairs goes on up; onto the top of a
    // stairwell, down (verbs.md: "A move or bump onto a
    // stairwell should move the one up or down").
    Game &g = *game_;
    const Location now = g.store.place(pc);
    if (now.kind != PlaceKind::grid
        || now.cell.z != before.cell.z
        || now.grid != before.grid)
    {
        return;
    }
    const Cell here = g.cell(now.grid, now.cell);
    const TileAbs below{
        now.cell.x,
        now.cell.y,
        static_cast<std::int8_t>(now.cell.z - 1)};
    std::int32_t h = -1;
    if (g.terrain_of(here).climbs)
    {
        h = 8;
    }
    else if (g.terrain_of(g.cell(now.grid, below)).climbs)
    {
        h = 9;
    }
    if (h < 0)
    {
        return;
    }
    Act v;
    v.verb = Verb::move;
    v.actor = player_;
    v.param = h;
    const ActCheck c = can(g, v);
    if (c.ok())
    {
        (void)submit(g, v);
    }
    else if (c.reason == Reason::not_enough_points)
    {
        pending_climb_ = h;
    }
}

Answer
Session::act(Act a)
{
    Answer out;
    Game &g = *game_;
    const Handle pc = player();
    a.actor = player_;
    if (!waiting())
    {
        out.reason = dead() ? Reason::incapacitated
                            : Reason::top_of_turn_only;
        return out;
    }
    const Location before = g.store.place(pc);
    const ActCheck check = can(g, a);
    if (!check.ok()
        && check.reason == Reason::not_enough_points)
    {
        // Would it pass with a whole turn's points? Then
        // the turn ends here and it runs first in the next:
        // the points left are lost either way (no carry
        // over).
        ActorState *st = g.store.get<ActorState>(pc);
        const std::int32_t left = st->points;
        st->points = g.budget(pc);
        const bool next_turn = can(g, a).ok();
        st->points = left;
        if (next_turn)
        {
            pending_act_ = a;
            Act w;
            w.verb = Verb::wait;
            w.actor = player_;
            (void)submit(g, w);
            out.queued = true;
            return out;
        }
    }
    const Result r = submit(g, a);
    if (r.refused)
    {
        out.reason = r.reason;
        return out;
    }
    out.done = true;
    out.cost = r.cost;
    out.text = r.text;
    if (a.verb == Verb::move && a.param >= 0 && a.param < 8)
    {
        after_step(pc, before);
    }
    if (const ActorState *st = g.store.get<ActorState>(pc);
        st != nullptr && st->activity)
    {
        begin_activity(Doing::activity);
    }
    return out;
}

void
Session::begin_activity(Doing d)
{
    Game &g = *game_;
    doing_ = d;
    interrupt_ = Interrupt::none;
    hostiles_at_start_.clear();
    const Handle pc = player();
    const Viewer v = viewer_of(g, pc);
    const std::int32_t side = 2 * std::max(1, v.range) + 1;
    const Sight s = look(g, v, side, side);
    for (const Handle h : g.store.with<ActorState>())
    {
        if (h != pc && g.hostile(pc, h))
        {
            const Location &p = g.store.place(h);
            if (p.kind == PlaceKind::grid
                && p.grid == v.grid && s.sees(p.cell))
            {
                hostiles_at_start_.insert(g.store.id(h));
            }
        }
    }
    log_at_start_ = g.log_end();
}

void
Session::stop(Interrupt why)
{
    if (doing_ == Doing::nothing)
    {
        return;
    }
    if (doing_ == Doing::activity)
    {
        cancel_activity(*game_, player());
    }
    doing_ = Doing::nothing;
    interrupt_ = why;
    route_ = {};
    route_at_ = 0;
    rest_left_ = 0;
}

bool
Session::check_interrupts()
{
    Game &g = *game_;
    const Handle pc = player();
    if (dead())
    {
        stop(Interrupt::dead);
        return true;
    }
    // A hostile that was not in sight when it started.
    const Viewer v = viewer_of(g, pc);
    const std::int32_t side = 2 * std::max(1, v.range) + 1;
    const Sight s = look(g, v, side, side);
    for (const Handle h : g.store.with<ActorState>())
    {
        if (h == pc || !g.hostile(pc, h))
        {
            continue;
        }
        const Location &p = g.store.place(h);
        if (p.kind == PlaceKind::grid && p.grid == v.grid
            && s.sees(p.cell)
            && !hostiles_at_start_.contains(g.store.id(h)))
        {
            stop(Interrupt::hostile_seen);
            return true;
        }
    }
    // Hurt: damage to it since the activity started, other
    // than a condition's own ticking.
    for (std::uint64_t i = g.log_from(log_at_start_);
         i < g.log_end();
         ++i)
    {
        const Event &e = g.log_at(i);
        if (e.whom == player_
            && (e.kind == EventKind::damage
                || e.kind == EventKind::hit))
        {
            stop(Interrupt::hurt);
            return true;
        }
    }
    log_at_start_ = g.log_end();
    return false;
}

std::optional<Act>
Session::next_auto_act()
{
    Game &g = *game_;
    const Handle pc = player();
    if (doing_ == Doing::walking)
    {
        if (route_at_ >= route_.cells.size())
        {
            stop(Interrupt::finished);
            return std::nullopt;
        }
        const TileAbs next = route_.cells[route_at_];
        const Location here = g.store.place(pc);
        const std::int32_t h = heading_to(here.cell, next);
        if (h < 0)
        {
            stop(Interrupt::blocked);
            return std::nullopt;
        }
        const Step st = step_to(
            g,
            pc,
            h,
            g.store.get<ActorState>(pc)->running);
        // Blocked, or the cell's cost changed since planned
        // (ignoring the diagonal pairing, which the plan
        // doesn't know).
        const std::int32_t planned
            = route_.costs[route_at_];
        if (!st.to
            || (st.cost != planned && st.cost != planned * 2
                && st.cost * 2 != planned))
        {
            stop(Interrupt::blocked);
            return std::nullopt;
        }
        Act a;
        a.verb = Verb::move;
        a.actor = player_;
        a.param = h;
        a.param2
            = g.store.get<ActorState>(pc)->running ? 1 : 0;
        return a;
    }
    if (doing_ == Doing::resting)
    {
        if (rest_left_-- <= 0)
        {
            stop(Interrupt::finished);
            return std::nullopt;
        }
        Act a;
        a.verb = Verb::wait;
        a.actor = player_;
        return a;
    }
    return std::nullopt;
}

bool
Session::run_queue()
{
    Game &g = *game_;
    if (!started_)
    {
        queue_ = queue(g);
        pos_ = 0;
        started_ = true;
        pc_began_ = false;
    }
    TurnReport report;
    const Handle pc = player();
    while (pos_ < queue_.size())
    {
        const Handle h = queue_[pos_];
        if (h != pc)
        {
            actor_turn(g, h, {}, report);
            ++pos_;
            continue;
        }
        if (!pc_began_)
        {
            pc_began_ = true;
            tick_conditions(g, h);
            if (!g.is_living(h))
            {
                ++pos_;
                continue;
            }
            begin_turn(g, h);
            if (doing_ == Doing::activity
                && !g.store.get<ActorState>(h)->activity)
            {
                stop(Interrupt::finished);
            }
        }
        const ActorState *st = g.store.get<ActorState>(h);
        if (st == nullptr || st->points <= 0 || st->activity
            || !g.can_act(h))
        {
            ++pos_;
            continue;
        }
        if (pending_act_)
        {
            const Act a = *std::exchange(
                pending_act_,
                std::nullopt);
            const Location before = g.store.place(h);
            if (!submit(g, a).refused
                && a.verb == Verb::move && a.param >= 0
                && a.param < 8)
            {
                after_step(h, before);
            }
            continue;
        }
        if (pending_climb_ >= 0)
        {
            Act v;
            v.verb = Verb::move;
            v.actor = player_;
            v.param = std::exchange(pending_climb_, -1);
            (void)submit(g, v);
            continue;
        }
        if (doing_ == Doing::walking
            || doing_ == Doing::resting)
        {
            const auto a = next_auto_act();
            if (!a)
            {
                return false;
            }
            const Location before = g.store.place(h);
            const Result r = submit(g, *a);
            if (r.refused)
            {
                stop(Interrupt::refused);
                return false;
            }
            if (a->verb == Verb::move)
            {
                ++route_at_;
                if (route_at_ >= route_.cells.size())
                {
                    after_step(h, before);
                }
            }
            if (a->verb == Verb::wait)
            {
                ++pos_;
            }
            continue;
        }
        // The player character must act.
        return false;
    }
    end_turn(g);
    started_ = false;
    return true;
}

std::int32_t
Session::run(std::int32_t turns)
{
    // At most this many turn ends in one call, whatever
    // happens (an incapacitated character's turns pass
    // with nobody to ask).
    constexpr std::int32_t guard = 10000;
    std::int32_t passed = 0;
    while (passed < guard)
    {
        if (dead())
        {
            stop(Interrupt::dead);
            return passed;
        }
        if (!run_queue())
        {
            if (waiting())
            {
                return passed;
            }
            // A walk or rest stopped inside the queue: run
            // on to the player character's act.
            continue;
        }
        ++passed;
        if (doing_ != Doing::nothing)
        {
            if (check_interrupts())
            {
                continue;
            }
            if (passed >= std::max(1, turns))
            {
                return passed;
            }
        }
    }
    return passed;
}

Route
Session::route_to(TileAbs goal) const
{
    Route out;
    const Game &g = *game_;
    const Location here = where();
    if (here.kind != PlaceKind::grid
        || goal.z != here.cell.z)
    {
        return out;
    }
    const std::uint32_t grid = here.grid;
    const TileAbs start = here.cell;
    auto cost_of = [&](TileAbs t) -> std::int32_t
    {
        const auto r = memory_.at(grid, t);
        if (!r)
        {
            return 0;
        }
        return known_cost(g.catalog, *r);
    };
    auto stairs = [&](TileAbs t)
    {
        const auto r = memory_.at(grid, t);
        if (!r || r->terrain == 0)
        {
            return false;
        }
        if (g.catalog.terrain(r->terrain).climbs)
        {
            return true;
        }
        const auto below = memory_.at(
            grid,
            TileAbs{
                t.x,
                t.y,
                static_cast<std::int8_t>(t.z - 1)});
        const Cell b = g.cell(
            grid,
            TileAbs{
                t.x,
                t.y,
                static_cast<std::int8_t>(t.z - 1)});
        return (below && below->terrain != 0
                && g.catalog.terrain(below->terrain).climbs)
               || g.terrain_of(b).climbs;
    };
    auto beings_at = [&](TileAbs t)
    {
        for (const Handle h : g.store.at(grid, t))
        {
            if (g.is_living(h) && g.store.id(h) != player_)
            {
                return true;
            }
        }
        return false;
    };
    // A being's cell: the nearest known cell beside it.
    std::set<TileAbs> goals;
    if (beings_at(goal) || cost_of(goal) <= 0)
    {
        for (const Delta d : headings)
        {
            const TileAbs n = goal + d;
            if (cost_of(n) > 0 && !beings_at(n))
            {
                goals.insert(n);
            }
        }
    }
    else
    {
        goals.insert(goal);
    }
    if (goals.empty())
    {
        return out;
    }
    if (goals.contains(start))
    {
        return out;
    }
    // A*: a straight step 2, a diagonal 3 (the alternating
    // rule's average), times the cell's cost per hundred.
    auto heuristic = [&](TileAbs t)
    {
        std::int32_t best
            = std::numeric_limits<std::int32_t>::max();
        for (const TileAbs gl : goals)
        {
            const std::int32_t dx = std::abs(gl.x - t.x);
            const std::int32_t dy = std::abs(gl.y - t.y);
            best = std::min(
                best,
                2 * std::max(dx, dy) + std::min(dx, dy));
        }
        return best;
    };
    using Node = std::pair<std::int32_t, TileAbs>;
    std::priority_queue<
        Node,
        std::vector<Node>,
        std::greater<>>
        open;
    std::map<TileAbs, std::int32_t> best;
    std::map<TileAbs, TileAbs> from;
    open.push({heuristic(start), start});
    best[start] = 0;
    std::optional<TileAbs> found;
    std::int32_t expanded = 0;
    while (!open.empty() && expanded < 20000)
    {
        const auto [f, t] = open.top();
        open.pop();
        if (goals.contains(t))
        {
            found = t;
            break;
        }
        ++expanded;
        const std::int32_t gcost = best[t];
        if (f - heuristic(t) > gcost)
        {
            continue;
        }
        for (std::int32_t h = 0; h < 8; ++h)
        {
            const TileAbs n
                = t + headings[static_cast<std::size_t>(h)];
            const std::int32_t c = cost_of(n);
            if (c <= 0 || beings_at(n)
                || (stairs(n) && !goals.contains(n)))
            {
                continue;
            }
            const std::int32_t step
                = ((h & 1) != 0 ? 3 : 2) * c / 100;
            const std::int32_t ng
                = gcost + std::max(1, step);
            const auto it = best.find(n);
            if (it == best.end() || ng < it->second)
            {
                best[n] = ng;
                from[n] = t;
                open.push({ng + heuristic(n), n});
            }
        }
    }
    if (!found)
    {
        return out;
    }
    for (TileAbs t = *found; t != start; t = from.at(t))
    {
        out.cells.push_back(t);
    }
    std::ranges::reverse(out.cells);
    // Each step's planned cost, as step_to would give it
    // now (straight steps' cost: the diagonal pairing is
    // the walk's own).
    const Handle pc = player();
    const Derived d = g.derived(pc);
    const ActorState *st = g.store.get<ActorState>(pc);
    const std::int32_t base = step_cost(
        d.ap,
        st != nullptr && st->running ? d.run_mm
                                     : d.walk_mm);
    for (const TileAbs t : out.cells)
    {
        out.costs.push_back(
            base * g.move_cost(grid, t) / 100);
    }
    return out;
}

bool
Session::walk_to(TileAbs goal)
{
    Route r = route_to(goal);
    if (r.cells.empty())
    {
        return false;
    }
    begin_activity(Doing::walking);
    route_ = std::move(r);
    route_at_ = 0;
    return true;
}

void
Session::rest(std::int32_t turns)
{
    begin_activity(Doing::resting);
    rest_left_ = std::max(1, turns);
}

View
Session::view()
{
    std::uint16_t flags = 0;
    if (doing_ != Doing::nothing)
    {
        flags = static_cast<std::uint16_t>(
            flags
            | static_cast<std::uint16_t>(
                ViewFlag::activity));
    }
    return views.build(*game_, player(), memory_, flags);
}

void
Session::set_window(std::int32_t width, std::int32_t height)
{
    views.width = std::clamp(width, 1, 512);
    views.height = std::clamp(height, 1, 512);
}

} // namespace sqgame
