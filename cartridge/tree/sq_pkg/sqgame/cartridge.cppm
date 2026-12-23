// sqgame.cartridge: sqgame's cartridges, their manifests
// and their load order (docs/specs/cartridges.md).
//
// A sqgame cartridge is a squared cartridge (sqcart 3.0),
// read packaged: sq.drive mounts the .sq read-only and
// each entry is checked against its digest as it is read.
// Its manifest has squared's common fields and sqgame's
// own under consumers.sqgame.

export module sqgame.cartridge;

import std;
import sq.data;
import sq.drive;
import sqgame.ids;
import sqgame.records;

export namespace sqgame
{

/// The engine's version, as manifests' requires.engine
/// ranges name it.
inline constexpr std::string_view engine_version = "0.1.0";

/// The data format the engine reads (data-format.md,
/// section 12).
inline constexpr std::int64_t data_format_version = 1;

/// A semantic version: MAJOR.MINOR.PATCH, with an
/// optional pre-release after '-'. Build metadata after
/// '+' is ignored.
struct Version
{
    std::uint64_t major = 0;
    std::uint64_t minor = 0;
    std::uint64_t patch = 0;
    std::vector<std::string> pre;
};

[[nodiscard]] std::optional<Version>
parse_version(std::string_view text);

/// Below zero, zero or above zero, as semver orders them.
[[nodiscard]] int
compare(const Version &a, const Version &b);

/// Whether `version` is in `range`: comparators (>=, >,
/// <=, <, =, ^, ~, or a bare version meaning =) joined by
/// spaces, all of which must hold; "||" between such sets
/// means any. Text that is no range is an error.
[[nodiscard]] std::expected<bool, std::string>
in_range(std::string_view version, std::string_view range);

/// What a cartridge is (cartridges.md, section 2).
enum class CartridgeKind : std::uint8_t
{
    universe,
    campaign,
    adventure,
    addon,
    share,
    save,
};

[[nodiscard]] std::string_view
kind_name(CartridgeKind kind) noexcept;

/// A cartridge it needs, with a version range.
struct Requirement
{
    std::string id;
    std::string range;
};

/// What a manifest says (cartridges.md, section 3).
struct Manifest
{
    CartridgeKind kind = CartridgeKind::universe;
    std::string id;
    std::string version;
    std::string title;
    std::string description;
    std::string license;
    std::int64_t data_format = 0;
    std::string engine;
    std::vector<Requirement> needs;
    std::vector<std::string> load_after;
};

/// SQ-INF/manifest.json's text, read and checked.
[[nodiscard]] std::expected<Manifest, std::string>
parse_manifest(std::string_view json);

/// A cartridge, mounted read-only.
class Cartridge
{
public:
    /// The .sq file at `path`, mounted and its manifest
    /// read.
    [[nodiscard]] static std::
        expected<Cartridge, std::string>
        open(const std::filesystem::path &path);

    [[nodiscard]] const Manifest &
    manifest() const noexcept
    {
        return manifest_;
    }

    [[nodiscard]] const std::filesystem::path &
    path() const noexcept
    {
        return path_;
    }

    /// The paths under `prefix` in its tree (data/,
    /// maps/), as paths in the tree, sorted.
    [[nodiscard]] std::
        expected<std::vector<std::string>, std::string>
        files(std::string_view prefix) const;

    /// A file of its tree, whole, checked against its
    /// digest.
    [[nodiscard]] std::expected<std::string, std::string>
    read(std::string_view path) const;

    /// Its records: every data/**/*.json.
    [[nodiscard]] std::
        expected<CartridgeRecords, std::string>
        records() const;

private:
    Cartridge(
        sq::drive::Drive drive,
        Manifest manifest,
        std::filesystem::path path,
        std::string tree)
        : drive_(std::move(drive))
        , manifest_(std::move(manifest))
        , path_(std::move(path))
        , tree_(std::move(tree))
    {
    }

    sq::drive::Drive drive_;
    Manifest manifest_;
    std::filesystem::path path_;
    std::string tree_;
};

/// The order `set` loads in (cartridges.md, section 4):
/// the universe, then the campaign or adventure, then
/// add-ons and share packs after what each requires and
/// names in load_after (ties by id), then the save. Every
/// requirement must be in the set, in its range. Indexes
/// into `set`, or why it is refused.
[[nodiscard]] std::
    expected<std::vector<std::size_t>, std::string>
    load_order(std::span<const Cartridge *const> set);

/// Every record of `set`, in load order, or every reason
/// it is refused (a refused order is one problem).
[[nodiscard]] std::expected<Content, std::vector<Problem>>
load(std::span<const Cartridge *const> set);

} // namespace sqgame

namespace sqgame
{

namespace
{

std::optional<std::uint64_t>
number(std::string_view s)
{
    if (s.empty() || (s.size() > 1 && s[0] == '0'))
    {
        return std::nullopt;
    }
    std::uint64_t n = 0;
    const auto r
        = std::from_chars(s.data(), s.data() + s.size(), n);
    if (r.ec != std::errc{} || r.ptr != s.data() + s.size())
    {
        return std::nullopt;
    }
    return n;
}

std::vector<std::string_view>
split(std::string_view s, char by)
{
    std::vector<std::string_view> out;
    while (true)
    {
        const std::size_t at = s.find(by);
        out.push_back(s.substr(0, at));
        if (at == std::string_view::npos)
        {
            return out;
        }
        s.remove_prefix(at + 1);
    }
}

} // namespace

std::optional<Version>
parse_version(std::string_view text)
{
    text = text.substr(0, text.find('+'));
    Version v;
    const std::size_t dash = text.find('-');
    if (dash != std::string_view::npos)
    {
        for (std::string_view p :
             split(text.substr(dash + 1), '.'))
        {
            if (p.empty())
            {
                return std::nullopt;
            }
            v.pre.emplace_back(p);
        }
        text = text.substr(0, dash);
    }
    const auto parts = split(text, '.');
    if (parts.size() != 3)
    {
        return std::nullopt;
    }
    const auto a = number(parts[0]);
    const auto b = number(parts[1]);
    const auto c = number(parts[2]);
    if (!a || !b || !c)
    {
        return std::nullopt;
    }
    v.major = *a;
    v.minor = *b;
    v.patch = *c;
    return v;
}

int
compare(const Version &a, const Version &b)
{
    for (const auto [x, y] :
         {std::pair{a.major, b.major},
          std::pair{a.minor, b.minor},
          std::pair{a.patch, b.patch}})
    {
        if (x != y)
        {
            return x < y ? -1 : 1;
        }
    }
    // A pre-release comes before its release.
    if (a.pre.empty() != b.pre.empty())
    {
        return a.pre.empty() ? 1 : -1;
    }
    const std::size_t n
        = std::min(a.pre.size(), b.pre.size());
    for (std::size_t i = 0; i < n; ++i)
    {
        const auto x = number(a.pre[i]);
        const auto y = number(b.pre[i]);
        if (x && y)
        {
            if (*x != *y)
            {
                return *x < *y ? -1 : 1;
            }
        }
        else if (x || y)
        {
            return x ? -1 : 1;
        }
        else if (a.pre[i] != b.pre[i])
        {
            return a.pre[i] < b.pre[i] ? -1 : 1;
        }
    }
    if (a.pre.size() != b.pre.size())
    {
        return a.pre.size() < b.pre.size() ? -1 : 1;
    }
    return 0;
}

std::expected<bool, std::string>
in_range(std::string_view version, std::string_view range)
{
    const auto v = parse_version(version);
    if (!v)
    {
        return std::unexpected(
            std::format(
                "\"{}\" is not a version "
                "(MAJOR.MINOR.PATCH)",
                version));
    }
    bool any = false;
    std::size_t at = 0;
    while (at <= range.size())
    {
        std::size_t bar = range.find("||", at);
        const std::string_view set = range.substr(
            at,
            bar == std::string_view::npos
                ? std::string_view::npos
                : bar - at);
        bool all = true;
        bool empty = true;
        for (std::string_view word : split(set, ' '))
        {
            if (word.empty())
            {
                continue;
            }
            empty = false;
            std::string_view op;
            for (std::string_view o :
                 {">=", "<=", ">", "<", "=", "^", "~"})
            {
                if (word.starts_with(o))
                {
                    op = o;
                    break;
                }
            }
            const auto w
                = parse_version(word.substr(op.size()));
            if (!w)
            {
                return std::unexpected(
                    std::format(
                        "\"{}\" is not a version range",
                        range));
            }
            const int c = compare(*v, *w);
            bool ok = false;
            if (op == ">=")
            {
                ok = c >= 0;
            }
            else if (op == "<=")
            {
                ok = c <= 0;
            }
            else if (op == ">")
            {
                ok = c > 0;
            }
            else if (op == "<")
            {
                ok = c < 0;
            }
            else if (op == "^" || op == "~")
            {
                // ^1.2.3 < 2.0.0, ^0.2.3 < 0.3.0,
                // ^0.0.3 < 0.0.4; ~1.2.3 < 1.3.0.
                Version top{
                    w->major,
                    w->minor,
                    w->patch,
                    {"0"}};
                if (op == "~"
                    || (w->major == 0 && w->minor != 0))
                {
                    top.minor += 1;
                    top.patch = 0;
                }
                else if (w->major == 0)
                {
                    top.patch += 1;
                }
                else
                {
                    top.major += 1;
                    top.minor = 0;
                    top.patch = 0;
                }
                ok = c >= 0 && compare(*v, top) < 0;
            }
            else
            {
                ok = c == 0;
            }
            all = all && ok;
        }
        if (empty)
        {
            return std::unexpected(
                std::format(
                    "\"{}\" is not a version range",
                    range));
        }
        any = any || all;
        if (bar == std::string_view::npos)
        {
            break;
        }
        at = bar + 2;
    }
    return any;
}

std::string_view
kind_name(CartridgeKind kind) noexcept
{
    switch (kind)
    {
        case CartridgeKind::universe:
            return "universe";
        case CartridgeKind::campaign:
            return "campaign";
        case CartridgeKind::adventure:
            return "adventure";
        case CartridgeKind::addon:
            return "addon";
        case CartridgeKind::share:
            return "share";
        case CartridgeKind::save:
            return "save";
    }
    return "?";
}

namespace
{

using sq::data::JsonValue;

std::optional<CartridgeKind>
kind_of(std::string_view s)
{
    for (const CartridgeKind k :
         {CartridgeKind::universe,
          CartridgeKind::campaign,
          CartridgeKind::adventure,
          CartridgeKind::addon,
          CartridgeKind::share,
          CartridgeKind::save})
    {
        if (kind_name(k) == s)
        {
            return k;
        }
    }
    return std::nullopt;
}

std::string
text_of(const JsonValue &o, std::string_view key)
{
    const JsonValue *v = o.find(key);
    if (v == nullptr || v->string_if() == nullptr)
    {
        return {};
    }
    return *v->string_if();
}

} // namespace

std::expected<Manifest, std::string>
parse_manifest(std::string_view json)
{
    auto parsed = sq::data::parse_json(json);
    if (!parsed.has_value())
    {
        const auto at
            = sq::data::json_place(json, parsed.error().at);
        return std::unexpected(
            std::format(
                "SQ-INF/manifest.json:{}:{}: not JSON: {}",
                at.line,
                at.column,
                parsed.error().what()));
    }
    const JsonValue &m = *parsed;
    if (m.object_if() == nullptr)
    {
        return std::unexpected(
            "SQ-INF/manifest.json: not an object");
    }
    auto fail = [](std::string why)
    {
        return std::unexpected(
            "SQ-INF/manifest.json: " + std::move(why));
    };
    if (text_of(m, "format") != "squared-cartridge")
    {
        return fail("format is not \"squared-cartridge\"");
    }
    Manifest out;
    const std::string kind = text_of(m, "kind");
    const auto k = kind_of(kind);
    if (!k)
    {
        return fail(
            "kind \"" + kind
            + "\" is not a sqgame cartridge's");
    }
    out.kind = *k;
    out.id = text_of(m, "id");
    if (!valid_id(out.id))
    {
        return fail(
            "id \"" + out.id + "\" is not a valid id");
    }
    out.version = text_of(m, "version");
    if (!parse_version(out.version))
    {
        return fail(
            "version \"" + out.version
            + "\" is not MAJOR.MINOR.PATCH");
    }
    out.title = text_of(m, "title");
    out.description = text_of(m, "description");
    out.license = text_of(m, "license");
    const JsonValue *consumers = m.find("consumers");
    const JsonValue *mine = consumers == nullptr
                                ? nullptr
                                : consumers->find("sqgame");
    if (mine == nullptr || mine->object_if() == nullptr)
    {
        return fail("no consumers.sqgame");
    }
    for (const auto &[key, value] : *mine->object_if())
    {
        if (key != "data_format" && key != "requires"
            && key != "load_after" && key != "//")
        {
            return fail(
                "consumers.sqgame." + key
                + ": a field this engine does not "
                  "know (manifest version 1)");
        }
    }
    const JsonValue *format = mine->find("data_format");
    if (format == nullptr)
    {
        return fail(
            "consumers.sqgame.data_format: missing");
    }
    if (const auto *s = format->signed_integer_if())
    {
        out.data_format = *s;
    }
    else if (const auto *u = format->unsigned_integer_if())
    {
        out.data_format = static_cast<std::int64_t>(*u);
    }
    else
    {
        return fail(
            "consumers.sqgame.data_format: not an integer");
    }
    if (const JsonValue *req = mine->find("requires"))
    {
        if (req->object_if() == nullptr)
        {
            return fail(
                "consumers.sqgame.requires: not an "
                "object");
        }
        for (const auto &[key, value] : *req->object_if())
        {
            if (key != "engine" && key != "cartridges")
            {
                return fail(
                    "consumers.sqgame.requires." + key
                    + ": a field this engine does not "
                      "know");
            }
        }
        out.engine = text_of(*req, "engine");
        if (const JsonValue *list = req->find("cartridges"))
        {
            if (list->array_if() == nullptr)
            {
                return fail(
                    "consumers.sqgame.requires."
                    "cartridges: not an array");
            }
            for (const JsonValue &r : *list->array_if())
            {
                Requirement q{
                    text_of(r, "id"),
                    text_of(r, "version")};
                if (!valid_id(q.id) || q.range.empty())
                {
                    return fail(
                        "consumers.sqgame.requires."
                        "cartridges: "
                        "each is {\"id\", \"version\"}");
                }
                out.needs.push_back(std::move(q));
            }
        }
    }
    if (const JsonValue *after = mine->find("load_after"))
    {
        if (after->array_if() == nullptr)
        {
            return fail(
                "consumers.sqgame.load_after: not an "
                "array");
        }
        for (const JsonValue &a : *after->array_if())
        {
            if (a.string_if() == nullptr
                || !valid_id(*a.string_if()))
            {
                return fail(
                    "consumers.sqgame.load_after: ids "
                    "only");
            }
            out.load_after.push_back(*a.string_if());
        }
    }
    if (out.kind == CartridgeKind::save)
    {
        for (const Requirement &r : out.needs)
        {
            if (!r.range.starts_with('='))
            {
                return fail(
                    "a save names exact versions "
                    "(\"=1.2.0\"), not \""
                    + r.range + "\"");
            }
        }
    }
    return out;
}

std::expected<Cartridge, std::string>
Cartridge::open(const std::filesystem::path &path)
{
    auto drive = sq::drive::Drive::mount(path);
    if (!drive.has_value())
    {
        return std::unexpected(
            std::format(
                "{}: {}",
                path.string(),
                drive.error().what()));
    }
    auto file = drive->open("SQ-INF/manifest.json");
    if (!file.has_value())
    {
        return std::unexpected(
            std::format(
                "{}: SQ-INF/manifest.json: {}",
                path.string(),
                file.error().what()));
    }
    auto bytes = file->read(
        0,
        static_cast<std::size_t>(file->size()));
    if (!bytes.has_value())
    {
        return std::unexpected(
            std::format(
                "{}: SQ-INF/manifest.json: {}",
                path.string(),
                bytes.error().what()));
    }
    const std::string text(
        reinterpret_cast<const char *>(bytes->data()),
        bytes->size());
    auto manifest = parse_manifest(text);
    if (!manifest.has_value())
    {
        return std::unexpected(
            path.string() + ": " + manifest.error());
    }
    std::string tree = "tree/";
    if (auto parsed = sq::data::parse_json(text);
        parsed.has_value())
    {
        if (const JsonValue *t = parsed->find("tree");
            t != nullptr && t->string_if() != nullptr)
        {
            tree = *t->string_if();
        }
    }
    return Cartridge(
        std::move(*drive),
        std::move(*manifest),
        path,
        std::move(tree));
}

std::expected<std::vector<std::string>, std::string>
Cartridge::files(std::string_view prefix) const
{
    auto list = drive_.list(tree_ + std::string(prefix));
    if (!list.has_value())
    {
        return std::unexpected(
            std::format(
                "{}: {}",
                path_.string(),
                list.error().what()));
    }
    std::vector<std::string> out;
    for (const auto &e : *list)
    {
        out.push_back(e.path.substr(tree_.size()));
    }
    return out;
}

std::expected<std::string, std::string>
Cartridge::read(std::string_view path) const
{
    const std::string full = tree_ + std::string(path);
    auto file = drive_.open(full);
    if (!file.has_value())
    {
        return std::unexpected(
            std::format(
                "{}: {}: {}",
                path_.string(),
                full,
                file.error().what()));
    }
    auto bytes = file->read(
        0,
        static_cast<std::size_t>(file->size()));
    if (!bytes.has_value())
    {
        return std::unexpected(
            std::format(
                "{}: {}: {}",
                path_.string(),
                full,
                bytes.error().what()));
    }
    return std::string(
        reinterpret_cast<const char *>(bytes->data()),
        bytes->size());
}

std::expected<CartridgeRecords, std::string>
Cartridge::records() const
{
    CartridgeRecords out;
    out.id = manifest_.id;
    for (const Requirement &r : manifest_.needs)
    {
        out.needs.push_back(r.id);
    }
    auto paths = files("data/");
    if (!paths.has_value())
    {
        return std::unexpected(paths.error());
    }
    for (const std::string &p : *paths)
    {
        if (!p.ends_with(".json"))
        {
            continue;
        }
        auto text = read(p);
        if (!text.has_value())
        {
            return std::unexpected(text.error());
        }
        out.files.push_back(Source{p, std::move(*text)});
    }
    return out;
}

std::expected<std::vector<std::size_t>, std::string>
load_order(std::span<const Cartridge *const> set)
{
    auto refuse = [](std::string why)
    {
        return std::unexpected(
            "refused: " + std::move(why));
    };
    std::unordered_map<std::string, std::size_t> by_id;
    std::optional<std::size_t> universe;
    std::optional<std::size_t> story;
    std::optional<std::size_t> save;
    std::vector<std::size_t> rest;
    for (std::size_t i = 0; i < set.size(); ++i)
    {
        const Manifest &m = set[i]->manifest();
        if (!by_id.emplace(m.id, i).second)
        {
            return refuse("two cartridges are " + m.id);
        }
        if (m.data_format != data_format_version)
        {
            return refuse(
                std::format(
                    "{} is data format {}; this engine "
                    "reads {}",
                    m.id,
                    m.data_format,
                    data_format_version));
        }
        if (!m.engine.empty())
        {
            auto ok = in_range(engine_version, m.engine);
            if (!ok.has_value())
            {
                return refuse(
                    m.id
                    + ": requires.engine: " + ok.error());
            }
            if (!*ok)
            {
                return refuse(
                    std::format(
                        "{} needs engine {}; this is {}",
                        m.id,
                        m.engine,
                        engine_version));
            }
        }
        switch (m.kind)
        {
            case CartridgeKind::universe:
                if (universe)
                {
                    return refuse("more than one universe");
                }
                if (!m.needs.empty())
                {
                    return refuse(
                        m.id
                        + ": a universe requires "
                          "nothing");
                }
                universe = i;
                break;
            case CartridgeKind::campaign:
            case CartridgeKind::adventure:
                if (story)
                {
                    return refuse(
                        "more than one campaign or "
                        "adventure");
                }
                story = i;
                break;
            case CartridgeKind::save:
                if (save)
                {
                    return refuse("more than one save");
                }
                save = i;
                break;
            case CartridgeKind::addon:
            case CartridgeKind::share:
                rest.push_back(i);
                break;
        }
    }
    if (!universe)
    {
        return refuse("no universe");
    }
    // Every requirement present and in range.
    for (const Cartridge *c : set)
    {
        const Manifest &m = c->manifest();
        std::size_t universes = 0;
        for (const Requirement &r : m.needs)
        {
            const auto it = by_id.find(r.id);
            if (it == by_id.end())
            {
                return refuse(
                    std::format(
                        "{} needs {} {}, which is not here",
                        m.id,
                        r.id,
                        r.range));
            }
            const Manifest &d = set[it->second]->manifest();
            auto ok = in_range(d.version, r.range);
            if (!ok.has_value())
            {
                return refuse(m.id + ": " + ok.error());
            }
            if (!*ok)
            {
                return refuse(
                    std::format(
                        "{} needs {} {}; this is {} {}",
                        m.id,
                        r.id,
                        r.range,
                        r.id,
                        d.version));
            }
            if (d.kind == CartridgeKind::universe)
            {
                ++universes;
            }
        }
        const bool story_kind
            = m.kind == CartridgeKind::campaign
              || m.kind == CartridgeKind::adventure;
        if (story_kind && universes != 1)
        {
            return refuse(
                m.id + ": a "
                + std::string(kind_name(m.kind))
                + " requires exactly one universe");
        }
        if ((m.kind == CartridgeKind::addon
             || m.kind == CartridgeKind::share)
            && m.needs.empty())
        {
            return refuse(
                m.id + ": an "
                + std::string(kind_name(m.kind))
                + " requires what it changes");
        }
    }
    // Add-ons and shares: after what they require and
    // name in load_after, ties by id.
    std::vector<std::size_t> out{*universe};
    if (story)
    {
        out.push_back(*story);
    }
    std::vector<std::size_t> left = rest;
    std::ranges::sort(
        left,
        [&](std::size_t a, std::size_t b)
        {
            return set[a]->manifest().id
                   < set[b]->manifest().id;
        });
    auto placed = [&](std::string_view id)
    {
        for (std::size_t i : out)
        {
            if (set[i]->manifest().id == id)
            {
                return true;
            }
        }
        return false;
    };
    while (!left.empty())
    {
        bool moved = false;
        for (auto it = left.begin(); it != left.end(); ++it)
        {
            const Manifest &m = set[*it]->manifest();
            bool ready = true;
            for (const Requirement &r : m.needs)
            {
                ready = ready && placed(r.id);
            }
            for (const std::string &a : m.load_after)
            {
                if (by_id.contains(a))
                {
                    ready = ready && placed(a);
                }
            }
            if (ready)
            {
                out.push_back(*it);
                left.erase(it);
                moved = true;
                break;
            }
        }
        if (!moved)
        {
            std::string ids;
            for (std::size_t i : left)
            {
                ids += (ids.empty() ? "" : ", ")
                       + set[i]->manifest().id;
            }
            return refuse(
                "a cycle in what these require or "
                "load after: "
                + ids);
        }
    }
    if (save)
    {
        out.push_back(*save);
    }
    return out;
}

std::expected<Content, std::vector<Problem>>
load(std::span<const Cartridge *const> set)
{
    auto order = load_order(set);
    if (!order.has_value())
    {
        return std::unexpected(
            std::vector<Problem>{Problem{
                "",
                {},
                "",
                "",
                "",
                order.error()}});
    }
    Loader loader;
    for (const std::size_t i : *order)
    {
        auto records = set[i]->records();
        if (!records.has_value())
        {
            return std::unexpected(
                std::vector<Problem>{Problem{
                    "",
                    {},
                    "",
                    "",
                    "",
                    records.error()}});
        }
        loader.add(std::move(*records));
    }
    return loader.finish();
}

} // namespace sqgame
