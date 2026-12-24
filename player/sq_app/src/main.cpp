// sqgame: the player program (player-app.md).
//
// This file is YOURS (ownership class: seeded).
//
// squared_main runs once, when the first window is up:
// sqgame.player.ui sets up the screens, Settings and the
// model, and pushes the title screen.

import squared;
import sqgame.player.ui;
#if defined(SQUARED_CONSOLE) && defined(SQGAME_CONSOLE)
import sq.console;
#endif

void
squared_main(sq::App &app)
{
    static_cast<void>(sqgame::player::install(app));
}

#if defined(SQUARED_CONSOLE) && defined(SQGAME_CONSOLE)
/// The debug build's Console, once the template has made
/// it (sq_android/entry.cpp): sqgame's commands on it.
void
sqgame_console(sq::console::Console &console)
{
    sqgame::player::connect_console(console);
}
#endif

/// Test play (sq_android/entry.cpp, in sqIDE's play
/// window): the start file the game starts from, before
/// squared_main.
void
sqgame_set_test_play(const char *start_file)
{
    sqgame::player::set_test_play(start_file != nullptr ? start_file : "");
}

#if defined(SQUARED_CONSOLE) && defined(SQGAME_CONSOLE)
/// A console command waits for the model's answer: the
/// bridge holds its end mark (sq_android/entry.cpp).
bool
sqgame_console_busy() noexcept
{
    return sqgame::player::console_busy();
}
#endif
