// Test play on the desktop build (test-play.md, sections 3
// to 7): the start file read, each field missing or wrong
// refused by name; a start from it straight into play at
// Run here's site and cell, with its three powers on and
// nothing saved; the game ending ends the window; the game
// library answers squared.play; a start file the game
// refuses shows why on the title.
#include "check.hpp"

import std;
import sq.app;
import sq.assets;
import sq.dev;
import sq.drive;
import sq.files;
import sq.graphics;
import sq.messaging;
import sq.plugin;
import sq.stage;
import sqgame;
import sqgame.player.model;
import sqgame.player.play_window;
import sqgame.player.start_file;
import sqgame.player.ui;

#include "fixtures.hpp"

void
squared_main(sq::App &app)
{
    CHECK(sqgame::player::install(app));
}

namespace
{

using namespace sqgame;
using namespace sqgame::player;
using namespace fixtures;
using Steady = std::chrono::steady_clock;

constexpr int pixel_width = 2340;
constexpr int pixel_height = 1080;

void
ignore(void * /*context*/, std::string_view /*line*/) noexcept
{
}

struct Platform
{
    explicit Platform(const std::string &local)
        : files(roots_at(local))
        , cache(files)
        , runtime{graphics, files, cache}
    {
        sq::graphics::ContextConfig config;
        config.logical_width = pixel_width;
        config.logical_height = pixel_height;
        CHECK(graphics.create(config));
    }

    static sq::files::PosixFileSystemRoots
    roots_at(const std::string &local)
    {
        sq::files::PosixFileSystemRoots roots;
        roots.internal_root = "no-such-directory";
        roots.local_root = local;
        return roots;
    }

    sq::graphics::Context graphics;
    sq::files::PosixFileSystem files;
    sq::assets::AssetManager cache;
    sq::app::Runtime runtime;

    void
    open(sq::App &app)
    {
        app.set_report({.write = ignore, .context = nullptr});
        app.set_saved_state({});
        CHECK(app.create(runtime));
        app.surface_created(graphics);
        app.resize(pixel_width, pixel_height);
    }

    void
    frame(sq::App &app)
    {
        app.update(std::chrono::milliseconds(16));
        app.render(graphics);
    }
};

template <typename F>
bool
pump(Platform &p, sq::App &app, F done, int ms = 5000)
{
    const auto until = Steady::now() + std::chrono::milliseconds(ms);
    while (Steady::now() < until)
    {
        p.frame(app);
        if (done())
        {
            return true;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(4));
    }
    return done();
}

/// A good start file, as sqIDE writes one.
std::string
good_start(std::string_view start)
{
    // Packed, as the sqgame tool packs a workspace's folders
    // before each Run (decision 77).
    static const auto universe
        = std::filesystem::absolute(pack_folder("test/data/universe.colony"));
    static const auto campaign
        = std::filesystem::absolute(pack_folder("test/data/campaign.first-landing"));
    return std::format(
        R"({{"version": 1, "library": "/data/x/libsqgame-play.so",
 "cartridges": ["{}", "{}"], "start": {}, "character": "campaign",
 "powers": ["god", "reveal", "walk_through"], "save": "none",
 "bridge": {{"port": 30123, "secret": "0123456789abcdef0123456789abcdef"}}}})",
        universe.string(),
        campaign.string(),
        start);
}

/// Each field missing or wrong is refused with its name.
void
start_file_fields()
{
    const auto good = read_start_file(good_start(R"({"site": "compound.test", "cell": [3, 4, 0]})"));
    CHECK(good.has_value());
    if (good.has_value())
    {
        CHECK_EQ(good->cartridges.size(), std::size_t{2});
        CHECK(good->start.site == "compound.test" && good->start.has_cell);
        CHECK(good->start.x == 3 && good->start.y == 4 && good->start.z == 0);
        CHECK_EQ(good->powers.size(), std::size_t{3});
        CHECK(!good->save);
        CHECK_EQ(good->bridge_port, std::uint16_t{30123});
    }
    const auto campaign = read_start_file(good_start(R"("campaign")"));
    CHECK(campaign.has_value() && campaign->start.site.empty());
    const auto refused = [](std::string text, std::string_view field)
    {
        const auto read = read_start_file(text);
        CHECK(!read.has_value());
        if (!read.has_value())
        {
            CHECK(read.error().starts_with(field));
        }
    };
    const std::string base = good_start(R"("campaign")");
    const auto without = [&](std::string_view from, std::string_view to)
    {
        std::string s = base;
        const auto at = s.find(from);
        CHECK(at != std::string::npos);
        s.replace(at, from.size(), to);
        return s;
    };
    refused(without(R"("version": 1)", R"("version": 2)"), "version");
    refused(without(R"("version": 1, )", ""), "version");
    refused(without(R"("library": "/data/x/libsqgame-play.so")", R"("library": "lib.so")"), "library");
    refused(without(R"("start": "campaign")", R"("start": "here")"), "start");
    refused(without(R"("start": "campaign")", R"("start": {"cell": [1, 2, 3]})"), "start");
    refused(without(R"("character": "campaign")", R"("character": 12)"), "character");
    refused(without(R"("powers": ["god", "reveal", "walk_through"])", R"("powers": ["fly"])"), "powers");
    refused(without(R"("save": "none")", R"("save": "yes")"), "save");
    refused(without(R"("port": 30123)", R"("port": 0)"), "bridge");
    // The game's assets folder: optional, absolute.
    CHECK(read_start_file(base).has_value() && read_start_file(base)->assets.empty());
    const auto with_assets = read_start_file(
        without(R"("save": "none")", R"("save": "none", "assets": "/w/player/build/debug-assets")"));
    CHECK(with_assets.has_value() && with_assets->assets == "/w/player/build/debug-assets");
    refused(without(R"("save": "none")", R"("save": "none", "assets": "build/debug-assets")"), "assets");
    refused(without(R"("secret": "0123456789abcdef0123456789abcdef")", R"("secret": "short")"), "bridge");
    refused("[1, 2]", "the start file");
    refused("not json", "the start file");
}

/// The library's Play: squared.play version 1.
void
library_answers_play()
{
    sq::plugin::Library &library = play_window::make();
    CHECK(library.id() == "sqgame-play");
    const auto *play = static_cast<const sq::plugin::Play *>(
        library.query(sq::plugin::play_interface, sq::plugin::play_version));
    CHECK(play != nullptr && play->on_create != nullptr);
    CHECK(library.query(sq::plugin::play_interface, sq::plugin::play_version + 1) == nullptr);
    // The entry the platform layer sets is what on_create runs.
    static int calls = 0;
    play_window::set_entry([](void *, const void *, std::size_t) noexcept { ++calls; });
    if (play != nullptr)
    {
        play->on_create(nullptr, nullptr, 0);
    }
    CHECK_EQ(calls, 1);
    play_window::set_entry(nullptr);
}

std::string
console_answer(Platform &p, sq::App &app, std::string_view line)
{
    const std::int64_t before = app.telegraph().value(keys::console_seq).value_or(0);
    static_cast<void>(app.telegraph().do_(keys::command, line));
    pump(p, app, [&] { return app.telegraph().value(keys::console_seq).value_or(0) > before; });
    return std::string(app.telegraph().value(keys::console).value_or(""));
}

} // namespace

int
main()
{
    work_dir("test_play_test");
    start_file_fields();
    library_answers_play();

    // A start from the file: straight into play.
    const auto local = std::filesystem::absolute(work / "play");
    std::filesystem::create_directories(local);
    const auto start = local / "start.json";
    {
        std::ofstream out(start, std::ios::binary);
        out << good_start(R"({"site": "compound.test", "cell": [3, 4, 0]})");
    }
    set_test_play(start.string());
    Platform platform(local.string());
    sq::App app;
    platform.open(app);
    const bool playing = pump(platform, app, [&] { return app.stage.top_name() == "play"; });
    CHECK(playing);
    if (!playing)
    {
        std::println(std::cerr, "top {} message: {}", app.stage.top_name(),
                     app.telegraph().value(keys::message).value_or(""));
    }
    CHECK(app.telegraph().value(keys::playing).value_or(false));
    // The three powers are on: typed again, each goes off.
    // An answer too large for the link says so, never
    // nothing
    // (`commands` sent to the model: Jesse, Dec 30).
    CHECK(
        console_answer(platform, app, "commands")
            .find("bytes, more than")
        != std::string::npos);
    CHECK(console_answer(platform, app, "god").starts_with("god mode off"));
    CHECK(console_answer(platform, app, "walk_through").starts_with("walls stop you again"));
    // Run here's cell: the player character stands on the
    // site's corner plus 3 4 0 (the compound is at 2000 1500).
    const std::string spawned = console_answer(platform, app, "spawn hound 1");
    std::int32_t x = 0;
    std::int32_t y = 0;
    const auto at = spawned.find(" at ");
    CHECK(at != std::string::npos);
    if (at != std::string::npos)
    {
        std::istringstream in(spawned.substr(at + 4));
        in >> x >> y;
    }
    CHECK(std::abs(x - 2003) <= 1 && std::abs(y - 1504) <= 1);
    // Nothing saved: no slot, no save file.
    CHECK(!std::filesystem::exists(local / "saves" / "test-campaign.first-landing.sq"));
    // The game ending ends the window.
    CHECK(!app.quit_requested());
    static_cast<void>(app.telegraph().do_(keys::to_title));
    CHECK(pump(platform, app, [&] { return app.quit_requested(); }));
    CHECK(!std::filesystem::exists(local / "saves" / "test-campaign.first-landing.sq"));
    app.dispose();
    return checks_done("test_play_test");
}
