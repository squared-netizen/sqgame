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
