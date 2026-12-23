// sqgame.save: saving and loading a game
// (docs/specs/save-format.md).
//
// A save is one packed squared cartridge of kind "save",
// written through sq.drive: writes go to sqdrive's journal
// (a file in the app's own storage that survives a crash)
// and are packed into the .sq at an opportunity. Writing
// and packing run as background work, never on the
// bubble's thread: at a turn boundary the bubble only
// copies what changed, and the background job codes it,
// writes it, writes the header last and syncs.
//
// Each component that has state registers one function
// used in both directions (GridWorld's way), with a name
// and a version: an older version migrates, an unknown
// one is an error unless it is safe to skip, a field a
// newer reader wants and the save lacks keeps its
// default.

export module sqgame.save;

import std;
import sq.data;
import sq.drive;
import sqgame.cartridge;
import sqgame.chunks;
import sqgame.coords;
import sqgame.map;
import sqgame.payload;
import sqgame.records;
import sqgame.turns;

export namespace sqgame
{

/// What play produced, as Sprint 2 has it: the map, the
/// clock and queues, and where the player character is.
struct World
{
    const Content *content = nullptr;
    Map map;
    Turns turns;
    std::uint32_t player_grid = 0;
    TileAbs player;
    /// Entries a system writes as bytes of its own, by path
    /// under the save's tree/ (entities/store.bin,
    /// state/memory/...). A write takes them (each is
    /// written once per time it is set); a load gives every
    /// one back.
    std::map<std::string, std::vector<std::byte>> blobs;
};

/// Why two worlds differ, or nothing when they are the
/// same: every grid, chunk, cell, field and trigger, the
/// clock, the actors and the timeline.
[[nodiscard]] std::optional<std::string>
difference(World &a, World &b);

/// One function that writes a component's state into a
/// tree, or reads it back, by the same calls.
class Archive
{
public:
    Archive(
        JsonValue &node,
        bool reading,
        std::vector<std::string> &faults)
        : node_(&node)
        , reading_(reading)
        , faults_(&faults)
    {
    }

    [[nodiscard]] bool
    reading() const noexcept
    {
        return reading_;
    }

    template <std::integral T>
        requires(!std::same_as<T, bool>)
    void
    io(std::string_view name, T &v)
    {
        if (!reading_)
        {
            if constexpr (std::is_signed_v<T>)
            {
                put(name,
                    JsonValue(
                        static_cast<std::int64_t>(v)));
            }
            else
            {
                put(name,
                    JsonValue(
                        static_cast<std::uint64_t>(v)));
            }
            return;
        }
        const JsonValue *x = node_->find(name);
        if (x == nullptr || x->is_null())
        {
            return;
        }
        if (const auto *s = x->signed_integer_if();
            s != nullptr && std::in_range<T>(*s))
        {
            v = static_cast<T>(*s);
        }
        else if (
            const auto *u = x->unsigned_integer_if();
            u != nullptr && std::in_range<T>(*u))
        {
            v = static_cast<T>(*u);
        }
        else
        {
            fault(name, "not an integer in range");
        }
    }

    void
    io(std::string_view name, bool &v);

    void
    io(std::string_view name, std::string &v);

    template <class F>
    void
    object(std::string_view name, F &&f)
    {
        if (!reading_)
        {
            JsonValue child(JsonValue::Object{});
            Archive a(child, false, *faults_);
            f(a);
            put(name, std::move(child));
            return;
        }
        JsonValue *child = node_->find(name);
        if (child == nullptr
            || child->object_if() == nullptr)
        {
            return;
        }
        Archive a(*child, true, *faults_);
        f(a);
    }

    template <class T, class F>
    void
    list(std::string_view name, std::vector<T> &v, F &&f)
    {
        if (!reading_)
        {
            JsonValue::Array arr;
            arr.reserve(v.size());
            for (T &item : v)
            {
                JsonValue child(JsonValue::Object{});
                Archive a(child, false, *faults_);
                f(a, item);
                arr.push_back(std::move(child));
            }
            put(name, JsonValue(std::move(arr)));
            return;
        }
        JsonValue *arr = node_->find(name);
        if (arr == nullptr || arr->array_if() == nullptr)
        {
            return;
        }
        v.clear();
        for (JsonValue &child : *arr->array_if())
        {
            T item{};
            Archive a(child, true, *faults_);
            f(a, item);
            v.push_back(std::move(item));
        }
    }

private:
    void
    put(std::string_view name, JsonValue v)
    {
        node_->object_if()->insert_or_assign(
            std::string(name),
            std::move(v));
    }

    void
    fault(std::string_view name, std::string_view why)
    {
        faults_->push_back(
            std::string(name) + ": " + std::string(why));
    }

    JsonValue *node_;
    bool reading_;
    std::vector<std::string> *faults_;
};

/// A part of the game with state of its own.
struct Component
{
    /// Its name, as its section is named.
    std::string name;
    /// The state file it is in: state/<file>.bin.
    std::string file;
    std::uint16_t version = 1;
    /// The one function, both ways.
    std::function<void(Archive &, World &)> serialise;
    /// Bring a tree of version `from` to from + 1, or say
    /// why it can't be.
    std::function<std::optional<std::string>(
        std::uint16_t from,
        JsonValue &tree)>
        migrate;
    /// A reader that doesn't know it may skip it.
    bool skippable = false;
};

/// The components a save reads and writes.
class Components
{
public:
    /// The engine's own: the clock, the actors, the
    /// timeline (system 6).
    [[nodiscard]] static Components
    standard();

    void
    add(Component c);

    [[nodiscard]] const Component *
    find(std::string_view name) const;

    [[nodiscard]] std::span<const Component>
    all() const noexcept
    {
        return all_;
    }

private:
    std::vector<Component> all_;
};

/// How a save is mounted.
struct SaveOptions
{
    /// Where sqdrive keeps its journals: the app's own
    /// storage. Empty: sqdrive's default.
    std::filesystem::path staging;
    Components components = Components::standard();
};

/// What the last write did, for measuring.
struct WriteStats
{
    std::size_t entries = 0;
    std::size_t bytes = 0;
    std::size_t chunks = 0;
    std::chrono::microseconds took{0};
};

/// A save, mounted read-write.
class Save
{
public:
    /// A new save at `path` for a game of `made_with`
    /// (exact versions), with slot id `slot`.
    [[nodiscard]] static std::expected<Save, std::string>
    create(
        const std::filesystem::path &path,
        std::span<const Cartridge *const> made_with,
        std::string_view slot,
        SaveOptions options = {});

    /// A save there already; its journal is replayed.
    [[nodiscard]] static std::expected<Save, std::string>
    open(
        const std::filesystem::path &path,
        SaveOptions options = {});

    Save(Save &&) noexcept;
    Save &
    operator=(Save &&) noexcept;
    ~Save();

    /// At a turn boundary, on the bubble's thread: take
    /// what changed and hand the writing to `background`
    /// (World I/O). It writes the changed entries, the
    /// header last, then syncs: a crash after that loses
    /// nothing.
    void
    write(World &world, Background &background);

    /// Pack the journal into the .sq, as background work
    /// (a pause, sleeping, quitting).
    void
    commit(Background &background);

    /// The same two on this thread (tools, tests).
    std::expected<void, std::string>
    write_now(World &world);

    std::expected<void, std::string>
    commit_now();

    /// The error of background work since the last call.
    [[nodiscard]] std::optional<std::string>
    take_error();

    [[nodiscard]] WriteStats
    last_write() const;

    /// The game it holds, read back.
    [[nodiscard]] std::expected<World, std::string>
    load(const Content &content) const;

    /// Unmount: what is synced waits in the journal for
    /// the next mount.
    std::expected<void, std::string>
    close();

    [[nodiscard]] const std::filesystem::path &
    path() const;

    struct State;

private:
    explicit Save(std::shared_ptr<State> s)
        : state_(std::move(s))
    {
    }

    std::shared_ptr<State> state_;
};

/// An entry's text form (for debugging), and back
/// (save-format.md, section 4).
[[nodiscard]] std::expected<JsonValue, std::string>
entry_text(std::span<const std::byte> entry);

[[nodiscard]] std::
    expected<std::vector<std::byte>, std::string>
    entry_bytes(const JsonValue &text);

} // namespace sqgame

namespace sqgame
{

void
Archive::io(std::string_view name, bool &v)
{
    if (!reading_)
    {
        put(name, JsonValue(v));
        return;
    }
    const JsonValue *x = node_->find(name);
    if (x == nullptr || x->is_null())
    {
        return;
    }
    if (const bool *b = x->boolean_if())
    {
        v = *b;
    }
    else
    {
        fault(name, "not true or false");
    }
}

void
Archive::io(std::string_view name, std::string &v)
{
    if (!reading_)
    {
        put(name, JsonValue(v));
        return;
    }
    const JsonValue *x = node_->find(name);
    if (x == nullptr || x->is_null())
    {
        return;
    }
    if (const std::string *s = x->string_if())
    {
        v = *s;
    }
    else
    {
        fault(name, "not a string");
    }
}

Components
Components::standard()
{
    Components c;
    c.add(
        Component{
            "turns.clock",
            "turns",
            1,
            [](Archive &a, World &w)
            {
                Turn now = w.turns.clock.now();
                a.io("now", now);
                if (a.reading())
                {
                    w.turns.clock.set(now);
                }
            },
            nullptr,
            false});
    c.add(
        Component{
            "turns.actors",
            "turns",
            1,
            [](Archive &a, World &w)
            {
                std::vector<Actor> actors(
                    w.turns.actors.actors().begin(),
                    w.turns.actors.actors().end());
                a.list(
                    "actors",
                    actors,
                    [](Archive &b, Actor &x)
                    {
                        b.io("id", x.id);
                        b.io("speed", x.speed);
                        b.io("points", x.points);
                    });
                if (a.reading())
                {
                    w.turns.actors.restore(
                        std::move(actors));
                }
            },
            nullptr,
            false});
    c.add(
        Component{
            "turns.timeline",
            "turns",
            1,
            [](Archive &a, World &w)
            {
                auto entries = w.turns.timeline.entries();
                std::uint64_t next
                    = w.turns.timeline.next_ticket();
                a.io("next_ticket", next);
                a.list(
                    "events",
                    entries,
                    [](Archive &b, Timeline::Entry &e)
                    {
                        b.io("due", e.due);
                        b.io("ticket", e.ticket);
                        b.io("kind", e.event.kind);
                        b.io("subject", e.event.subject);
                        b.io("value", e.event.value);
                    });
                if (a.reading())
                {
                    w.turns.timeline.restore(
                        std::move(entries),
                        next);
                }
            },
            nullptr,
            false});
    return c;
}

void
Components::add(Component c)
{
    for (Component &x : all_)
    {
        if (x.name == c.name)
        {
            x = std::move(c);
            return;
        }
    }
    all_.push_back(std::move(c));
}

const Component *
Components::find(std::string_view name) const
{
    for (const Component &c : all_)
    {
        if (c.name == name)
        {
            return &c;
        }
    }
    return nullptr;
}

namespace
{

std::string
text_of(std::span<const std::byte> b)
{
    return std::string(
        reinterpret_cast<const char *>(b.data()),
        b.size());
}

std::span<const std::byte>
bytes_of(std::string_view s)
{
    return std::as_bytes(std::span(s));
}

std::string
grid_dir(std::uint32_t n)
{
    return std::format("tree/grids/{}/", n);
}

std::string
region_path(
    std::uint32_t grid,
    std::int32_t rx,
    std::int32_t ry)
{
    return std::format(
        "{}chunks/{}.{}.bin",
        grid_dir(grid),
        rx,
        ry);
}

std::int64_t
int_of(const JsonValue *v)
{
    if (v == nullptr)
    {
        return 0;
    }
    if (const auto *s = v->signed_integer_if())
    {
        return *s;
    }
    if (const auto *u = v->unsigned_integer_if())
    {
        return static_cast<std::int64_t>(*u);
    }
    return 0;
}

std::string
pretty(const JsonValue &v)
{
    sq::data::JsonWriteOptions o;
    o.pretty = true;
    return sq::data::write_json(v, o).value_or("{}");
}

} // namespace

namespace detail
{

/// What one write takes from the bubble: copies, so the
/// bubble goes on changing the world meanwhile.
struct Snapshot
{
    Turn turn = 0;
    std::string header;
    std::vector<std::pair<std::string, std::string>> texts;
    struct Region
    {
        std::uint32_t grid = 0;
        std::int32_t x = 0;
        std::int32_t y = 0;
        std::vector<StoredChunk> chunks;
    };
    std::vector<Region> regions;
    std::vector<
        std::pair<std::string, std::vector<std::byte>>>
        states;
};

} // namespace detail

using detail::Snapshot;

struct Save::State
{
    std::filesystem::path path;
    SaveOptions options;
    std::optional<sq::drive::Drive> drive;
    std::mutex mutex;
    std::optional<std::string> error;
    WriteStats last;

    std::expected<void, std::string>
    put(const std::string &p, std::span<const std::byte> b)
    {
        auto f = drive->open(
            p,
            sq::drive::mode::write | sq::drive::mode::create
                | sq::drive::mode::truncate);
        if (!f.has_value())
        {
            return std::unexpected(
                p + ": " + f.error().what());
        }
        if (auto r = f->write(0, b); !r.has_value())
        {
            return std::unexpected(
                p + ": " + r.error().what());
        }
        return {};
    }

    std::expected<
        std::optional<std::vector<std::byte>>,
        std::string>
    get(const std::string &p) const
    {
        auto f = drive->open(p);
        if (!f.has_value())
        {
            if (f.error().code
                == sq::drive::Code::not_found)
            {
                return std::optional<
                    std::vector<std::byte>>{};
            }
            return std::unexpected(
                p + ": " + f.error().what());
        }
        auto b = f->read(
            0,
            static_cast<std::size_t>(f->size()));
        if (!b.has_value())
        {
            return std::unexpected(
                p + ": " + b.error().what());
        }
        return std::optional<std::vector<std::byte>>(
            std::move(*b));
    }

    /// Everything the snapshot holds, written; the header
    /// last; then a sync.
    std::expected<void, std::string>
    write(const Snapshot &s)
    {
        const auto start = std::chrono::steady_clock::now();
        WriteStats stats;
        for (const Snapshot::Region &r : s.regions)
        {
            const std::string p
                = region_path(r.grid, r.x, r.y);
            std::vector<StoredChunk> all;
            auto old = get(p);
            if (!old.has_value())
            {
                return std::unexpected(old.error());
            }
            if (*old)
            {
                auto payload = read_entry(**old);
                if (!payload.has_value())
                {
                    return std::unexpected(
                        p + ": " + payload.error());
                }
                const Section *sec
                    = payload->section("chunks");
                if (sec != nullptr)
                {
                    auto chunks = decode_chunks(
                        sec->bytes,
                        payload->palette);
                    if (!chunks.has_value())
                    {
                        return std::unexpected(
                            p + ": " + chunks.error());
                    }
                    all = std::move(*chunks);
                }
            }
            for (const StoredChunk &c : r.chunks)
            {
                auto it = std::ranges::find_if(
                    all,
                    [&](const StoredChunk &o)
                    { return o.x == c.x && o.y == c.y; });
                if (it == all.end())
                {
                    all.push_back(c);
                }
                else
                {
                    *it = c;
                }
            }
            std::ranges::sort(
                all,
                [](const StoredChunk &a,
                   const StoredChunk &b)
                {
                    return std::pair{a.y, a.x}
                           < std::pair{b.y, b.x};
                });
            PayloadWriter w;
            w.raw(
                "chunks",
                1,
                encode_chunks(all, w.palette()));
            const auto bytes = w.entry(EntryKind::chunks);
            if (auto ok = put(p, bytes); !ok.has_value())
            {
                return ok;
            }
            ++stats.entries;
            stats.bytes += bytes.size();
            stats.chunks += r.chunks.size();
        }
        for (const auto &[p, bytes] : s.states)
        {
            if (auto ok = put(p, bytes); !ok.has_value())
            {
                return ok;
            }
            ++stats.entries;
            stats.bytes += bytes.size();
        }
        for (const auto &[p, text] : s.texts)
        {
            if (auto ok = put(p, bytes_of(text));
                !ok.has_value())
            {
                return ok;
            }
            ++stats.entries;
            stats.bytes += text.size();
        }
        if (auto ok
            = put("tree/header.json", bytes_of(s.header));
            !ok.has_value())
        {
            return ok;
        }
        ++stats.entries;
        stats.bytes += s.header.size();
        if (auto r = drive->sync(); !r.has_value())
        {
            return std::unexpected(
                std::string("sync: ") + r.error().what());
        }
        stats.took = std::chrono::duration_cast<
            std::chrono::microseconds>(
            std::chrono::steady_clock::now() - start);
        std::lock_guard lock(mutex);
        last = stats;
        return {};
    }

    std::expected<void, std::string>
    commit()
    {
        auto c = drive->commit();
        if (!c.has_value())
        {
            return std::unexpected(
                std::string("commit: ") + c.error().what());
        }
        return {};
    }

    void
    note(std::expected<void, std::string> r)
    {
        if (!r.has_value())
        {
            std::lock_guard lock(mutex);
            if (!error)
            {
                error = r.error();
            }
        }
    }

    /// On the bubble's thread: copies of what changed.
    Snapshot
    snapshot(World &w) const
    {
        Snapshot s;
        s.turn = w.turns.clock.now();
        const ChunkCodec codec(*w.content);
        JsonValue::Array grids;
        for (const Grid *g : w.map.grids())
        {
            grids.emplace_back(std::int64_t{g->number()});
            JsonValue::Object o;
            o.emplace(
                "number",
                JsonValue(std::int64_t{g->number()}));
            o.emplace("record", JsonValue(g->record()));
            o.emplace(
                "z_min",
                JsonValue(std::int64_t{g->z_min()}));
            o.emplace(
                "z_max",
                JsonValue(std::int64_t{g->z_max()}));
            o.emplace(
                "placement",
                JsonValue(
                    JsonValue::Object{
                        {"parent",
                         JsonValue(
                             std::int64_t{
                                 g->placement.parent})},
                        {"x",
                         JsonValue(
                             std::int64_t{
                                 g->placement.position.x})},
                        {"y",
                         JsonValue(
                             std::int64_t{
                                 g->placement.position.y})},
                        {"z",
                         JsonValue(
                             std::int64_t{
                                 g->placement.position.z})},
                        {"facing",
                         JsonValue(
                             std::int64_t{
                                 g->placement.facing})}}));
            s.texts.emplace_back(
                grid_dir(g->number()) + "grid.json",
                pretty(JsonValue(std::move(o))));
            Grid &grid = *w.map.grid(g->number());
            std::map<
                std::pair<std::int32_t, std::int32_t>,
                Snapshot::Region>
                regions;
            for (const ChunkAbs c : grid.take_changed())
            {
                const Chunk *chunk = grid.chunk(c);
                if (chunk == nullptr)
                {
                    continue;
                }
                const auto r = save_region_of(c);
                auto &region = regions[r];
                region.grid = grid.number();
                region.x = r.first;
                region.y = r.second;
                region.chunks.push_back(
                    codec.store(grid, *chunk));
            }
            for (auto &[k, r] : regions)
            {
                s.regions.push_back(std::move(r));
            }
        }
        // State, one file per system; each section notes
        // the turn, to find a save that stopped half way.
        std::map<std::string, PayloadWriter> files;
        std::vector<std::string> faults;
        for (const Component &c : options.components.all())
        {
            JsonValue tree(JsonValue::Object{});
            tree.object_if()->insert_or_assign(
                "turn",
                JsonValue(std::int64_t{s.turn}));
            Archive a(tree, false, faults);
            c.serialise(a, w);
            files[c.file].tree(c.name, c.version, tree);
        }
        for (auto &[file, writer] : files)
        {
            s.states.emplace_back(
                "tree/state/" + file + ".bin",
                writer.entry(EntryKind::state));
        }
        for (auto &[where, bytes] :
             std::exchange(w.blobs, {}))
        {
            s.states.emplace_back(
                "tree/" + where,
                std::move(bytes));
        }
        JsonValue::Object h;
        h.emplace("format", JsonValue("sqgame-save"));
        h.emplace(
            "save_format",
            JsonValue(std::int64_t{save_format_version}));
        h.emplace(
            "engine",
            JsonValue(std::string(engine_version)));
        h.emplace("turn", JsonValue(std::int64_t{s.turn}));
        h.emplace("grids", JsonValue(std::move(grids)));
        h.emplace(
            "next_grid",
            JsonValue(std::int64_t{w.map.next_number()}));
        h.emplace(
            "player",
            JsonValue(
                JsonValue::Object{
                    {"grid",
                     JsonValue(
                         std::int64_t{w.player_grid})},
                    {"x",
                     JsonValue(std::int64_t{w.player.x})},
                    {"y",
                     JsonValue(std::int64_t{w.player.y})},
                    {"z",
                     JsonValue(
                         std::int64_t{w.player.z})}}));
        s.header = pretty(JsonValue(std::move(h)));
        return s;
    }
};

std::expected<Save, std::string>
Save::create(
    const std::filesystem::path &path,
    std::span<const Cartridge *const> made_with,
    std::string_view slot,
    SaveOptions options)
{
    std::error_code ec;
    if (std::filesystem::exists(path, ec))
    {
        return std::unexpected(
            path.string() + ": a save is there already");
    }
    JsonValue::Array needs;
    for (const Cartridge *c : made_with)
    {
        needs.push_back(JsonValue(
            JsonValue::Object{
                {"id", JsonValue(c->manifest().id)},
                {"version",
                 JsonValue("=" + c->manifest().version)}}));
    }
    const JsonValue manifest(
        JsonValue::Object{
            {"format", JsonValue("squared-cartridge")},
            {"format_version", JsonValue(std::int64_t{3})},
            {"kind", JsonValue("save")},
            {"id", JsonValue(std::string(slot))},
            {"version", JsonValue("1.0.0")},
            {"tree", JsonValue("tree/")},
            {"title", JsonValue(std::string(slot))},
            {"consumers",
             JsonValue(
                 JsonValue::Object{
                     {"sqgame",
                      JsonValue(
                          JsonValue::Object{
                              {"data_format",
                               JsonValue(
                                   data_format_version)},
                              {"requires",
                               JsonValue(
                                   JsonValue::Object{
                                       {"engine",
                                        JsonValue(
                                            ">="
                                            + std::string(
                                                engine_version))},
                                       {"cartridges",
                                        JsonValue(
                                            std::move(
                                                needs))}})}})}})}});
    // A new cartridge is packed from a folder holding
    // its manifest alone: a file packed from a folder is
    // read-only (sqcart's flag r), and the save writes
    // every file of its tree, so sqdrive makes each as it
    // is first written.
    const auto folder
        = path.parent_path()
          / (path.filename().string() + ".new");
    std::filesystem::remove_all(folder, ec);
    std::filesystem::create_directories(
        folder / "SQ-INF",
        ec);
    {
        std::ofstream(folder / "SQ-INF" / "manifest.json")
            << pretty(manifest);
    }
    auto packed = sq::drive::pack(folder, path);
    std::filesystem::remove_all(folder, ec);
    if (!packed.has_value())
    {
        return std::unexpected(
            path.string() + ": " + packed.error().what());
    }
    return open(path, std::move(options));
}

std::expected<Save, std::string>
Save::open(
    const std::filesystem::path &path,
    SaveOptions options)
{
    sq::drive::MountOptions m;
    m.access = sq::drive::Access::read_write;
    // The game commits itself, from background work, so
    // sqdrive starts no thread of its own.
    m.commit = sq::drive::Policy::explicit_only;
    m.staging = options.staging;
    auto drive = sq::drive::Drive::mount(path, m);
    if (!drive.has_value())
    {
        return std::unexpected(
            path.string() + ": " + drive.error().what());
    }
    auto s = std::make_shared<State>();
    s->path = path;
    s->options = std::move(options);
    s->drive.emplace(std::move(*drive));
    auto manifest = s->get("SQ-INF/manifest.json");
    if (!manifest.has_value() || !*manifest)
    {
        return std::unexpected(
            path.string() + ": no manifest");
    }
    auto m2 = parse_manifest(text_of(**manifest));
    if (!m2.has_value())
    {
        return std::unexpected(
            path.string() + ": " + m2.error());
    }
    if (m2->kind != CartridgeKind::save)
    {
        return std::unexpected(
            path.string() + ": not a save");
    }
    return Save(std::move(s));
}

Save::Save(Save &&) noexcept = default;
Save &
Save::operator=(Save &&) noexcept = default;
Save::~Save() = default;

void
Save::write(World &world, Background &background)
{
    auto snap = std::make_shared<Snapshot>(
        state_->snapshot(world));
    background.submit(
        [s = state_, snap]() -> Background::Apply
        {
            s->note(s->write(*snap));
            return {};
        });
}

void
Save::commit(Background &background)
{
    background.submit(
        [s = state_]() -> Background::Apply
        {
            s->note(s->commit());
            return {};
        });
}

std::expected<void, std::string>
Save::write_now(World &world)
{
    return state_->write(state_->snapshot(world));
}

std::expected<void, std::string>
Save::commit_now()
{
    return state_->commit();
}

std::optional<std::string>
Save::take_error()
{
    std::lock_guard lock(state_->mutex);
    auto e = std::move(state_->error);
    state_->error.reset();
    return e;
}

WriteStats
Save::last_write() const
{
    std::lock_guard lock(state_->mutex);
    return state_->last;
}

std::expected<void, std::string>
Save::close()
{
    if (!state_ || !state_->drive)
    {
        return {};
    }
    auto r = state_->drive->unmount();
    state_->drive.reset();
    if (!r.has_value())
    {
        return std::unexpected(
            std::string("unmount: ") + r.error().what());
    }
    return {};
}

const std::filesystem::path &
Save::path() const
{
    return state_->path;
}

std::expected<World, std::string>
Save::load(const Content &content) const
{
    const State &s = *state_;
    auto fail = [&](std::string why)
    {
        return std::unexpected(
            s.path.string() + ": " + why);
    };
    auto header_bytes = s.get("tree/header.json");
    if (!header_bytes.has_value())
    {
        return fail(header_bytes.error());
    }
    if (!*header_bytes)
    {
        return fail("no header");
    }
    auto header
        = sq::data::parse_json(text_of(**header_bytes));
    if (!header.has_value()
        || header->find("turn") == nullptr)
    {
        return fail(
            "tree/header.json: not a save's header (was "
            "it ever written?)");
    }
    if (int_of(header->find("save_format"))
        != save_format_version)
    {
        return fail(
            std::format(
                "save format {}; this engine reads {}",
                int_of(header->find("save_format")),
                save_format_version));
    }
    World w;
    w.content = &content;
    const Turn turn = int_of(header->find("turn"));
    std::set<std::string> missing;
    const ChunkCodec codec(content);
    const JsonValue *grids = header->find("grids");
    for (const JsonValue &n :
         grids == nullptr || grids->array_if() == nullptr
             ? JsonValue::Array{}
             : *grids->array_if())
    {
        const auto number
            = static_cast<std::uint32_t>(int_of(&n));
        const std::string dir = grid_dir(number);
        auto gtext = s.get(dir + "grid.json");
        if (!gtext.has_value())
        {
            return fail(gtext.error());
        }
        if (!*gtext)
        {
            return fail(dir + "grid.json: missing");
        }
        auto g = sq::data::parse_json(text_of(**gtext));
        if (!g.has_value())
        {
            return fail(dir + "grid.json: not JSON");
        }
        const JsonValue *rec = g->find("record");
        const std::string id
            = rec == nullptr || rec->string_if() == nullptr
                  ? std::string{}
                  : *rec->string_if();
        const Record *world = content.find("world", id);
        if (world == nullptr)
        {
            missing.insert("world " + id);
            continue;
        }
        auto made
            = w.map.make_grid(*world, content, number);
        if (!made.has_value())
        {
            return fail(made.error());
        }
        Grid &grid = **made;
        if (const JsonValue *p = g->find("placement"))
        {
            grid.placement.parent
                = static_cast<std::uint32_t>(
                    int_of(p->find("parent")));
            grid.placement.position = TileAbs{
                static_cast<std::int32_t>(
                    int_of(p->find("x"))),
                static_cast<std::int32_t>(
                    int_of(p->find("y"))),
                static_cast<std::int8_t>(
                    int_of(p->find("z")))};
            grid.placement.facing
                = static_cast<std::uint8_t>(
                    int_of(p->find("facing")));
        }
        auto entries = s.drive->list(dir + "chunks/");
        if (!entries.has_value())
        {
            return fail(entries.error().what());
        }
        for (const auto &e : *entries)
        {
            auto bytes = s.get(e.path);
            if (!bytes.has_value())
            {
                return fail(bytes.error());
            }
            auto payload = read_entry(**bytes);
            if (!payload.has_value())
            {
                return fail(
                    e.path + ": " + payload.error());
            }
            const Section *sec = payload->section("chunks");
            if (sec == nullptr)
            {
                return fail(e.path + ": no chunks section");
            }
            if (sec->version != 1)
            {
                return fail(
                    std::format(
                        "{}: chunks version {}; "
                        "this engine reads 1",
                        e.path,
                        sec->version));
            }
            auto chunks = decode_chunks(
                sec->bytes,
                payload->palette);
            if (!chunks.has_value())
            {
                return fail(e.path + ": " + chunks.error());
            }
            for (const StoredChunk &c : *chunks)
            {
                grid.put_chunk(
                    codec.restore(grid, c, missing));
            }
        }
        (void)grid.take_changed();
    }
    // State: every section of every state file.
    auto states = s.drive->list("tree/state/");
    if (!states.has_value())
    {
        return fail(states.error().what());
    }
    for (const auto &e : *states)
    {
        if (e.path.starts_with("tree/state/memory/"))
        {
            continue;
        }
        auto bytes = s.get(e.path);
        if (!bytes.has_value())
        {
            return fail(bytes.error());
        }
        auto payload = read_entry(**bytes);
        if (!payload.has_value())
        {
            return fail(e.path + ": " + payload.error());
        }
        for (const Section &sec : payload->sections)
        {
            const Component *c
                = s.options.components.find(sec.name);
            if (c == nullptr)
            {
                // A part this engine doesn't know: an
                // error, unless it was written as safe to
                // skip.
                ByteReader r(sec.bytes);
                auto t = decode_tree(r, payload->palette);
                const JsonValue *skip
                    = t.has_value() ? t->find("skippable")
                                    : nullptr;
                if (skip != nullptr
                    && skip->boolean_if() != nullptr
                    && *skip->boolean_if())
                {
                    continue;
                }
                return fail(
                    e.path + ": " + sec.name
                    + ": a part this engine does not know");
            }
            ByteReader r(sec.bytes);
            auto tree = decode_tree(r, payload->palette);
            if (!tree.has_value() || !r.ok() || !r.done())
            {
                return fail(
                    e.path + ": " + sec.name + ": "
                    + (tree.has_value() ? "bytes left over"
                                        : tree.error()));
            }
            if (sec.version > c->version)
            {
                return fail(
                    std::format(
                        "{}: {} version {}; this "
                        "engine reads up to {}",
                        e.path,
                        sec.name,
                        sec.version,
                        c->version));
            }
            for (std::uint16_t v = sec.version;
                 v < c->version;
                 ++v)
            {
                if (!c->migrate)
                {
                    return fail(
                        std::format(
                            "{}: {} version {} has "
                            "no migration",
                            e.path,
                            sec.name,
                            v));
                }
                if (auto why = c->migrate(v, *tree))
                {
                    return fail(
                        std::format(
                            "{}: {} version {}: {}",
                            e.path,
                            sec.name,
                            v,
                            *why));
                }
            }
            if (int_of(tree->find("turn")) != turn)
            {
                return fail(
                    std::format(
                        "incomplete: {} is from turn {}, "
                        "the header from "
                        "turn {}",
                        sec.name,
                        int_of(tree->find("turn")),
                        turn));
            }
            std::vector<std::string> faults;
            Archive a(*tree, true, faults);
            c->serialise(a, w);
            if (!faults.empty())
            {
                return fail(
                    e.path + ": " + sec.name + ": "
                    + faults.front());
            }
        }
    }
    if (!missing.empty())
    {
        std::string all;
        for (const std::string &m : missing)
        {
            all += (all.empty() ? "" : ", ") + m;
        }
        return fail(
            "these are not in the loaded cartridges: "
            + all);
    }
    // Systems' own bytes.
    for (const std::string_view prefix :
         {"tree/entities/", "tree/state/memory/"})
    {
        auto listed = s.drive->list(prefix);
        if (!listed.has_value())
        {
            return fail(listed.error().what());
        }
        for (const auto &e : *listed)
        {
            auto bytes = s.get(e.path);
            if (!bytes.has_value())
            {
                return fail(bytes.error());
            }
            if (*bytes)
            {
                w.blobs[e.path.substr(5)]
                    = std::move(**bytes);
            }
        }
    }
    w.map.set_next_number(
        std::max(
            w.map.next_number(),
            static_cast<std::uint32_t>(
                int_of(header->find("next_grid")))));
    if (const JsonValue *p = header->find("player"))
    {
        w.player_grid = static_cast<std::uint32_t>(
            int_of(p->find("grid")));
        w.player = TileAbs{
            static_cast<std::int32_t>(int_of(p->find("x"))),
            static_cast<std::int32_t>(int_of(p->find("y"))),
            static_cast<std::int8_t>(int_of(p->find("z")))};
    }
    return w;
}

std::optional<std::string>
difference(World &a, World &b)
{
    if (a.player_grid != b.player_grid
        || !(a.player == b.player))
    {
        return "the player character";
    }
    if (a.map.next_number() != b.map.next_number())
    {
        return "the next grid number";
    }
    const auto ga = a.map.grids();
    const auto gb = b.map.grids();
    if (ga.size() != gb.size())
    {
        return std::format(
            "{} grids, then {}",
            ga.size(),
            gb.size());
    }
    for (std::size_t i = 0; i < ga.size(); ++i)
    {
        const Grid &x = *ga[i];
        const Grid &y = *gb[i];
        if (x.number() != y.number()
            || x.record() != y.record()
            || !(x.placement == y.placement)
            || x.z_min() != y.z_min()
            || x.z_max() != y.z_max())
        {
            return std::format("grid {}", x.number());
        }
        const auto ca = x.chunks();
        const auto cb = y.chunks();
        if (ca.size() != cb.size())
        {
            return std::format(
                "grid {}: {} chunks, then {}",
                x.number(),
                ca.size(),
                cb.size());
        }
        for (std::size_t j = 0; j < ca.size(); ++j)
        {
            if (!(*ca[j] == *cb[j]))
            {
                return std::format(
                    "grid {}: chunk {},{}",
                    x.number(),
                    ca[j]->where().x,
                    ca[j]->where().y);
            }
        }
    }
    if (a.turns.clock.now() != b.turns.clock.now())
    {
        return "the clock";
    }
    const auto aa = a.turns.actors.actors();
    const auto ab = b.turns.actors.actors();
    if (!std::ranges::equal(aa, ab))
    {
        return "the actors";
    }
    if (a.turns.timeline.entries()
            != b.turns.timeline.entries()
        || a.turns.timeline.next_ticket()
               != b.turns.timeline.next_ticket())
    {
        return "the timeline";
    }
    return std::nullopt;
}

std::expected<JsonValue, std::string>
entry_text(std::span<const std::byte> entry)
{
    auto p = read_entry(entry);
    if (!p.has_value())
    {
        return std::unexpected(p.error());
    }
    return entry_to_text(
        *p,
        [](const Section &s, const Palette &palette)
            -> std::optional<JsonValue>
        {
            if (s.name != "chunks")
            {
                return std::nullopt;
            }
            auto chunks = decode_chunks(s.bytes, palette);
            if (!chunks.has_value())
            {
                return std::nullopt;
            }
            return chunks_to_text(*chunks);
        });
}

std::expected<std::vector<std::byte>, std::string>
entry_bytes(const JsonValue &text)
{
    return entry_from_text(
        text,
        [](std::string_view name,
           const JsonValue &value,
           Palette &palette)
            -> std::expected<
                std::vector<std::byte>,
                std::string>
        {
            if (name != "chunks")
            {
                return std::unexpected(
                    std::string(name) + ": no text form");
            }
            auto chunks = chunks_from_text(value);
            if (!chunks.has_value())
            {
                return std::unexpected(chunks.error());
            }
            return encode_chunks(*chunks, palette);
        });
}

} // namespace sqgame
