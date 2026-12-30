// sqgame: test play's entry (sqIDE's play window;
// test-play.md, sections 1 and 2). How the player meets
// Android is squared's own platform layer; this is what the
// player adds: sqIDE's host loads the debug build's library
// in the play window's process and asks for its Play
// (sq_app/src/play_window.cppm), which calls this with the
// activity Android made.
//
// The game's files are then files/play/ in sqIDE's app
// (decision 69), its assets the start file's folder (the
// process's APK is sqIDE's), and its Console's bridge takes
// the start file's port and secret, made for this Run by
// sqIDE, which connects as soon as the game announces itself
// (editor-link.md, section 1).

#include <android/log.h>
#include <android/native_activity.h>
#include <sys/stat.h>

import sq.android;
import sqgame.player.play_window;
import sqgame.player.start_file;
import std;

// Test play: the start file the game starts from (sq_app/src/main.cpp).
void
sqgame_set_test_play(const char *start_file);

namespace
{

void
play_on_create(void *activity_pointer, const void *saved_state,
               std::size_t saved_state_size) noexcept
{
    auto *activity = static_cast<ANativeActivity *>(activity_pointer);
    const std::string root =
        std::string(activity->internalDataPath != nullptr ? activity->internalDataPath : "")
        + "/play";
    ::mkdir(root.c_str(), 0700);
    const std::string start = root + "/start.json";
    const auto read = sqgame::player::load_start_file(start);
    sq::android::RunPlace place{.files = root};
    if (read.has_value())
    {
        place.assets = read->assets;
        place.console_port = read->bridge_port;
        place.console_secret = read->bridge_secret;
    }
    else
    {
        // The game says why on its own screen (the model reads it again).
        __android_log_print(ANDROID_LOG_WARN, "sqgame", "test play: %s", read.error().c_str());
    }
    sqgame_set_test_play(start.c_str());
    sq::android::create_in(activity, saved_state, saved_state_size, place);
}

/// Given to the library's Play as the process starts (in the
/// app's own library too, where nothing calls it).
[[maybe_unused]] const bool play_entry_set = []
{
    sqgame::player::play_window::set_entry(&play_on_create);
    return true;
}();

} // namespace
