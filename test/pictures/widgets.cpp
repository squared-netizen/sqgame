// The player's own widgets, as pictures for the GUI editor: the player with
// a game under way, drawn by the backend a phone draws with (off screen,
// window.cpp), each custom widget of the screen saved alone into
// player/widgets (sq::save_widget_pictures). sqIDE's GUI editor shows them
// where a layout names them, since their C++ runs only in the player.
//
//   SQGAME_PICTURES=1 sqmake widgets     writes player/widgets/*.png, *.json
//
// Run it again when the HUD's look changes. On a phone, the running game's
// Console does the same: `widgets DIRECTORY`.
#include "../check.hpp"

#include <stdlib.h>

import std;
import sq.app;
import sq.assets;
import sq.files;
import sq.drive;
import sq.graphics;
import sq.stage;
import sqgame;
import sqgame.player.library;
import sqgame.player.model;
import sqgame.player.ui;

#include "../fixtures.hpp"

void
squared_main(sq::App &app)
{
    CHECK(sqgame::player::install(app));
}

namespace
{

using namespace sqgame::player;
using namespace fixtures;

constexpr int pixel_width = 2340;
constexpr int pixel_height = 1080;

/// Frames until `done`, or about `ms` milliseconds.
template <typename F>
bool
pump(sq::App &app, sq::graphics::Context &graphics, F done, int ms = 10000)
{
    using Clock = std::chrono::steady_clock;
    const auto until = Clock::now() + std::chrono::milliseconds(ms);
    while (!done() && Clock::now() < until)
    {
        app.update(std::chrono::milliseconds(16));
        app.render(graphics);
        std::this_thread::sleep_for(std::chrono::milliseconds(4));
    }
    return done();
}

std::string
said(sq::App &app)
{
    return std::string(app.telegraph().value(keys::message).value_or(""));
}

} // namespace

int
main(int argc, char **argv)
{
    const std::filesystem::path out = argc > 1 ? argv[1] : "player/widgets";
    work_dir("widgets");
    const auto universe = pack_folder("test/data/universe.colony");
    const auto campaign = pack_folder("test/data/campaign.first-landing");
    const auto local = std::filesystem::absolute(work / "local");
    std::filesystem::create_directories(local);

    sq::graphics::Context graphics;
    sq::graphics::ContextConfig config;
    config.logical_width = pixel_width;
    config.logical_height = pixel_height;
    config.native_window = &graphics; // any: window.cpp makes the surface
    if (!graphics.create(config))
    {
        std::println(std::cerr, "widgets: no GLES 3.0 here");
        return 1;
    }
    sq::files::PosixFileSystemRoots roots;
    roots.internal_root = argc > 2 ? argv[2] : std::filesystem::absolute(work / "assets").string();
    roots.local_root = local.string();
    sq::files::PosixFileSystem files(roots);
    sq::assets::AssetManager cache(files);
    sq::app::Runtime runtime{graphics, files, cache};
    sq::App app;
    if (!app.create(runtime))
    {
        return 1;
    }
    app.surface_created(graphics);
    app.density_changed(450);
    app.resize(pixel_width, pixel_height);
    pump(app, graphics, [&] { return app.stage.top_name() == "title"; });
    for (const auto &[file, what] : {std::pair{universe, "Imported universe"},
                                     std::pair{campaign, "Imported campaign"}})
    {
        static_cast<void>(app.telegraph().do_(
            keys::import_file, std::string_view(std::filesystem::absolute(file).string())));
        CHECK(pump(app, graphics, [&] { return said(app).starts_with(what); }));
    }
    static_cast<void>(
        app.telegraph().do_(keys::new_game, std::string_view("campaign.first-landing")));
    CHECK(pump(app, graphics, [&] {
        return app.stage.top_name() == "play" && seen_play().view.width > 0
               && seen_play().info.has("keys");
    }));
    pump(app, graphics, [] { return false; }, 1500); // the map's first turns drawn

    std::vector<std::string> written;
    struct Saving
    {
        const std::filesystem::path &out;
        std::vector<std::string> &written;
        bool done = false;
    } saving{out, written};
    CHECK(app.stage.picture_widgets(
        [](void *context, std::span<const sq::WidgetPicture> pictures) noexcept
        {
            auto &s = *static_cast<Saving *>(context);
            s.written = sq::save_widget_pictures(pictures, s.out);
            s.done = true;
        },
        &saving));
    CHECK(pump(app, graphics, [&] { return saving.done; }));
    for (const std::string &name : written)
    {
        std::println("  {}", name);
    }
    std::println("{} widgets in {}", written.size(), out.string());

    // The whole screen beside them, to compare: SQGAME_SHOT=FILE.png.
    if (const char *shot = ::getenv("SQGAME_SHOT"); shot != nullptr)
    {
        std::vector<std::uint8_t> rgba(static_cast<std::size_t>(pixel_width) * pixel_height * 4);
        CHECK(graphics.read_pixels(0, 0, pixel_width, pixel_height, rgba));
        const auto png = sq::graphics::encode_png(pixel_width, pixel_height, rgba);
        std::ofstream file(shot, std::ios::binary);
        file.write(reinterpret_cast<const char *>(png.data()),
                   static_cast<std::streamsize>(png.size()));
    }
    app.quit();
    app.dispose();
    return written.empty() ? 1 : 0;
}
