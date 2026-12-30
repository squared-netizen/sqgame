// sqgame.plugin_tool's commands (tool.cppm says what each does).

module sqgame.plugin_tool;

import std;
import sq.data;
import sq.drive;
import sqgame;

namespace sqgame::plugin_tool
{

namespace
{

using sq::data::JsonValue;
using Object = JsonValue::Object;
using Array = JsonValue::Array;

JsonValue
text(std::string_view s)
{
    return JsonValue(std::string(s));
}

JsonValue
fail(std::string_view code, std::string message)
{
    return JsonValue(Object{
        {"sq", JsonValue(std::uint64_t{1})},
        {"ok", JsonValue(false)},
        {"version", text(version)},
        {"error",
         JsonValue(Object{{"code", text(code)}, {"message", JsonValue(std::move(message))}})}});
}

JsonValue
ok(JsonValue result)
{
    return JsonValue(Object{{"sq", JsonValue(std::uint64_t{1})},
                            {"ok", JsonValue(true)},
                            {"version", text(version)},
                            {"result", std::move(result)}});
}

std::string
text_at(const JsonValue *v, std::string_view key)
{
    const JsonValue *x = v != nullptr ? v->find(key) : nullptr;
    return x != nullptr && x->string_if() != nullptr ? *x->string_if() : std::string();
}

/// A setting's value as sqIDE sends it: a number may come
/// as a real (Settings keeps numbers so).
std::optional<std::int64_t>
whole_at(const JsonValue *v, std::string_view key)
{
    const JsonValue *x = v != nullptr ? v->find(key) : nullptr;
    if (x == nullptr)
    {
        return std::nullopt;
    }
    if (const auto *s = x->signed_integer_if())
    {
        return *s;
    }
    if (const auto *u = x->unsigned_integer_if())
    {
        return static_cast<std::int64_t>(*u);
    }
    if (const auto *d = x->real_if())
    {
        return static_cast<std::int64_t>(*d);
    }
    if (const auto *t = x->string_if())
    {
        std::int64_t n = 0;
        const auto [end, ec] = std::from_chars(t->data(), t->data() + t->size(), n);
        if (ec == std::errc{} && end == t->data() + t->size())
        {
            return n;
        }
    }
    return std::nullopt;
}

bool
flag_at(const JsonValue *v, std::string_view key, bool fallback)
{
    const JsonValue *x = v != nullptr ? v->find(key) : nullptr;
    if (x != nullptr && x->boolean_if() != nullptr)
    {
        return *x->boolean_if();
    }
    return fallback;
}

/// The way up the player's own window is held, as its
/// Android manifest says (android:screenOrientation):
/// "landscape", "portrait", or empty for any. The play
/// window holds the same (test-play.md section 3), so test
/// play looks as the player does: it came up upright
/// (Jesse, Dec 30).
std::string
orientation_of(const std::filesystem::path &manifest)
{
    std::ifstream in(manifest, std::ios::binary);
    const std::string xml(
        (std::istreambuf_iterator<char>(in)),
        std::istreambuf_iterator<char>());
    constexpr std::string_view key
        = "android:screenOrientation=\"";
    const std::size_t at = xml.find(key);
    if (at == std::string::npos)
    {
        return {};
    }
    const std::size_t from = at + key.size();
    const std::string value
        = xml.substr(from, xml.find('"', from) - from);
    if (value.find("andscape") != std::string::npos)
    {
        return "landscape"; // landscape, sensorLandscape,
                            // userLandscape,
                            // reverseLandscape
    }
    if (value.find("ortrait") != std::string::npos)
    {
        return "portrait";
    }
    return {};
}

/// The newest write under `dir` (its files, recursively),
/// or none.
std::filesystem::file_time_type
newest_under(const std::filesystem::path &dir)
{
    std::filesystem::file_time_type newest{};
    std::error_code ec;
    for (auto it = std::filesystem::recursive_directory_iterator(dir, ec);
         !ec && it != std::filesystem::recursive_directory_iterator();
         it.increment(ec))
    {
        if (it->is_regular_file(ec))
        {
            newest = std::max(newest, it->last_write_time(ec));
        }
    }
    return newest;
}

/// The tool's own commands, as declared (sq.declare's
/// shape): Run, Run here, Stop, Log, Validate.
Array
tool_commands()
{
    const auto arg = [](std::string_view name, std::string_view type, bool required)
    {
        return JsonValue(Object{{"name", text(name)},
                                {"type", text(type)},
                                {"required", JsonValue(required)}});
    };
    return Array{
        // On sqIDE's Home too: its Run card's Play window and Stop play
        // buttons (sqgame-plugin.md, section 2).
        JsonValue(Object{{"id", text("run")},
                         {"summary", text("Run the open campaign from its start in the play window")},
                         {"home", text("run")},
                         {"label", text("Play window")}}),
        JsonValue(Object{{"id", text("run.here")},
                         {"summary",
                          text("Run the open campaign at a site, and a cell from its corner "
                               "(x y storey)")},
                         {"arguments",
                          JsonValue(Array{arg("site", "string", true),
                                          arg("x", "integer", false),
                                          arg("y", "integer", false),
                                          arg("z", "integer", false)})}}),
        JsonValue(Object{{"id", text("stop")},
                         {"summary", text("End the game in the play window")},
                         {"home", text("run")},
                         {"label", text("Stop play")}}),
        JsonValue(Object{{"id", text("log")},
                         {"summary", text("Show the last game's crash log, if it crashed")}}),
        JsonValue(Object{{"id", text("validate")},
                         {"summary",
                          text("Load the workspace's universe and campaign and list every problem")}}),
    };
}

/// The plugin's settings, declared (sqgame-plugin.md,
/// section 4; powers as three switches, decision 79).
Array
settings()
{
    const auto toggle = [](std::string_view id, std::string_view title, bool on)
    {
        return JsonValue(Object{{"id", text(id)},
                                {"title", text(title)},
                                {"type", text("boolean")},
                                {"default", JsonValue(on)}});
    };
    return Array{
        JsonValue(Object{{"id", text("library")},
                         {"title", text("Game library from")},
                         {"type", text("choice")},
                         {"choices", JsonValue(Array{text("workspace"), text("pkg")})},
                         {"default", text("workspace")}}),
        toggle("build_first", "Build the game library first when its sources changed", true),
        toggle("power_god", "Run with god mode", false),
        toggle("power_reveal", "Run with the site revealed", false),
        toggle("power_walk_through", "Run walking through walls", false),
        JsonValue(Object{{"id", text("link_port")},
                         {"title", text("Editor link port (0: a free one each Run)")},
                         {"type", text("integer")},
                         {"least", JsonValue(std::uint64_t{0})},
                         {"most", JsonValue(std::uint64_t{65535})},
                         {"step", JsonValue(std::uint64_t{1})},
                         {"default", JsonValue(std::uint64_t{0})}}),
    };
}

struct Context
{
    std::filesystem::path workspace;
    std::filesystem::path data;
    std::string file;
    const JsonValue *settings = nullptr;
};

/// The sqgame repository the open workspace is in: the workspace
/// itself, or the nearest folder above it with player/build.lua and
/// cartridge/tree (the player is a workspace of its own inside it, and
/// Run from there plays the repository's game); else the workspace.
std::filesystem::path
game_root(const std::filesystem::path &workspace)
{
    std::error_code ec;
    for (std::filesystem::path p = workspace; !p.empty(); p = p.parent_path())
    {
        if (std::filesystem::exists(p / "player" / "build.lua", ec)
            && std::filesystem::exists(p / "cartridge" / "tree", ec))
        {
            return p;
        }
        if (p == p.parent_path())
        {
            break;
        }
    }
    return workspace;
}

/// The campaign Run plays (sqgame-plugin.md, section 2):
/// the one holding the file shown, else the first by id.
std::expected<Found, std::string>
open_campaign(const Context &c, const std::vector<Found> &all, std::string &said)
{
    std::vector<const Found *> campaigns;
    for (const Found &f : all)
    {
        if (f.kind == "campaign")
        {
            campaigns.push_back(&f);
        }
    }
    if (campaigns.empty())
    {
        return std::unexpected(
            "this workspace has no campaign (a folder with an SQ-INF/manifest.json of kind campaign)");
    }
    if (campaigns.size() > 1)
    {
        const std::filesystem::path shown = c.workspace / c.file;
        for (const Found *f : campaigns)
        {
            const std::string folder = f->folder.string() + "/";
            if (!c.file.empty() && shown.string().starts_with(folder))
            {
                said = "Running " + f->id + ", which holds the file shown.";
                return *f;
            }
        }
        said = "Running " + campaigns.front()->id + ", the first of " +
               std::to_string(campaigns.size()) + " campaigns by id.";
    }
    return *campaigns.front();
}

/// The universe and campaign (and what they need) packed
/// into the plugin's folder, in order: their paths.
std::expected<std::vector<std::string>, std::string>
pack_for_run(const Context &c, const Found &campaign, const std::vector<Found> &all)
{
    std::vector<const Found *> wanted{&campaign};
    std::set<std::string> seen;
    for (std::size_t i = 0; i < wanted.size(); ++i)
    {
        for (const std::string &need : wanted[i]->needs)
        {
            if (!seen.insert(need).second)
            {
                continue;
            }
            const auto at = std::ranges::find(all, need, &Found::id);
            if (at == all.end())
            {
                return std::unexpected(campaign.id + " needs " + need +
                                       ", which is not a folder in this workspace");
            }
            wanted.push_back(&*at);
        }
    }
    const std::filesystem::path into = c.data / "cartridges";
    std::error_code ec;
    std::filesystem::create_directories(into, ec);
    std::vector<std::string> out;
    for (const Found *f : wanted)
    {
        const std::filesystem::path packed = into / (f->id + ".sq");
        std::filesystem::remove(packed, ec);
        auto done = sq::drive::pack(f->folder, packed);
        if (!done.has_value())
        {
            return std::unexpected(std::format("packing {}: {}", f->id, done.error().what()));
        }
        out.push_back(packed.string());
    }
    return out;
}

/// The game library Run uses, and the build that must come
/// first (an empty argv when none).
struct Library
{
    std::string path;
    std::vector<std::string> build;
    /// the game's own assets, a folder; empty: none
    std::string assets;
};

std::expected<Library, std::string>
library_for(const Context &c)
{
    const std::string from = text_at(c.settings, "library");
    const std::filesystem::path player = c.workspace / "player";
    std::error_code ec;
    const bool sqgame_repo = std::filesystem::exists(player / "build.lua", ec) &&
                             std::filesystem::exists(c.workspace / "cartridge" / "tree", ec);
    if (from != "pkg" && sqgame_repo)
    {
        // The workspace's own debug build (decision 74),
        // built first when a source is newer.
        Library l;
        l.path = (player / "build" / "debug" / "libsqgame-play.so").string();
        // What the debug build staged for its APK, the dev art among it
        // (player/build.lua): the play window reads the game's assets
        // from here, as sqIDE's APK is not the game's.
        l.assets = (player / "build" / "debug-assets").string();
        const bool there = std::filesystem::exists(l.path, ec);
        bool stale = !there;
        if (there)
        {
            const auto built = std::filesystem::last_write_time(l.path, ec);
            for (const char *dir : {"player/sq_app", "player/sq_android", "cartridge/tree/sq_pkg"})
            {
                stale = stale || newest_under(c.workspace / dir) > built;
            }
            // The assets the build stages, the dev art `sqmake dev-tiles`
            // makes among them: newer than what is staged means a build
            // (which stages them, even when the library is up to date).
            const auto staged = newest_under(l.assets);
            for (const char *dir : {"player/sq_app/assets", "player/console-fonts", "dev/tiles"})
            {
                stale = stale || newest_under(c.workspace / dir) > staged;
            }
        }
        if (stale && flag_at(c.settings, "build_first", true))
        {
            l.build = {"sqmake", "-C", player.string(), "--debug", "build/debug/libsqgame-play.so"};
        }
        else if (!there)
        {
            return std::unexpected(
                "the game library is not built (" + l.path +
                "): `sqmake -C player --debug build/debug/libsqgame-play.so`, or turn on "
                "Build first in sqgame's settings");
        }
        return l;
    }
    const char *prefix = std::getenv("PREFIX");
    const std::filesystem::path installed =
        std::filesystem::path(prefix != nullptr ? prefix : "") / "lib" / "sqplugin" /
        "libsqgame-play.so";
    if (!std::filesystem::exists(installed, ec))
    {
        return std::unexpected("the game library is not installed (" + installed.string() +
                               "): pkg install sqgame");
    }
    // An installed library's assets beside it in the prefix, if any.
    const std::filesystem::path assets =
        std::filesystem::path(prefix != nullptr ? prefix : "") / "share" / "sqgame" / "assets";
    return Library{installed.string(), {},
                   std::filesystem::is_directory(assets, ec) ? assets.string() : std::string()};
}

JsonValue
run(const Context &c, const JsonValue *args, bool here)
{
    if (c.workspace.empty())
    {
        return fail("no_workspace", "open a workspace in sqIDE first");
    }
    const std::vector<Found> all = cartridges_in(c.workspace);
    std::string said;
    auto campaign = open_campaign(c, all, said);
    if (!campaign.has_value())
    {
        return fail("no_campaign", campaign.error());
    }
    Object start;
    start.emplace("version", JsonValue(std::uint64_t{1}));
    if (here)
    {
        const std::string site = text_at(args, "site");
        if (site.empty())
        {
            return fail("bad_request", "run.here: a site (compound.test), and x y storey if you like");
        }
        Object place{{"site", text(site)}};
        const auto x = whole_at(args, "x");
        const auto y = whole_at(args, "y");
        const auto z = whole_at(args, "z");
        if (x || y || z)
        {
            if (!x || !y)
            {
                return fail("bad_request", "run.here: a cell is x and y, and its storey if not 0");
            }
            place.emplace("cell", JsonValue(Array{JsonValue(*x), JsonValue(*y),
                                                  JsonValue(z.value_or(0))}));
        }
        start.emplace("start", JsonValue(std::move(place)));
    }
    else
    {
        start.emplace("start", text("campaign"));
    }
    auto library = library_for(c);
    if (!library.has_value())
    {
        return fail("no_library", library.error());
    }
    auto packed = pack_for_run(c, *campaign, all);
    if (!packed.has_value())
    {
        return fail("not_packed", packed.error());
    }
    Array cartridges;
    for (const std::string &p : *packed)
    {
        cartridges.push_back(text(p));
    }
    Array powers;
    for (const char *power : {"god", "reveal", "walk_through"})
    {
        if (flag_at(c.settings, std::string("power_") + power, false))
        {
            powers.push_back(text(power));
        }
    }
    start.emplace("library", text(library->path));
    if (const std::string way = orientation_of(
            c.workspace / "player" / "sq_android"
            / "AndroidManifest.xml");
        !way.empty())
    {
        start.emplace("orientation", text(way));
    }
    if (!library->assets.empty())
    {
        start.emplace("assets", text(library->assets));
    }
    start.emplace("cartridges", JsonValue(std::move(cartridges)));
    start.emplace("character", text("campaign"));
    start.emplace("powers", JsonValue(std::move(powers)));
    start.emplace("save", text("none"));
    if (!library->build.empty())
    {
        Array argv;
        for (const std::string &w : library->build)
        {
            argv.push_back(text(w));
        }
        start.emplace("build", JsonValue(Object{{"argv", JsonValue(std::move(argv))},
                                                {"title", text("Building the game library for Run")}}));
    }
    return ok(JsonValue(Object{{"kind", text("play")},
                               {"action", text("start")},
                               {"title", text(said.empty() ? "sqgame" : said)},
                               {"start", JsonValue(std::move(start))}}));
}

JsonValue
validate(const Context &c)
{
    if (c.workspace.empty())
    {
        return fail("no_workspace", "open a workspace in sqIDE first");
    }
    const std::vector<Found> all = cartridges_in(c.workspace);
    std::string said;
    auto campaign = open_campaign(c, all, said);
    if (!campaign.has_value())
    {
        return fail("no_campaign", campaign.error());
    }
    // Packed into a folder of its own, as Run packs them,
    // and loaded headless.
    Context scratch = c;
    scratch.data = c.data / "validate";
    auto packed = pack_for_run(scratch, *campaign, all);
    if (!packed.has_value())
    {
        return fail("not_packed", packed.error());
    }
    std::vector<Cartridge> carts;
    for (const std::string &p : *packed)
    {
        auto opened = Cartridge::open(p);
        if (!opened.has_value())
        {
            return ok(JsonValue(Object{{"kind", text("text")}, {"text", text(opened.error())}}));
        }
        carts.push_back(std::move(*opened));
    }
    std::vector<const Cartridge *> set;
    for (const Cartridge &cart : carts)
    {
        set.push_back(&cart);
    }
    Array items;
    auto content = sqgame::load(set);
    if (!content.has_value())
    {
        for (const Problem &p : content.error())
        {
            items.push_back(text(p.text()));
        }
    }
    else if (auto cat = Catalog::of(*content); !cat.has_value())
    {
        for (const std::string &p : cat.error())
        {
            items.push_back(text(p));
        }
    }
    else if (auto s = Session::start(*cat); !s.has_value())
    {
        items.push_back(text("the campaign does not start: " + s.error()));
    }
    if (items.empty())
    {
        return ok(JsonValue(Object{
            {"kind", text("text")},
            {"text", text(std::format("{} and what it needs load with no problem.", campaign->id))}}));
    }
    return ok(JsonValue(Object{{"kind", text("list")},
                               {"title", text(std::format("{}: {} problems", campaign->id, items.size()))},
                               {"items", JsonValue(std::move(items))}}));
}

JsonValue
health(const Context &c)
{
    Array lines;
    const auto line = [&](std::string_view level, std::string t, std::string advice = {})
    {
        lines.push_back(JsonValue(Object{{"level", text(level)},
                                         {"text", JsonValue(std::move(t))},
                                         {"advice", JsonValue(std::move(advice))}}));
    };
    line("ok", std::format("sqgame {} answers.", version));
    if (!c.workspace.empty())
    {
        const std::vector<Found> all = cartridges_in(c.workspace);
        const auto campaigns = std::ranges::count(all, std::string("campaign"), &Found::kind);
        line(campaigns > 0 ? "ok" : "info",
             std::format("{} campaign{} in this workspace.", campaigns, campaigns == 1 ? "" : "s"));
        auto library = library_for(c);
        if (library.has_value())
        {
            line("ok", library->build.empty() ? "The game library is ready: " + library->path
                                              : "Run builds the game library first: " + library->path);
        }
        else
        {
            line("warn", library.error());
        }
    }
    return ok(JsonValue(std::move(lines)));
}

} // namespace

std::vector<Found>
cartridges_in(const std::filesystem::path &workspace)
{
    std::vector<Found> out;
    std::error_code ec;
    auto it = std::filesystem::recursive_directory_iterator(workspace, ec);
    for (; !ec && it != std::filesystem::recursive_directory_iterator(); it.increment(ec))
    {
        const std::string name = it->path().filename().string();
        if (it->is_directory(ec)
            && (name == ".git" || name == "build" || name == "dist" || name == "plugins"
                || name == "node_modules" || it.depth() > 4))
        {
            it.disable_recursion_pending();
            continue;
        }
        if (name != "manifest.json" || it->path().parent_path().filename() != "SQ-INF")
        {
            continue;
        }
        std::ifstream in(it->path(), std::ios::binary);
        const std::string body{std::istreambuf_iterator<char>(in), {}};
        auto m = parse_manifest(body);
        if (!m.has_value())
        {
            continue;
        }
        Found f;
        f.folder = it->path().parent_path().parent_path();
        f.id = m->id;
        f.kind = std::string(kind_name(m->kind));
        for (const Requirement &r : m->needs)
        {
            f.needs.push_back(r.id);
        }
        out.push_back(std::move(f));
    }
    std::ranges::sort(out, {}, &Found::id);
    return out;
}

JsonValue
describe()
{
    Object commands;
    for (const JsonValue &c : tool_commands())
    {
        Object args;
        if (const JsonValue *list = c.find("arguments"); list != nullptr && list->array_if() != nullptr)
        {
            for (const JsonValue &a : *list->array_if())
            {
                args.emplace(text_at(&a, "name"),
                             JsonValue(Object{{"type", text(text_at(&a, "type"))},
                                              {"required", *a.find("required")}}));
            }
        }
        commands.emplace(text_at(&c, "id"),
                         JsonValue(Object{{"summary", text(text_at(&c, "summary"))},
                                          {"args", JsonValue(std::move(args))},
                                          {"result", JsonValue(Object{{"type", text("object")}})}}));
    }
    commands.emplace("health",
                     JsonValue(Object{{"summary", text("what Run would miss")},
                                      {"args", JsonValue(Object{})},
                                      {"result", JsonValue(Object{{"type", text("array")}})}}));
    return JsonValue(Object{{"sq", JsonValue(std::uint64_t{1})},
                            {"tool", text("sqgame")},
                            {"version", text(version)},
                            {"speaks", JsonValue(Array{JsonValue(std::uint64_t{1})})},
                            {"commands", JsonValue(std::move(commands))}});
}

JsonValue
manifest()
{
    Array commands = tool_commands();
    // The game's commands, from the debug build's registry:
    // listed always, run in the game (sqgame-plugin.md 3).
    if (auto game = sq::data::parse_json(debug_commands().declares()); game.has_value())
    {
        if (const JsonValue *list = game->find("command"); list != nullptr && list->array_if() != nullptr)
        {
            for (const JsonValue &c : *list->array_if())
            {
                commands.push_back(c);
            }
        }
    }
    return JsonValue(Object{
        {"format", text("squared-cartridge")},
        {"format_version", JsonValue(std::uint64_t{3})},
        {"kind", text("plugin")},
        {"id", text("plugin.sqgame")},
        {"version", text(version)},
        {"tree", text("tree/")},
        {"title", text("sqgame")},
        {"description",
         text("sqgame's editor in sqIDE: Run and Run here in the play window, and the game's "
              "debug commands while it runs.")},
        {"license", text("MIT")},
        {"consumers",
         JsonValue(Object{
             {"squared",
              JsonValue(Object{
                  {"plugin",
                   JsonValue(Object{{"program", text("sqgame")},
                                    {"play", text("sqgame-play")},
                                    {"apps", JsonValue(Array{text("dev.squared.sqide")})},
                                    {"versions", text(">=0.1 <0.2")}})},
                  {"declares",
                   JsonValue(Object{{"command", JsonValue(std::move(commands))},
                                    {"setting", JsonValue(settings())}})}})}})}});
}

JsonValue
handle(const JsonValue &request)
{
    const JsonValue *sq = request.find("sq");
    const bool one = sq != nullptr
                     && ((sq->unsigned_integer_if() != nullptr && *sq->unsigned_integer_if() == 1)
                         || (sq->signed_integer_if() != nullptr && *sq->signed_integer_if() == 1));
    if (!one)
    {
        return fail("version", "sqgame speaks sq 1");
    }
    const std::string command = text_at(&request, "command");
    const JsonValue *args = request.find("args");
    const JsonValue *context = request.find("context");
    Context c;
    c.workspace = text_at(context, "workspace");
    c.file = text_at(context, "file");
    c.data = text_at(context, "data");
    // Opened at the player (or deeper): the repository it is in.
    if (const auto root = game_root(c.workspace); root != c.workspace)
    {
        if (!c.file.empty())
        {
            c.file = std::filesystem::relative(c.workspace / c.file, root).string();
        }
        c.workspace = root;
    }
    if (c.data.empty())
    {
        // No plugin folder (a workspace's own plugin): the
        // workspace's build folder.
        c.data = c.workspace.empty() ? std::filesystem::temp_directory_path() / "sqgame-plugin"
                                     : c.workspace / "build" / "plugin";
    }
    c.settings = context != nullptr ? context->find("settings") : nullptr;
    if ((command == "run" || command == "run.here")
        && !c.workspace.empty())
    {
        // This program older than the plugin's sources in
        // the workspace: it may answer as an older plugin
        // did, as it once said "no campaign" from the
        // player (Jesse, Dec 29). Said, with the step.
        std::error_code ec;
        const auto self = std::filesystem::last_write_time(
            "/proc/self/exe",
            ec);
        if (!ec
            && newest_under(c.workspace / "plugin") > self)
        {
            return fail(
                "stale",
                "sqgame's program is older than this "
                "workspace's plugin/ sources: in "
                "sqIDE's terminal, cd "
                    + c.workspace.string()
                    + " && sqmake install-tool updates it");
        }
    }
    if (command == "run")
    {
        return run(c, args, false);
    }
    if (command == "run.here")
    {
        return run(c, args, true);
    }
    if (command == "stop" || command == "log")
    {
        return ok(JsonValue(Object{{"kind", text("play")}, {"action", text(command)}}));
    }
    if (command == "validate")
    {
        return validate(c);
    }
    if (command == "health")
    {
        return health(c);
    }
    return fail("unknown_command",
                command + ": sqgame answers run, run.here, stop, log, validate and health; the "
                          "game's own commands go to the game");
}

} // namespace sqgame::plugin_tool
