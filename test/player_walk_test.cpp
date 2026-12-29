// Every screen and pane of the player shown, laid out and drawn once, in a
// first launch, an activity Android makes again (a rotation, the app left and
// come back to) and a second launch in the same process (sq.walk): what broke
// Settings here in December 2026 (squared's docs/plans/api-audit.md). And its
// settings' cards are each one a person can read (Settings::audit).

#include <stdio.h>

import std;
import sq.settings;
import sq.walk;
import sqgame.player.ui;

void
squared_main(sq::App &app)
{
    static_cast<void>(sqgame::player::install(app));
}

int
main()
{
    namespace fs = std::filesystem;
    const fs::path local = fs::temp_directory_path() / "sqgame-player-walk";
    std::error_code error;
    fs::remove_all(local, error);
    fs::create_directories(local);

    // Landscape, as Jesse's phone is held.
    sq::walk::Headless::Options options;
    options.assets = "player/sq_app/assets";
    options.local = local.string();
    options.pixel_width = 2340;
    options.pixel_height = 1080;
    sq::App app;
    sq::walk::Report report = sq::walk::walk(app, options);
    if (const sq::Settings *settings = sq::Settings::current(); settings != nullptr)
    {
        report.problems.append_range(settings->audit());
    }
    else
    {
        report.problems.emplace_back("the player has no settings");
    }
    for (const std::string &p : report.problems)
    {
        std::fprintf(stderr, "player_walk_test: %s\n", p.c_str());
    }
    std::printf("player_walk_test: %zu shown, %zu names missing, %zu problems\n", report.visited, report.missing,
                report.problems.size());
    fs::remove_all(local, error);
    return report.visited > 0 && report.ok() ? 0 : 1;
}
