// The sqgame plugin's program (sqgame-plugin.md, section 5): describe
// lists the commands the cartridge declares; the cartridge's manifest is
// the one the program writes, with every game command declared to run in
// the game; Run with no campaign says so and starts nothing; Run and Run
// here answer `play` with the workspace's cartridges packed, the library,
// the place and the powers; a stale library is built first; Stop, Log and
// Validate answer.
#include "check.hpp"

import std;
import sq.data;
import sq.drive;
import sqgame;
import sqgame.plugin_tool;

#include "fixtures.hpp"

namespace
{

using sq::data::JsonValue;
using Object = JsonValue::Object;
namespace tool = sqgame::plugin_tool;

JsonValue
request(std::string_view command, Object args, Object context)
{
    return JsonValue(Object{{"sq", JsonValue(std::uint64_t{1})},
                            {"command", JsonValue(std::string(command))},
                            {"args", JsonValue(std::move(args))},
                            {"context", JsonValue(std::move(context))}});
}

bool
is_ok(const JsonValue &r)
{
    const JsonValue *ok = r.find("ok");
    return ok != nullptr && ok->boolean_if() != nullptr && *ok->boolean_if();
}

std::string
code_of(const JsonValue &r)
{
    const JsonValue *e = r.find("error");
    const JsonValue *c = e != nullptr ? e->find("code") : nullptr;
    return c != nullptr && c->string_if() != nullptr ? *c->string_if() : std::string();
}

std::string
str(const JsonValue *v)
{
    return v != nullptr && v->string_if() != nullptr ? *v->string_if() : std::string();
}

std::set<std::string>
ids_of(const JsonValue &manifest, bool game)
{
    std::set<std::string> out;
    const JsonValue *list = manifest.find("consumers")->find("squared")->find("declares")->find("command");
    for (const JsonValue &c : *list->array_if())
    {
        const bool plays = str(c.find("runs_in")) == "play";
        if (plays == game)
        {
            out.insert(str(game ? c.find("console") : c.find("id")));
        }
    }
    return out;
}

/// A workspace shaped as sqgame's repository: the test
/// universe and campaign, player/build.lua, cartridge/tree,
/// and a game library built after them.
std::filesystem::path
workspace(bool built)
{
    const auto ws = fixtures::work / (built ? "ws-built" : "ws-stale");
    std::filesystem::remove_all(ws);
    std::filesystem::create_directories(ws / "test" / "data");
    for (const char *c : {"universe.colony", "campaign.first-landing"})
    {
        std::filesystem::copy(std::filesystem::path("test/data") / c, ws / "test" / "data" / c,
                              std::filesystem::copy_options::recursive);
    }
    std::filesystem::create_directories(ws / "player" / "sq_app");
    std::filesystem::create_directories(ws / "cartridge" / "tree" / "sq_pkg");
    std::ofstream(ws / "player" / "build.lua") << "-- the player\n";
    std::ofstream(ws / "player" / "sq_app" / "a.cppm") << "// a source\n";
    if (built)
    {
        std::filesystem::create_directories(ws / "player" / "build" / "debug");
        std::ofstream(ws / "player" / "build" / "debug" / "libsqgame-play.so") << "not really\n";
        // Newer than the source.
        std::filesystem::last_write_time(
            ws / "player" / "build" / "debug" / "libsqgame-play.so",
            std::filesystem::last_write_time(ws / "player" / "sq_app" / "a.cppm") + std::chrono::seconds{5});
    }
    return ws;
}

} // namespace

int
main()
{
    fixtures::work_dir("plugin_tool_test");

    // describe and the manifest agree; every game command runs in the game.
    const JsonValue described = tool::describe();
    std::set<std::string> offered;
    for (const auto &[name, _] : *described.find("commands")->object_if())
    {
        offered.insert(name);
    }
    CHECK((offered == std::set<std::string>{"health", "log", "run", "run.here", "stop", "validate"}));
    const JsonValue manifest = tool::manifest();
    std::set<std::string> declared = ids_of(manifest, false);
    declared.insert("health");
    CHECK(declared == offered);
    std::set<std::string> game;
    for (const sqgame::Command &c : sqgame::debug_commands().all())
    {
        game.insert(c.name);
    }
    CHECK(ids_of(manifest, true) == game);
    CHECK(str(manifest.find("consumers")->find("squared")->find("plugin")->find("play")) == "sqgame-play");
    // The committed cartridge is the program's (`sqmake plugin` writes it).
    {
        std::ifstream in("plugins/plugin.sqgame/SQ-INF/manifest.json", std::ios::binary);
        const std::string text{std::istreambuf_iterator<char>(in), {}};
        auto committed = sq::data::parse_json(text);
        CHECK(committed.has_value());
        if (committed.has_value())
        {
            const bool same = *sq::data::write_json(*committed) == *sq::data::write_json(manifest);
            CHECK(same);
            if (!same)
            {
                std::println(std::cerr, "plugins/plugin.sqgame is stale: run `sqmake plugin`");
            }
        }
    }
    // sqdrive packs it, as `sqmake plugin` does.
    {
        const auto out = fixtures::work / "plugin.sqgame.sq";
        const auto packed = sq::drive::pack("plugins/plugin.sqgame", out);
        CHECK(packed.has_value());
        if (!packed.has_value())
        {
            std::println(std::cerr, "pack: {}", packed.error().what());
        }
    }

    // A bad request, an unknown command.
    CHECK(code_of(tool::handle(JsonValue(Object{{"sq", JsonValue(std::uint64_t{2})}}))) == "version");
    CHECK(code_of(tool::handle(request("fly", {}, {}))) == "unknown_command");

    // Run with no campaign starts nothing.
    const auto empty = fixtures::work / "empty";
    std::filesystem::create_directories(empty);
    const JsonValue none = tool::handle(request("run", {}, {{"workspace", JsonValue(empty.string())}}));
    CHECK(!is_ok(none) && code_of(none) == "no_campaign");
    CHECK(code_of(tool::handle(request("run", {}, {}))) == "no_workspace");

    // This program older than the workspace's plugin/
    // sources: Run says so, with the step (an old installed
    // program once answered "no campaign" from the player,
    // Jesse Dec 29).
    {
        const auto stale = fixtures::work / "stale";
        std::filesystem::create_directories(
            stale / "plugin");
        {
            std::ofstream(stale / "plugin" / "tool.cpp")
                << "// newer\n";
        }
        std::error_code ec;
        std::filesystem::last_write_time(
            stale / "plugin" / "tool.cpp",
            std::filesystem::file_time_type::clock::now()
                + std::chrono::hours(1),
            ec);
        const JsonValue old = tool::handle(request(
            "run",
            {},
            {{"workspace", JsonValue(stale.string())}}));
        CHECK(!is_ok(old) && code_of(old) == "stale");
    }

    // Run: play, with the cartridges packed into the plugin's folder.
    const auto ws = workspace(true);
    const auto data = fixtures::work / "data";
    const Object context{{"workspace", JsonValue(ws.string())},
                         {"data", JsonValue(data.string())},
                         {"settings", JsonValue(Object{{"power_god", JsonValue(true)}})}};
    // The player's window held landscape: the play window
    // too.
    std::filesystem::create_directories(
        ws / "player" / "sq_android");
    {
        std::ofstream(
            ws / "player" / "sq_android"
            / "AndroidManifest.xml")
            << "<activity "
               "android:name=\"dev.squared."
               "SquaredActivity\"\n"
               "    "
               "android:screenOrientation="
               "\"sensorLandscape\" />\n";
    }
    const JsonValue ran = tool::handle(request("run", {}, context));
    CHECK(is_ok(ran));
    if (is_ok(ran))
    {
        const JsonValue &result = *ran.find("result");
        CHECK(str(result.find("kind")) == "play" && str(result.find("action")) == "start");
        const JsonValue &start = *result.find("start");
        CHECK(str(start.find("start")) == "campaign");
        CHECK(
            str(start.find("orientation")) == "landscape");
        CHECK(str(start.find("library")) == (ws / "player/build/debug/libsqgame-play.so").string());
        CHECK(str(start.find("assets")) == (ws / "player/build/debug-assets").string());
        CHECK(start.find("build") == nullptr);
        const auto &carts = *start.find("cartridges")->array_if();
        CHECK_EQ(carts.size(), std::size_t{2});
        for (const JsonValue &c : carts)
        {
            CHECK(std::filesystem::exists(str(&c)));
            CHECK(sqgame::Cartridge::open(str(&c)).has_value());
        }
        const auto &powers = *start.find("powers")->array_if();
        CHECK(powers.size() == 1 && str(&powers[0]) == "god");
        CHECK(str(start.find("save")) == "none");
    }
    // Run here: the site and the cell.
    const JsonValue here = tool::handle(request(
        "run.here",
        {{"site", JsonValue(std::string("compound.test"))},
         {"x", JsonValue(std::int64_t{3})},
         {"y", JsonValue(std::int64_t{4})}},
        context));
    CHECK(is_ok(here));
    if (is_ok(here))
    {
        const JsonValue &place = *here.find("result")->find("start")->find("start");
        CHECK(str(place.find("site")) == "compound.test");
        const auto &cell = *place.find("cell")->array_if();
        CHECK(cell.size() == 3 && *cell[0].signed_integer_if() == 3 && *cell[2].signed_integer_if() == 0);
    }
    CHECK(code_of(tool::handle(request("run.here", {}, context))) == "bad_request");
    CHECK(code_of(tool::handle(request("run.here", {{"site", JsonValue(std::string("a"))},
                                                    {"x", JsonValue(std::int64_t{1})}},
                                       context)))
          == "bad_request");

    // Opened at the player, a workspace of its own: the repository's game.
    {
        const JsonValue from_player = tool::handle(request(
            "run", {},
            {{"workspace", JsonValue((ws / "player").string())}, {"data", JsonValue(data.string())}}));
        CHECK(is_ok(from_player));
        if (is_ok(from_player))
        {
            const JsonValue &start = *from_player.find("result")->find("start");
            CHECK(str(start.find("library")) == (ws / "player/build/debug/libsqgame-play.so").string());
            CHECK_EQ(start.find("cartridges")->array_if()->size(), std::size_t{2});
        }
    }
    // A library older than its sources: built first.
    const auto stale = workspace(false);
    const JsonValue building = tool::handle(request(
        "run", {}, {{"workspace", JsonValue(stale.string())}, {"data", JsonValue(data.string())}}));
    CHECK(is_ok(building));
    if (is_ok(building))
    {
        const JsonValue *build = building.find("result")->find("start")->find("build");
        CHECK(build != nullptr && build->find("argv") != nullptr);
    }
    // Dev art newer than what the build staged: built first (the build
    // stages it), though the library is newer than its sources.
    {
        const auto art = workspace(true);
        const auto lib = art / "player" / "build" / "debug" / "libsqgame-play.so";
        std::filesystem::create_directories(art / "player" / "build" / "debug-assets");
        std::ofstream(art / "player" / "build" / "debug-assets" / "a.txt") << "staged\n";
        std::filesystem::last_write_time(art / "player" / "build" / "debug-assets" / "a.txt",
                                         std::filesystem::last_write_time(lib));
        std::filesystem::create_directories(art / "dev" / "tiles" / "ultica");
        std::ofstream(art / "dev" / "tiles" / "ultica" / "tileset.json") << "{}\n";
        std::filesystem::last_write_time(art / "dev" / "tiles" / "ultica" / "tileset.json",
                                         std::filesystem::last_write_time(lib) + std::chrono::seconds{5});
        const JsonValue r = tool::handle(request(
            "run", {}, {{"workspace", JsonValue(art.string())}, {"data", JsonValue(data.string())}}));
        CHECK(is_ok(r));
        if (is_ok(r))
        {
            CHECK(r.find("result")->find("start")->find("build") != nullptr);
        }
    }
    // Build first off, and nothing built: said.
    const JsonValue unbuilt = tool::handle(request(
        "run", {},
        {{"workspace", JsonValue(stale.string())},
         {"data", JsonValue(data.string())},
         {"settings", JsonValue(Object{{"build_first", JsonValue(false)}})}}));
    CHECK(code_of(unbuilt) == "no_library");
    // pkg, not installed: said.
    const JsonValue pkg = tool::handle(request(
        "run", {},
        {{"workspace", JsonValue(ws.string())},
         {"settings", JsonValue(Object{{"library", JsonValue(std::string("pkg"))}})}}));
    CHECK(code_of(pkg) == "no_library");

    // Stop and Log.
    const JsonValue stopped = tool::handle(request("stop", {}, context));
    CHECK(is_ok(stopped) && str(stopped.find("result")->find("action")) == "stop");
    CHECK(str(tool::handle(request("log", {}, context)).find("result")->find("action")) == "log");

    // Validate: the test campaign loads.
    const JsonValue valid = tool::handle(request("validate", {}, context));
    CHECK(is_ok(valid) && str(valid.find("result")->find("kind")) == "text");
    // Health.
    CHECK(is_ok(tool::handle(request("health", {}, context))));
    return checks_done("plugin_tool_test");
}
