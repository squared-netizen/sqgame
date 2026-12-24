// sqgame.player.play_window: the game as a library for
// sqIDE's play window (test-play.md, sections 1 and 2).
//
// The debug build links its own objects a second time as
// libsqgame-play.so (build.lua's app.play); sqIDE's host
// loads it in the play window's process through squared's
// sq.plugin and asks for its Play, whose on_create runs the
// activity Android made, as the player app's own entry does.
// The platform layer (sq_android/entry.cpp) sets that entry
// here, so this module names no Android type.

export module sqgame.player.play_window;

import std;
import sq.plugin;

export namespace sqgame::player::play_window
{

/// The activity's entry in test play (entry.cpp's): the
/// activity, its saved state and that state's size.
using Entry = void (*)(void *activity, const void *saved, std::size_t size) noexcept;

/// Set by the platform layer as the process starts.
void
set_entry(Entry entry) noexcept;

/// The library's object, made once (build.lua names it).
sq::plugin::Library &
make();

} // namespace sqgame::player::play_window

namespace sqgame::player::play_window
{

namespace
{

Entry the_entry = nullptr;

void
on_create(void *activity, const void *saved, std::size_t size) noexcept
{
    if (the_entry != nullptr)
    {
        the_entry(activity, saved, size);
    }
}

class Game final : public sq::plugin::Library
{
public:
    [[nodiscard]] std::string_view
    id() const noexcept override
    {
        return "sqgame-play";
    }

    [[nodiscard]] void *
    query(std::string_view interface_id, std::uint32_t version) noexcept override
    {
        if (interface_id == sq::plugin::play_interface
            && version == sq::plugin::play_version)
        {
            return &play_;
        }
        return nullptr;
    }

private:
    sq::plugin::Play play_{.on_create = &on_create};
};

} // namespace

void
set_entry(Entry entry) noexcept
{
    the_entry = entry;
}

sq::plugin::Library &
make()
{
    static Game game;
    return game;
}

} // namespace sqgame::player::play_window
