// sqgame.player.start_file: test play's start file
// (test-play.md, section 3), which sqIDE writes before
// every Run and the play window reads: which game library,
// which cartridges, where to start, which powers, and the
// editor link's port and secret.
//
// JSON, every number whole. A field missing or wrong is
// refused with its name, so the play window can say why
// instead of starting.

export module sqgame.player.start_file;

import std;
import sq.data;

export namespace sqgame::player
{

/// The start file's version this game reads.
inline constexpr std::int64_t start_file_version = 1;

/// Where a test play starts: the campaign's own start, or
/// Run here's site and, if given, a cell from its corner.
struct StartPlace
{
    /// empty: the campaign's start
    std::string site;
    bool has_cell = false;
    std::int32_t x = 0;
    std::int32_t y = 0;
    std::int32_t z = 0;
};

/// A start file, read.
struct TestStart
{
    std::int64_t version = start_file_version;
    /// the game library's absolute path
    std::string library;
    /// the universe's, the campaign's and the add-ons'
    /// paths, packed or as folders, in order
    std::vector<std::string> cartridges;
    StartPlace start;
    /// "campaign": the campaign's own player character
    std::string character = "campaign";
    /// test powers to turn on from the first turn
    std::vector<std::string> powers;
    /// false ("none"): nothing is saved unless `save` is
    /// typed
    bool save = false;
    std::uint16_t bridge_port = 0;
    std::string bridge_secret;
    /// the folder of the game's own assets (the debug build's
    /// staged ones, build/debug-assets), absolute; empty: none
    /// named, and the play window reads the host APK's
    std::string assets;
};

/// The powers a start can turn on (test-play.md, section 6).
inline constexpr std::array<std::string_view, 3> start_powers{
    "god",
    "reveal",
    "walk_through"};

/// `text` read as a start file; why not, naming the field.
[[nodiscard]] std::expected<TestStart, std::string>
read_start_file(std::string_view text);

/// The file at `path` read as a start file.
[[nodiscard]] std::expected<TestStart, std::string>
load_start_file(const std::filesystem::path &path);

} // namespace sqgame::player

namespace sqgame::player
{

namespace
{

using sq::data::JsonValue;

std::optional<std::int64_t>
whole(const JsonValue &v)
{
    if (const auto *s = v.signed_integer_if())
    {
        return *s;
    }
    if (const auto *u = v.unsigned_integer_if())
    {
        if (*u <= static_cast<std::uint64_t>(
                std::numeric_limits<std::int64_t>::max()))
        {
            return static_cast<std::int64_t>(*u);
        }
    }
    return std::nullopt;
}

bool
good_secret(std::string_view s)
{
    return s.size() >= 16 && s.size() <= 64
           && std::ranges::all_of(
               s,
               [](char c)
               {
                   return (c >= '0' && c <= '9')
                          || (c >= 'a' && c <= 'z')
                          || (c >= 'A' && c <= 'Z');
               });
}

} // namespace

std::expected<TestStart, std::string>
read_start_file(std::string_view text)
{
    auto parsed = sq::data::parse_json(text);
    if (!parsed.has_value())
    {
        return std::unexpected(std::format(
            "the start file is not JSON: {}",
            parsed.error().what()));
    }
    const JsonValue &doc = *parsed;
    if (doc.object_if() == nullptr)
    {
        return std::unexpected("the start file is not an object");
    }
    const auto field = [&](std::string_view name) { return doc.find(name); };
    TestStart out;
    // version
    const JsonValue *version = field("version");
    const auto v = version != nullptr ? whole(*version) : std::nullopt;
    if (!v)
    {
        return std::unexpected("version: missing, or not a whole number");
    }
    if (*v != start_file_version)
    {
        return std::unexpected(std::format(
            "version: {} is a start file this game does not read (it reads {})",
            *v,
            start_file_version));
    }
    out.version = *v;
    // library
    const JsonValue *library = field("library");
    if (library == nullptr || library->string_if() == nullptr
        || library->string_if()->empty()
        || library->string_if()->front() != '/')
    {
        return std::unexpected("library: missing, or not an absolute path");
    }
    out.library = *library->string_if();
    // cartridges
    const JsonValue *carts = field("cartridges");
    if (carts == nullptr || carts->array_if() == nullptr
        || carts->array_if()->empty())
    {
        return std::unexpected(
            "cartridges: missing, or not a list of paths");
    }
    for (const JsonValue &c : *carts->array_if())
    {
        if (c.string_if() == nullptr || c.string_if()->empty())
        {
            return std::unexpected("cartridges: each is a path");
        }
        out.cartridges.push_back(*c.string_if());
    }
    // start
    const JsonValue *start = field("start");
    if (start == nullptr)
    {
        return std::unexpected("start: missing");
    }
    if (const std::string *word = start->string_if())
    {
        if (*word != "campaign")
        {
            return std::unexpected(
                "start: \"campaign\", or a place {\"site\", \"cell\"}");
        }
    }
    else if (start->object_if() != nullptr)
    {
        const JsonValue *site = start->find("site");
        if (site == nullptr || site->string_if() == nullptr
            || site->string_if()->empty())
        {
            return std::unexpected("start: a place names its site");
        }
        out.start.site = *site->string_if();
        if (const JsonValue *cell = start->find("cell"); cell != nullptr)
        {
            const JsonValue::Array *xyz = cell->array_if();
            if (xyz == nullptr || xyz->size() != 3)
            {
                return std::unexpected("start: cell is [x, y, z]");
            }
            std::array<std::int32_t, 3> n{};
            for (std::size_t i = 0; i < 3; ++i)
            {
                const auto w = whole((*xyz)[i]);
                if (!w || *w < -1000000 || *w > 1000000)
                {
                    return std::unexpected("start: cell is [x, y, z], whole numbers");
                }
                n[i] = static_cast<std::int32_t>(*w);
            }
            out.start.has_cell = true;
            out.start.x = n[0];
            out.start.y = n[1];
            out.start.z = n[2];
        }
    }
    else
    {
        return std::unexpected(
            "start: \"campaign\", or a place {\"site\", \"cell\"}");
    }
    // character
    if (const JsonValue *ch = field("character"); ch != nullptr)
    {
        if (ch->string_if() == nullptr || *ch->string_if() != "campaign")
        {
            return std::unexpected(
                "character: only the campaign's own (\"campaign\") for now");
        }
    }
    // powers
    if (const JsonValue *powers = field("powers"); powers != nullptr)
    {
        if (powers->array_if() == nullptr)
        {
            return std::unexpected("powers: a list");
        }
        for (const JsonValue &p : *powers->array_if())
        {
            const std::string *name = p.string_if();
            if (name == nullptr
                || std::ranges::find(start_powers, *name) == start_powers.end())
            {
                return std::unexpected(
                    "powers: each is god, reveal or walk_through");
            }
            out.powers.push_back(*name);
        }
    }
    // save
    if (const JsonValue *save = field("save"); save != nullptr)
    {
        if (save->string_if() == nullptr
            || (*save->string_if() != "none" && *save->string_if() != "slot"))
        {
            return std::unexpected("save: \"none\" or \"slot\"");
        }
        out.save = *save->string_if() == "slot";
    }
    // bridge
    const JsonValue *bridge = field("bridge");
    if (bridge == nullptr || bridge->object_if() == nullptr)
    {
        return std::unexpected("bridge: missing, or not {\"port\", \"secret\"}");
    }
    const JsonValue *port = bridge->find("port");
    const auto p = port != nullptr ? whole(*port) : std::nullopt;
    if (!p || *p < 1 || *p > 65535)
    {
        return std::unexpected("bridge: port is 1 to 65535");
    }
    out.bridge_port = static_cast<std::uint16_t>(*p);
    const JsonValue *secret = bridge->find("secret");
    if (secret == nullptr || secret->string_if() == nullptr
        || !good_secret(*secret->string_if()))
    {
        return std::unexpected("bridge: secret is 16 to 64 letters and digits");
    }
    out.bridge_secret = *secret->string_if();
    // assets (optional)
    if (const JsonValue *assets = field("assets"); assets != nullptr)
    {
        if (assets->string_if() == nullptr || assets->string_if()->empty()
            || assets->string_if()->front() != '/')
        {
            return std::unexpected("assets: not an absolute path");
        }
        out.assets = *assets->string_if();
    }
    return out;
}

std::expected<TestStart, std::string>
load_start_file(const std::filesystem::path &path)
{
    std::ifstream in(path, std::ios::binary);
    if (!in)
    {
        return std::unexpected("no start file at " + path.string());
    }
    std::string text((std::istreambuf_iterator<char>(in)),
                     std::istreambuf_iterator<char>());
    return read_start_file(text);
}

} // namespace sqgame::player
