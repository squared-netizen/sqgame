// sqgame.player.model: the game on squared's model thread
// (player-app.md, sections 2, 4 to 7; hud.md, sections 3
// to 7).
//
// The UI sends gestures and taps as telegrams; the model
// turns them into acts through the binding sets, runs the
// turn, and publishes the bubble view as the snapshot
// "sqgame.view" (bubble-view.md), with the words the HUD
// shows (the log, the inspect pane, the lists of the menu
// screens) in a second snapshot, "sqgame.info", and the
// record names the renderer maps through the tileset in a
// third, "sqgame.names". Nothing here waits on the UI.
export module sqgame.player.model;

import std;
import sq.memory;
import sq.messaging;
import sq.stage;
import sqgame;
import sqgame.player.library;
import sqgame.player.start_file;

export namespace sqgame::player
{

namespace keys
{

using sq::messaging::do_;
using sq::messaging::Key;
using sq::messaging::state;

// What the UI asks for.
constexpr Key<std::string_view, do_> new_game{"game.new"};
constexpr Key<void, do_> continue_game{"game.continue"};
/// test play (sqIDE's play window): the start file's path
/// (test-play.md, section 3)
constexpr Key<std::string_view, do_> test_play{"game.test_play"};
constexpr Key<std::string_view, do_> load{"game.load"};
constexpr Key<void, do_> save{"game.save"};
constexpr Key<void, do_> to_title{"game.to_title"};
/// a swipe key: key * 16 + direction (0 N to 7 NW), or
/// key * 16 + 15 for a tap
constexpr Key<std::int64_t, do_> key{"game.key"};
/// the pad: 0 to 7 a step, -1 a wait, -2 rest
constexpr Key<std::int64_t, do_> pad{"game.pad"};
/// a map tap: the window cell, x * 65536 + y
constexpr Key<std::int64_t, do_> tap{"game.tap"};
/// Back while choosing a target or inspecting
constexpr Key<void, do_> cancel{"game.cancel"};
/// the window's size in cells: width * 65536 + height
constexpr Key<std::int64_t, do_> window{"game.window"};
/// a console line (the debug build)
constexpr Key<std::string_view, do_> command{
    "game.command"};
/// a path in shared storage to copy in
constexpr Key<std::string_view, do_> import_file{
    "library.import"};
/// "<id>\t<path>": a cartridge or save copied out
constexpr Key<std::string_view, do_> export_file{
    "library.export"};
/// a folder in shared storage for the crash log
constexpr Key<std::string_view, do_> export_crash{
    "library.export_crash"};
/// a folder in shared storage for the dead player
/// character's record (death.md, section 2)
constexpr Key<std::string_view, do_> export_life{
    "game.export_life"};
constexpr Key<void, do_> rescan{"library.scan"};
/// the attack window (Jesse, 2026-12-24): its line `i`
/// thrown at the aimed cell
constexpr Key<std::int64_t, do_> attack_pick{"game.attack_pick"};
/// the attack window's Move: the pad moves the player
/// character again
constexpr Key<void, do_> aim_off{"game.aim_off"};
/// a look pane card's action button: the thing's place in
/// the pane * 16 + the action's place on its card
constexpr Key<std::int64_t, do_> inspect_do{"game.inspect_do"};
/// the attack window's arranging: "up", "down", "hide" or
/// "show", a tab, and the line's key
constexpr Key<std::string_view, do_> attack_arrange{"game.attack_arrange"};
/// the character sheet (sheets.md): a word and its
/// arguments, space-separated: "item <id>" opens an item's
/// card, "move <id>" its Move to list, "do <n>" and
/// "move_do <n>" press their line, "hand_do <hand> <n>"
/// a Hands view button, "close"; "loadout_save <name>",
/// "loadout_switch <i>", "loadout_rename <i> <name>",
/// "loadout_delete <i>"; "transfer <dx> <dy>" opens the
/// transfer pane on a cell beside, "transfer_off"; "rule
/// <container> <pocket> <priority> <manual> <allow> <block>"
/// (lists comma-separated, "-" for none)
constexpr Key<std::string_view, do_> sheet{"game.sheet"};

// What the model says.
constexpr Key<bool, state> playing{"game.playing"};
/// a line for the player: a refusal, "Saved", an error
constexpr Key<std::string_view, state> message{
    "game.message"};
constexpr Key<std::int64_t, state> message_seq{
    "game.message_seq"};
/// a screen an action asks the UI to open (inventory,
/// log, map, character, social, settings, action_pane,
/// pause, console)
constexpr Key<std::string_view, state> screen{
    "game.screen"};
constexpr Key<std::int64_t, state> screen_seq{
    "game.screen_seq"};
/// a console command's answer
constexpr Key<std::string_view, state> console{
    "game.console"};
constexpr Key<std::int64_t, state> console_seq{
    "game.console_seq"};

} // namespace keys

inline constexpr sq::messaging::SnapshotKey view_snapshot{
    "sqgame.view"};
inline constexpr sq::messaging::SnapshotKey info_snapshot{
    "sqgame.info"};
inline constexpr sq::messaging::SnapshotKey names_snapshot{
    "sqgame.names"};

/// Turns between autosaves (ours: five game minutes, a
/// setting later).
inline constexpr std::int64_t autosave_turns = 300;
/// Milliseconds between the turns of an activity, so a
/// walk is seen (ours; the model never waits on it).
inline constexpr std::uint32_t activity_tick_ms = 60;

/// The game, on the model's thread.
class GameModel
{
public:
    explicit GameModel(Paths paths);
    ~GameModel();

    GameModel(const GameModel &) = delete;
    GameModel &
    operator=(const GameModel &) = delete;

    // squared's model calls (ModelRunner).
    void
    start(sq::messaging::Telegraph &t);
    void
    receive(
        sq::messaging::Telegraph &t,
        const sq::messaging::Received &r);
    void
    tick(sq::messaging::Telegraph &t, double seconds);
    void
    background(sq::messaging::Telegraph &t);
    void
    foreground(
        sq::messaging::Telegraph &t,
        std::uint64_t elapsed);
    void
    low_memory(sq::messaging::Telegraph &t);
    void
    save(sq::Save &kept);

    // For tests and the console: the game in play.
    [[nodiscard]] Session *
    session() noexcept;
    [[nodiscard]] Library &
    library() noexcept
    {
        return library_;
    }
    /// Save now, at this boundary; why not when it can't.
    std::expected<void, std::string>
    save_game();

private:
    struct Play;

    void
    say(sq::messaging::Telegraph &t, std::string line);
    /// What receive() does with a telegram.
    void
    handle(sq::messaging::Telegraph &t, const sq::messaging::Received &r);
    void
    open_screen(
        sq::messaging::Telegraph &t,
        std::string_view s);
    void
    begin(
        sq::messaging::Telegraph &t,
        std::string_view campaign,
        std::optional<std::filesystem::path> from_save);
    /// Test play from a start file: its cartridges, place
    /// and powers (test-play.md, sections 3 to 6).
    void
    begin_test(
        sq::messaging::Telegraph &t,
        std::string_view start_path);
    /// The rest of a start, once `p` holds its cartridges.
    void
    start_with(
        sq::messaging::Telegraph &t,
        std::unique_ptr<Play> p,
        std::optional<std::filesystem::path> from_save,
        const TestStart *test);
    void
    end(sq::messaging::Telegraph &t);
    void
    after_act(sq::messaging::Telegraph &t, const Answer &a);
    void
    run_until_waiting();
    void
    on_key(sq::messaging::Telegraph &t, std::int64_t code);
    void
    on_pad(sq::messaging::Telegraph &t, std::int64_t code);
    void
    on_attack_pick(sq::messaging::Telegraph &t, std::int64_t i);
    void
    on_inspect_do(sq::messaging::Telegraph &t, std::int64_t code);
    void
    on_attack_arrange(sq::messaging::Telegraph &t, std::string_view line);
    void
    on_sheet(sq::messaging::Telegraph &t, std::string_view line);
    void
    publish_sheets(sq::ArenaText &out);
    void
    on_tap(sq::messaging::Telegraph &t, std::int64_t code);
    void
    do_action(
        sq::messaging::Telegraph &t,
        std::string_view name,
        std::int32_t key);
    void
    on_command(
        sq::messaging::Telegraph &t,
        std::string_view line);
    void
    publish(sq::messaging::Telegraph &t);
    void
    publish_names(sq::messaging::Telegraph &t);
    void
    publish_info(sq::messaging::Telegraph &t);
    void
    note_log();
    [[nodiscard]] std::string
    name_of_entity(Handle h) const;
    /// The player character's life, a line each: the death
    /// screen's and its export's (death.md, section 2).
    [[nodiscard]] std::vector<std::string>
    life_record();

    Library library_;
    std::unique_ptr<Play> play_;
    std::string message_;
    std::int64_t message_seq_ = 0;
    std::int64_t screen_seq_ = 0;
    std::int64_t console_seq_ = 0;
    /// Times for the measurements (player-ui-on-squared.md,
    /// step 4), numbered from 1: published in "#time", and
    /// the play view writes each new one to the dev log on
    /// its own thread, so the in-app console shows it too.
    std::deque<std::string> time_lines_;
    std::uint64_t times_noted_ = 0;
    void
    note_time(std::string line);
    /// acts timed since the last turn-time line
    std::int64_t acts_timed_ = 0;
    std::int64_t acts_us_ = 0;
    std::int64_t worst_act_us_ = 0;
    std::int32_t window_w_ = 83;
    std::int32_t window_h_ = 42;
    bool ticking_ = false;
    std::vector<std::string> log_lines_;
};

/// A log event as words, or nothing for one the player is
/// not told of (ours: the player's own acts, hits, misses,
/// damage, injuries and deaths it can see).
[[nodiscard]] std::optional<std::string>
log_text(const Game &g, const Event &e, WorldId player);

} // namespace sqgame::player

namespace sqgame::player
{

using sq::messaging::Received;
using sq::messaging::Telegraph;

namespace
{

/// Room for a snapshot, filled, published.
void
put(Telegraph &t,
    const sq::messaging::SnapshotKey &key,
    std::span<const std::byte> bytes)
{
    auto room = t.snapshot(key, bytes.size());
    if (room.size() < bytes.size())
    {
        return;
    }
    std::memcpy(room.data(), bytes.data(), bytes.size());
    static_cast<void>(t.publish(key, bytes.size()));
}

void
put_text(
    Telegraph &t,
    const sq::messaging::SnapshotKey &key,
    std::string_view text)
{
    put(t,
        key,
        std::as_bytes(std::span(text.data(), text.size())));
}

std::string_view
text_of(const Received &r)
{
    return {
        reinterpret_cast<const char *>(r.data.data()),
        r.data.size()};
}

/// Tabs and newlines out of a field of the info text.
std::string
field(std::string_view s)
{
    std::string out(s);
    for (char &c : out)
    {
        if (c == '\t' || c == '\n' || c == '\r')
        {
            c = ' ';
        }
    }
    return out;
}

using Clock = std::chrono::steady_clock;

[[nodiscard]] std::int64_t
us_since(Clock::time_point from)
{
    return std::chrono::duration_cast<std::chrono::microseconds>(
               Clock::now() - from)
        .count();
}

std::string
species_name(const Game &g, Handle h)
{
    if (const Species *s = g.species_of(h))
    {
        return s->name.empty() ? s->id : s->name;
    }
    if (const auto *i = g.item_of(h))
    {
        return i->name.empty() ? i->id : i->name;
    }
    return "something";
}

} // namespace

/// What a look pane card's action button does (Jesse,
/// 2026-12-24: "tap the card, say stairs and optiona appear.
/// Run up sairs, sneak up stairs, etc. A door, peek under
/// door, inspect features").
struct InspectDo
{
    enum class How : std::uint8_t
    {
        /// walk to `cell` (onto stairs climbs them)
        walk,
        /// the same, running
        run,
        /// do `act`
        act,
        /// open the attack window aimed at `cell`
        aim,
    };
    std::string label;
    How how = How::act;
    Act act;
    TileAbs cell;
};

/// A game in play: what it was made from, and the session.
struct GameModel::Play
{
    std::string campaign;
    std::string slot;
    Opened opened;
    std::optional<Content> content;
    std::optional<Catalog> catalog;
    std::unique_ptr<Session> session;
    std::optional<sqgame::Save> save;
    Modes modes;
    /// the cell inspected last (a second tap walks there)
    std::optional<TileAbs> inspected;
    /// each look pane card's action buttons, as published
    std::vector<std::vector<InspectDo>> inspect_dos;
    /// choosing a target: the action, its key, the choices
    std::string choosing;
    std::int32_t choosing_key = -1;
    std::vector<TargetChoice> choices;
    std::size_t chosen = 0;
    /// aiming an attack: the target square, which the pad
    /// moves (Jesse, 2026-12-24: "it should repurpose the
    /// movepad")
    std::optional<TileAbs> aim;
    /// what the pad aims: an attack, a look at a cell
    /// (inspect), or a peek's direction (Jesse, 2026-12-24:
    /// "attack, fire, inspect ... Peek should work in a
    /// similar manner")
    enum class AimKind : std::uint8_t
    {
        attack,
        inspect,
        peek,
    } aim_kind = AimKind::attack;
    std::uint64_t log_at = 0;
    /// the death screen was asked for (once a game)
    bool death_shown = false;
    /// the character sheet's open item card and its lines'
    /// acts; its Move to list's (sheets.md, sections 3, 6)
    WorldId card_item = 0;
    bool card_move = false;
    std::vector<Act> card_acts;
    std::vector<Act> move_acts;
    /// the Hands view's buttons, by hand
    std::map<std::int32_t, std::vector<Act>> hand_acts;
    /// the transfer pane's cell, beside the player character
    std::optional<Delta> transfer;
    /// test play: nothing is saved unless `save` is typed
    /// (test-play.md, section 3)
    bool test = false;
    bool save_asked = false;
#if defined(SQGAME_CONSOLE)
    Registry commands = debug_commands();
#endif
};

std::optional<std::string>
log_text(const Game &g, const Event &e, WorldId player)
{
    const Handle who = g.store.find(e.who);
    const Handle whom = g.store.find(e.whom);
    auto name = [&](Handle h, WorldId id)
    {
        if (id == player)
        {
            return std::string("you");
        }
        if (!g.store.alive(h))
        {
            return std::string("something");
        }
        return "the " + species_name(g, h);
    };
    auto cap = [](std::string s)
    {
        if (!s.empty() && s[0] >= 'a' && s[0] <= 'z')
        {
            s[0] = static_cast<char>(s[0] - 'a' + 'A');
        }
        return s;
    };
    switch (e.kind)
    {
        case EventKind::attack:
            return cap(
                std::format(
                    "{} {} {}.",
                    name(who, e.who),
                    e.who == player ? "attack" : "attacks",
                    name(whom, e.whom)));
        case EventKind::hit:
            return cap(
                std::format(
                    "{} {} {}.",
                    name(who, e.who),
                    e.who == player ? "hit" : "hits",
                    name(whom, e.whom)));
        case EventKind::miss:
            return cap(
                std::format(
                    "{} {} {}.",
                    name(who, e.who),
                    e.who == player ? "miss" : "misses",
                    name(whom, e.whom)));
        case EventKind::damage:
            if (e.amount <= 0)
            {
                return std::nullopt;
            }
            return cap(
                std::format(
                    "{} {} {} damage.",
                    name(whom, e.whom),
                    e.whom == player ? "take" : "takes",
                    e.amount));
        case EventKind::injury:
        case EventKind::wound:
            return cap(
                std::format(
                    "{} {} hurt.",
                    name(whom, e.whom),
                    e.whom == player ? "are" : "is"));
        case EventKind::death:
            return cap(
                std::format(
                    "{} {}.",
                    name(who, e.who),
                    e.who == player ? "die" : "dies"));
        case EventKind::incapacitated:
            return cap(
                std::format(
                    "{} {} down.",
                    name(who, e.who),
                    e.who == player ? "go" : "goes"));
        case EventKind::fled:
            return cap(
                std::format(
                    "{} {}.",
                    name(who, e.who),
                    e.who == player ? "flee" : "flees"));
        case EventKind::bleed:
            if (e.who != player && e.whom != player)
            {
                return std::nullopt;
            }
            return std::string("You bleed.");
        default:
            return std::nullopt;
    }
}

GameModel::GameModel(Paths paths)
    : library_(std::move(paths))
{
}

GameModel::~GameModel() = default;

Session *
GameModel::session() noexcept
{
    return play_ ? play_->session.get() : nullptr;
}

void
GameModel::start(Telegraph &t)
{
    library_.scan();
    static_cast<void>(t.state(keys::playing, false));
    publish_info(t);
}

void
GameModel::say(Telegraph &t, std::string line)
{
    message_ = std::move(line);
    ++message_seq_;
    static_cast<void>(
        t.state(keys::message, std::string_view(message_)));
    static_cast<void>(
        t.state(keys::message_seq, message_seq_));
}

void
GameModel::open_screen(Telegraph &t, std::string_view s)
{
    ++screen_seq_;
    static_cast<void>(t.state(keys::screen, s));
    static_cast<void>(
        t.state(keys::screen_seq, screen_seq_));
}

void
GameModel::receive(Telegraph &t, const Received &r)
{
    const auto to = r.telegram.address().name;
    // A turn's time: from the input to the snapshot out (the
    // act, the others' turns, the view), each 50 acts.
    if (play_
        && (to == keys::pad.name() || to == keys::key.name()
            || to == keys::tap.name() || to == keys::attack_pick.name()
            || to == keys::inspect_do.name()))
    {
        const auto began = Clock::now();
        handle(t, r);
        const std::int64_t us = us_since(began);
        ++acts_timed_;
        acts_us_ += us;
        worst_act_us_ = std::max(worst_act_us_, us);
        if (acts_timed_ >= 50)
        {
            note_time(std::format(
                "{} acts: mean {} us, worst {} us (to the snapshot out)",
                acts_timed_,
                acts_us_ / acts_timed_,
                worst_act_us_));
            acts_timed_ = 0;
            acts_us_ = 0;
            worst_act_us_ = 0;
        }
        return;
    }
    handle(t, r);
}

void
GameModel::handle(Telegraph &t, const Received &r)
{
    const auto to = r.telegram.address().name;
    if (to == keys::window.name())
    {
        const std::int64_t v = r.telegram.as_integer();
        window_w_ = std::clamp<std::int32_t>(
            static_cast<std::int32_t>(v >> 16),
            9,
            255);
        window_h_ = std::clamp<std::int32_t>(
            static_cast<std::int32_t>(v & 0xffff),
            9,
            255);
        if (Session *s = session())
        {
            s->set_window(window_w_, window_h_);
            publish(t);
        }
        return;
    }
    if (to == keys::rescan.name())
    {
        library_.scan();
        publish_info(t);
        return;
    }
    if (to == keys::import_file.name())
    {
        auto done = library_.import_file(
            std::filesystem::path(std::string(text_of(r))));
        say(t,
            done.has_value() ? "Imported " + *done
                             : done.error());
        publish_info(t);
        return;
    }
    if (to == keys::export_file.name())
    {
        const std::string_view text = text_of(r);
        const auto tab = text.find('\t');
        if (tab == std::string_view::npos)
        {
            return;
        }
        auto done = library_.export_file(
            text.substr(0, tab),
            std::filesystem::path(
                std::string(text.substr(tab + 1))));
        say(t,
            done.has_value()
                ? "Exported "
                      + std::string(text.substr(0, tab))
                : done.error());
        return;
    }
    if (to == keys::export_crash.name())
    {
        const std::filesystem::path folder(
            std::string(text_of(r)));
        // The crash folder (both builds), and the debug
        // build's Console report beside the app's files
        // (the template's crash.txt and
        // crash-previous.txt).
        const Paths &paths = library_.paths();
        std::vector<std::filesystem::path> logs;
        std::error_code ec;
        for (const auto &e :
             std::filesystem::directory_iterator(
                 paths.crash(),
                 ec))
        {
            logs.push_back(e.path());
        }
        for (const char *name :
             {"crash.txt", "crash-previous.txt"})
        {
            if (std::filesystem::exists(
                    paths.root / name,
                    ec))
            {
                logs.push_back(paths.root / name);
            }
        }
        std::int32_t copied = 0;
        for (const auto &from : logs)
        {
            std::filesystem::copy_file(
                from,
                folder
                    / ("sqgame-"
                       + from.filename().string()),
                std::filesystem::copy_options::
                    overwrite_existing,
                ec);
            copied += ec ? 0 : 1;
        }
        say(t,
            copied > 0
                ? std::format(
                      "Exported {} crash log{}",
                      copied,
                      copied == 1 ? "" : "s")
                : std::string("No crash logs to export"));
        return;
    }
    if (to == keys::new_game.name())
    {
        begin(t, text_of(r), std::nullopt);
        return;
    }
    if (to == keys::test_play.name())
    {
        begin_test(t, text_of(r));
        return;
    }
    if (to == keys::command.name() && !play_)
    {
        // Answered, so a console waiting on it (sqIDE's
        // editor link) hears its end.
        ++console_seq_;
        static_cast<void>(t.state(
            keys::console,
            std::string_view("no game is running\n")));
        static_cast<void>(t.state(keys::console_seq, console_seq_));
        return;
    }
    if (to == keys::continue_game.name())
    {
        library_.scan();
        for (const Slot &s : library_.saves())
        {
            if (s.problem.empty())
            {
                begin(t, s.campaign, s.path);
                return;
            }
        }
        say(t, "There is no save to continue");
        return;
    }
    if (to == keys::load.name())
    {
        const std::string slot(text_of(r));
        for (const Slot &s : library_.saves())
        {
            if (s.slot == slot)
            {
                if (!s.problem.empty())
                {
                    say(t, s.problem);
                    return;
                }
                begin(t, s.campaign, s.path);
                return;
            }
        }
        say(t, slot + " is not a save here");
        return;
    }
    if (!play_)
    {
        return;
    }
    if (to == keys::save.name())
    {
        auto done = save_game();
        say(t, done.has_value() ? "Saved" : done.error());
        publish_info(t);
        return;
    }
    if (to == keys::to_title.name())
    {
        end(t);
        return;
    }
    if (to == keys::export_life.name())
    {
        // The record as text, with the last log lines: the
        // file a player keeps or shares (death.md, section
        // 2; a roguelike's morgue file).
        const std::filesystem::path folder(
            std::string(text_of(r)));
        const std::vector<std::string> lines = life_record();
        const Game &g = play_->session->game();
        const std::filesystem::path file
            = folder
              / std::format(
                  "sqgame-{}-day{}.txt",
                  play_->campaign.empty() ? std::string("life")
                                          : play_->campaign,
                  g.turn / 86400 + 1);
        std::ofstream out(file, std::ios::binary | std::ios::trunc);
        for (const std::string &line : lines)
        {
            out << line << '\n';
        }
        out << "\nThe last of the log:\n";
        for (const std::string &line : log_lines_)
        {
            out << "  " << line << '\n';
        }
        out.close();
        say(t,
            out ? "Exported " + file.filename().string()
                : "Could not write " + file.string());
        return;
    }
    if (to == keys::command.name())
    {
        on_command(t, text_of(r));
        return;
    }
    Session &s = *play_->session;
    if (to == keys::aim_off.name())
    {
        play_->aim.reset();
        publish(t);
        return;
    }
    if (to == keys::cancel.name())
    {
        play_->choosing.clear();
        play_->choices.clear();
        play_->inspected.reset();
        play_->aim.reset();
        if (s.doing() != Doing::nothing)
        {
            s.stop();
        }
        publish(t);
        return;
    }
    if (s.dead())
    {
        say(t, "You are dead");
        return;
    }
    // Any input stops an activity (player-app.md,
    // section 5: "the player taps anywhere").
    if (s.doing() != Doing::nothing)
    {
        s.stop();
        publish(t);
        return;
    }
    if (to == keys::attack_pick.name())
    {
        on_attack_pick(t, r.telegram.as_integer());
    }
    else if (to == keys::inspect_do.name())
    {
        on_inspect_do(t, r.telegram.as_integer());
    }
    else if (to == keys::attack_arrange.name())
    {
        on_attack_arrange(t, text_of(r));
    }
    else if (to == keys::sheet.name())
    {
        on_sheet(t, text_of(r));
    }
    else if (to == keys::key.name())
    {
        on_key(t, r.telegram.as_integer());
    }
    else if (to == keys::pad.name())
    {
        on_pad(t, r.telegram.as_integer());
    }
    else if (to == keys::tap.name())
    {
        on_tap(t, r.telegram.as_integer());
    }
}

void
GameModel::begin(
    Telegraph &t,
    std::string_view campaign,
    std::optional<std::filesystem::path> from_save)
{
    if (play_)
    {
        end(t);
    }
    auto p = std::make_unique<Play>();
    p->campaign = std::string(campaign);
    p->slot = slot_of(campaign);
    auto opened = library_.open_for(campaign);
    if (!opened.has_value())
    {
        say(t, opened.error());
        return;
    }
    p->opened = std::move(*opened);
    start_with(t, std::move(p), std::move(from_save), nullptr);
}

void
GameModel::begin_test(Telegraph &t, std::string_view start_path)
{
    if (play_)
    {
        end(t);
    }
    auto read = load_start_file(std::filesystem::path(std::string(start_path)));
    if (!read.has_value())
    {
        say(t, "Test play can't start: " + read.error());
        return;
    }
    const TestStart &test = *read;
    auto p = std::make_unique<Play>();
    // The campaigns first, then what they need, as the
    // library opens them (open_for).
    std::vector<Cartridge> campaigns;
    std::vector<Cartridge> rest;
    for (const std::string &path : test.cartridges)
    {
        auto opened = Cartridge::open(path);
        if (!opened.has_value())
        {
            say(t, "Test play can't start: cartridges: " + path + ": " + opened.error());
            return;
        }
        (opened->manifest().kind == CartridgeKind::campaign ? campaigns : rest)
            .push_back(std::move(*opened));
    }
    if (campaigns.empty())
    {
        say(t, "Test play can't start: cartridges: none is a campaign");
        return;
    }
    p->campaign = campaigns.front().manifest().id;
    p->slot = "test-" + p->campaign;
    for (Cartridge &c : campaigns)
    {
        p->opened.cartridges.push_back(std::move(c));
    }
    for (Cartridge &c : rest)
    {
        p->opened.cartridges.push_back(std::move(c));
    }
    p->test = true;
    p->save_asked = test.save;
    start_with(t, std::move(p), std::nullopt, &test);
}

void
GameModel::start_with(
    Telegraph &t,
    std::unique_ptr<Play> p,
    std::optional<std::filesystem::path> from_save,
    const TestStart *test)
{
    const auto began = Clock::now();
    const auto set = p->opened.set();
    auto loaded = sqgame::load(set);
    if (!loaded.has_value())
    {
        say(t,
            loaded.error().empty()
                ? std::string("the cartridges did not load")
                : loaded.error().front().text());
        return;
    }
    p->content = std::move(*loaded);
    auto cat = Catalog::of(*p->content);
    if (!cat.has_value())
    {
        say(t,
            cat.error().empty() ? std::string("no catalog")
                                : cat.error().front());
        return;
    }
    p->catalog = std::move(*cat);
    p->modes = Modes::of(*p->content);
    SaveOptions o;
    o.staging = library_.paths().journal();
    std::error_code ec;
    std::filesystem::create_directories(o.staging, ec);
    if (from_save)
    {
        if (auto ok = check_save(*from_save, set);
            !ok.has_value())
        {
            say(t, ok.error());
            return;
        }
        auto mounted = sqgame::Save::open(*from_save, o);
        if (!mounted.has_value())
        {
            say(t, mounted.error());
            return;
        }
        auto s = Session::load(*p->catalog, *mounted);
        if (!s.has_value())
        {
            say(t, s.error());
            return;
        }
        p->session = std::move(*s);
        p->save = std::move(*mounted);
        p->slot = from_save->stem().string();
    }
    else
    {
        const std::string site = test != nullptr ? test->start.site : std::string();
        auto s = Session::start(*p->catalog, site);
        if (!s.has_value())
        {
            say(t, test != nullptr ? "Test play can't start: start: " + s.error() : s.error());
            return;
        }
        p->session = std::move(*s);
        if (test != nullptr && test->start.has_cell)
        {
            const auto placed = p->session->place_player(TileAbs{
                test->start.x,
                test->start.y,
                static_cast<std::int8_t>(test->start.z)});
            if (!placed.has_value())
            {
                say(t, "Test play can't start: start: " + placed.error());
                return;
            }
        }
    }
    p->session->set_window(window_w_, window_h_);
    p->log_at = p->session->game().log_end();
    play_ = std::move(p);
    log_lines_.clear();
    // What loading fixed in an older save (items left in
    // hands that were no hands, loose things put away): the
    // log's first lines (inventory-decisions.md).
    for (const std::string &note : play_->session->load_notes())
    {
        log_lines_.push_back(note);
    }
#if defined(SQGAME_CONSOLE)
    // Test play's powers from the first turn: the console's
    // own commands (test-play.md, section 6).
    if (test != nullptr)
    {
        for (const std::string &power : test->powers)
        {
            CommandContext ctx{*play_->session, std::nullopt, 0, {}, false};
            const auto ran = play_->commands.run(ctx, power);
            say(t, ran.has_value() ? (ctx.lines.empty() ? power : ctx.lines.front())
                                   : power + ": " + ran.error());
        }
    }
#endif
    run_until_waiting();
    // A new game is saved at once, so Continue finds it.
    if (!from_save)
    {
        if (auto done = save_game(); !done.has_value())
        {
            say(t, done.error());
        }
    }
    note_time(std::format(
        "{} in {} ms (to the first view)",
        from_save ? "load" : "new game",
        us_since(began) / 1000));
    static_cast<void>(t.state(keys::playing, true));
    publish_names(t);
    publish(t);
}

void
GameModel::note_time([[maybe_unused]] std::string line)
{
#if defined(SQGAME_CONSOLE)
    time_lines_.push_back("time: " + std::move(line));
    ++times_noted_;
    while (time_lines_.size() > 8)
    {
        time_lines_.pop_front();
    }
#endif
}

void
GameModel::end(Telegraph &t)
{
    if (!play_)
    {
        return;
    }
    if (auto done = save_game(); !done.has_value())
    {
        say(t, done.error());
    }
    if (play_->save)
    {
        static_cast<void>(play_->save->close());
    }
    play_.reset();
    if (ticking_)
    {
        t.tick_every(0);
        ticking_ = false;
    }
    static_cast<void>(t.state(keys::playing, false));
    library_.scan();
    publish_info(t);
}

std::expected<void, std::string>
GameModel::save_game()
{
    if (!play_)
    {
        return {};
    }
    Play &p = *play_;
    // Test play saves only when asked (`save`, or the start
    // file's "slot").
    if (p.test && !p.save_asked)
    {
        return {};
    }
    if (!p.save)
    {
        SaveOptions o;
        o.staging = library_.paths().journal();
        const auto path = library_.save_path(p.slot);
        std::error_code ec;
        std::filesystem::create_directories(
            path.parent_path(),
            ec);
        // A new game over an old slot replaces it (ours,
        // player-app.md section 6).
        std::filesystem::remove(path, ec);
        const auto set = p.opened.set();
        auto made
            = sqgame::Save::create(path, set, p.slot, o);
        if (!made.has_value())
        {
            return std::unexpected(made.error());
        }
        p.save = std::move(*made);
    }
    const auto began = Clock::now();
    if (auto w = p.session->write(*p.save); !w.has_value())
    {
        return w;
    }
    if (auto c = p.save->commit_now(); !c.has_value())
    {
        return std::unexpected(c.error());
    }
    note_time(std::format("save in {} ms", us_since(began) / 1000));
    library_.note_turn(p.slot, p.session->game().turn);
    return {};
}

void
GameModel::run_until_waiting()
{
    Session &s = *play_->session;
    // A few hundred turns at most at once (a queued act,
    // others' turns); an activity runs on the tick.
    for (std::int32_t i = 0;
         i < 4 && !s.waiting() && !s.dead()
         && s.doing() == Doing::nothing;
         ++i)
    {
        s.run(1);
    }
}

void
GameModel::after_act(Telegraph &t, const Answer &a)
{
    Session &s = *play_->session;
    if (!a.done && !a.queued && a.reason != Reason::none)
    {
        say(t, std::string(name_of(a.reason)));
    }
    run_until_waiting();
    if (s.doing() != Doing::nothing && !ticking_)
    {
        t.tick_every(activity_tick_ms);
        ticking_ = true;
    }
    if (s.turns_unsaved() >= autosave_turns)
    {
        if (auto done = save_game(); !done.has_value())
        {
            say(t, done.error());
        }
    }
    publish(t);
}

void
GameModel::tick(Telegraph &t, double /*seconds*/)
{
    if (!play_)
    {
        t.tick_every(0);
        ticking_ = false;
        return;
    }
    Session &s = *play_->session;
    if (s.doing() == Doing::nothing)
    {
        t.tick_every(0);
        ticking_ = false;
        if (s.last_interrupt() != Interrupt::none
            && s.last_interrupt() != Interrupt::finished)
        {
            say(t,
                "Stopped: "
                    + std::string(
                        name_of(s.last_interrupt())));
        }
        publish(t);
        return;
    }
    s.run(1);
    if (s.turns_unsaved() >= autosave_turns)
    {
        static_cast<void>(save_game());
    }
    publish(t);
}

void
GameModel::background(Telegraph & /*t*/)
{
    // Leaving the screen: the turn is done (turns only
    // pass between telegrams), so save at this boundary.
    if (play_)
    {
        if (play_->session->doing() != Doing::nothing)
        {
            play_->session->stop();
        }
        static_cast<void>(save_game());
    }
}

void
GameModel::foreground(
    Telegraph &t,
    std::uint64_t /*elapsed*/)
{
    if (play_)
    {
        publish_names(t);
        publish(t);
    }
    else
    {
        publish_info(t);
    }
}

void
GameModel::low_memory(Telegraph & /*t*/)
{
    // The renderer drops its tileset pages; the model's
    // stored chunks outside the bubble are on disk
    // already (save-format.md).
}

void
GameModel::save(sq::Save & /*kept*/)
{
    // The last call before the model stops (a quit).
    if (play_)
    {
        static_cast<void>(save_game());
    }
}

void
GameModel::on_key(Telegraph &t, std::int64_t code)
{
    Play &p = *play_;
    if (p.modes.empty())
    {
        say(t, "The universe has no bindings");
        return;
    }
    const auto key = static_cast<std::int32_t>(code / 16);
    const auto dir = static_cast<std::int32_t>(code % 16);
    if (key < 0 || key > 4)
    {
        return;
    }
    // The same key's tap confirms a target being chosen.
    if (!p.choosing.empty() && dir == 15
        && key == p.choosing_key)
    {
        const ActionInfo *a = action(p.choosing);
        const std::size_t at = p.chosen;
        auto choices = std::move(p.choices);
        p.choosing.clear();
        p.choices.clear();
        if (a != nullptr && at < choices.size())
        {
            if (!choices[at].valid)
            {
                say(t,
                    std::string(
                        name_of(choices[at].reason)));
                publish(t);
                return;
            }
            after_act(
                t,
                perform(*p.session, *a, choices[at]));
            return;
        }
        publish(t);
        return;
    }
    Gesture g;
    g.tap = dir == 15;
    g.direction = dir & 7;
    const BindingSet &set = p.modes.current();
    const std::string_view name
        = set.key(static_cast<KeyName>(key)).resolve(g);
    if (name.empty())
    {
        say(t, "Nothing is bound there");
        return;
    }
    do_action(t, name, key);
}

void
GameModel::do_action(
    Telegraph &t,
    std::string_view name,
    std::int32_t key)
{
    Play &p = *play_;
    if (name == "mode_next" || name == "mode_previous")
    {
        // Modes change bindings only ("Interface only"); a
        // target being chosen stays (hud.md, section 8).
        if (name == "mode_next")
        {
            p.modes.next();
        }
        else
        {
            p.modes.previous();
        }
        say(t, "Mode: " + p.modes.current().name);
        publish(t);
        return;
    }
    if (name == "save")
    {
        auto done = save_game();
        say(t, done.has_value() ? "Saved" : done.error());
        return;
    }
    const ActionInfo *a = action(name);
    if (a == nullptr)
    {
        say(t, "Unknown action " + std::string(name));
        return;
    }
    if (a->kind == ActionKind::screen)
    {
        open_screen(t, a->name);
        return;
    }
    if (a->kind == ActionKind::later)
    {
        say(t,
            std::string(a->name)
                + " comes in a later sprint");
        return;
    }
    if ((name == "inspect" || name == "look") && !p.aim)
    {
        // Inspect: the pad moves the looked-at cell, the look
        // pane following; Look (peek): a press on the pad peeks
        // that way. Move, or the same action again, goes back.
        Session &s = *p.session;
        p.aim_kind = name == "inspect" ? Play::AimKind::inspect : Play::AimKind::peek;
        p.aim = p.inspected && name == "inspect" ? *p.inspected : s.where().cell;
        if (name == "inspect")
        {
            p.inspected = p.aim;
        }
        p.choosing.clear();
        p.choices.clear();
        publish(t);
        return;
    }
    if ((name == "inspect" || name == "look") && p.aim)
    {
        p.aim.reset();
        publish(t);
        return;
    }
    if (name == "attack")
    {
        // The attack window over the interact key: the pad
        // moves the target square; the window's attacks are
        // thrown at it; Attack again (or Move) goes back to
        // moving (Jesse, 2026-12-24).
        if (p.aim && p.aim_kind == Play::AimKind::attack)
        {
            p.aim.reset();
            publish(t);
            return;
        }
        Session &s = *p.session;
        TileAbs at = s.where().cell + headings[static_cast<std::size_t>(s.game().store.place(s.player()).facing & 7)];
        const auto c = choices(s, *a);
        for (const TargetChoice &x : c)
        {
            if (x.valid && x.what != 0 && s.game().is_living(s.game().store.find(x.what))
                && s.game().hostile(s.player(), s.game().store.find(x.what)))
            {
                at = x.cell;
                break;
            }
        }
        p.aim = at;
        p.aim_kind = Play::AimKind::attack;
        p.choosing.clear();
        p.choices.clear();
        publish(t);
        return;
    }
    const bool targeted
        = a->target == TargetKind::being
          || a->target == TargetKind::held
          || a->target == TargetKind::ground
          || a->target == TargetKind::adjacent
          || a->target == TargetKind::cell;
    if (targeted)
    {
        auto c = choices(*p.session, *a);
        if (c.empty())
        {
            say(t, "Nothing to " + std::string(a->name));
            publish(t);
            return;
        }
        // Attack with one opponent in reach: at it at once;
        // otherwise choose, the nearest opponent first.
        bool one_foe = false;
        if (a->verb == Verb::attack && c.front().valid
            && c.front().what != 0)
        {
            Game &g = p.session->game();
            const auto is_foe = [&](const TargetChoice &x)
            {
                const Handle h = g.store.find(x.what);
                return x.what != 0 && g.is_living(h)
                       && g.hostile(p.session->player(), h);
            };
            one_foe = is_foe(c.front())
                      && (c.size() == 1 || !is_foe(c[1]));
        }
        if (!one_foe && (c.size() > 1 || !c.front().valid))
        {
            // Choosing a target: the nearest valid first;
            // the same key's tap confirms (hud.md, 6).
            p.choosing = std::string(a->name);
            p.choosing_key = key;
            p.choices = std::move(c);
            p.chosen = 0;
            publish(t);
            return;
        }
        after_act(t, perform(*p.session, *a, c.front()));
        return;
    }
    after_act(t, perform(*p.session, name));
}

void
GameModel::on_pad(Telegraph &t, std::int64_t code)
{
    Play &p = *play_;
    if (p.aim && p.aim_kind == Play::AimKind::peek && code >= 0 && code < 8)
    {
        // Peek that way (verbs.md: 25 points); the window
        // stays, to peek another way.
        Act a;
        a.verb = Verb::peek;
        a.param = static_cast<std::int32_t>(code);
        p.aim = p.session->where().cell + headings[static_cast<std::size_t>(code)];
        after_act(t, p.session->act(a));
        return;
    }
    if (!(p.aim && p.aim_kind == Play::AimKind::inspect))
    {
        p.inspected.reset();
    }
    if (code == -1)
    {
        // Wait stays wait while aiming: "a tactical choice".
        after_act(t, perform(*p.session, "wait"));
        return;
    }
    if (p.aim && code >= 0 && code < 8)
    {
        // Aiming: a press moves the target square a cell,
        // as far as the player character can see (the
        // window's edge at most).
        const TileAbs next = *p.aim + headings[static_cast<std::size_t>(code)];
        const TileAbs here = p.session->where().cell;
        if (std::abs(next.x - here.x) <= std::max(1, window_w_ / 2)
            && std::abs(next.y - here.y) <= std::max(1, window_h_ / 2))
        {
            p.aim = next;
            if (p.aim_kind == Play::AimKind::inspect)
            {
                p.inspected = next;
            }
        }
        publish(t);
        return;
    }
    if (code == -2)
    {
        after_act(t, perform(*p.session, "rest"));
        return;
    }
    if (code < 0 || code > 9)
    {
        return;
    }
    Act a;
    a.verb = Verb::move;
    a.param = static_cast<std::int32_t>(code);
    if (const ActorState *st
        = p.session->game().store.get<ActorState>(
            p.session->player()))
    {
        a.param2 = st->running ? 1 : 0;
    }
    after_act(t, p.session->act(a));
}

void
GameModel::on_tap(Telegraph &t, std::int64_t code)
{
    Play &p = *play_;
    Session &s = *p.session;
    const auto wx = static_cast<std::int32_t>(code >> 16);
    const auto wy
        = static_cast<std::int32_t>(code & 0xffff);
    const TileAbs corner = s.views.width > 0
                               ? TileAbs{s.where().cell.x
                                             - s.views.width / 2,
                                         s.where().cell.y
                                             - s.views.height
                                                   / 2,
                                         s.where().cell.z}
                               : s.where().cell;
    const TileAbs cell{
        corner.x + wx,
        corner.y + wy,
        corner.z};
    if (p.aim)
    {
        // Aiming: a tap puts the target square there.
        p.aim = TileAbs{cell.x, cell.y, s.where().cell.z};
        if (p.aim_kind == Play::AimKind::inspect)
        {
            p.inspected = p.aim;
        }
        publish(t);
        return;
    }
    if (!p.choosing.empty())
    {
        // A tap on a target chooses it.
        for (std::size_t i = 0; i < p.choices.size(); ++i)
        {
            if (p.choices[i].cell == cell)
            {
                p.chosen = i;
            }
        }
        publish(t);
        return;
    }
    if (p.inspected && *p.inspected == cell)
    {
        // The second tap walks (hud.md, section 5).
        p.inspected.reset();
        if (cell == s.where().cell)
        {
            publish(t);
            return;
        }
        if (!s.walk_to(cell))
        {
            say(t, "No known way there");
            publish(t);
            return;
        }
        after_act(t, Answer{.done = true});
        return;
    }
    p.inspected = cell;
    publish(t);
}

void
GameModel::on_attack_pick(Telegraph &t, std::int64_t i)
{
    Play &p = *play_;
    if (!p.aim)
    {
        return;
    }
    if (p.aim_kind != Play::AimKind::attack)
    {
        return;
    }
    auto options = attack_options(*p.session, *p.aim);
    if (i < 0 || static_cast<std::size_t>(i) >= options.size())
    {
        publish(t);
        return;
    }
    const AttackOption &o = options[static_cast<std::size_t>(i)];
    if (!o.valid)
    {
        say(t, std::string(name_of(o.reason)));
        publish(t);
        return;
    }
    // Thrown at once; the window stays, so blows follow one
    // another to the end of the action points.
    after_act(t, p.session->act(o.act));
}

void
GameModel::on_attack_arrange(Telegraph &t, std::string_view line)
{
    Play &p = *play_;
    const std::size_t tab = line.find('\t');
    if (!p.aim || tab == std::string_view::npos)
    {
        return;
    }
    const std::string_view what = line.substr(0, tab);
    const std::string key(line.substr(tab + 1));
    AttackView &v = p.session->attack_view;
    if (what == "hide" || what == "show")
    {
        std::erase(v.hidden, key);
        if (what == "hide")
        {
            v.hidden.push_back(key);
        }
    }
    else if (what == "up" || what == "down")
    {
        // The whole order as shown now, with the one moved.
        std::vector<std::string> order;
        for (const AttackOption &o : attack_options(*p.session, *p.aim))
        {
            order.push_back(o.key);
        }
        const auto it = std::ranges::find(order, key);
        if (it != order.end())
        {
            if (what == "up" && it != order.begin())
            {
                std::iter_swap(it, it - 1);
            }
            else if (what == "down" && it + 1 != order.end())
            {
                std::iter_swap(it, it + 1);
            }
        }
        v.order = std::move(order);
    }
    publish(t);
}

void
GameModel::on_inspect_do(Telegraph &t, std::int64_t code)
{
    Play &p = *play_;
    const auto row = static_cast<std::size_t>(std::max<std::int64_t>(0, code / 16));
    const auto at = static_cast<std::size_t>(std::max<std::int64_t>(0, code % 16));
    if (code < 0 || row >= p.inspect_dos.size() || at >= p.inspect_dos[row].size())
    {
        publish(t);
        return;
    }
    const InspectDo d = p.inspect_dos[row][at];
    Session &s = *p.session;
    switch (d.how)
    {
        case InspectDo::How::walk:
        case InspectDo::How::run:
        {
            if (ActorState *st = s.game().store.get<ActorState>(s.player()))
            {
                st->running = d.how == InspectDo::How::run;
            }
            p.inspected.reset();
            if (!s.walk_to(d.cell))
            {
                say(t, "No known way there");
                publish(t);
                return;
            }
            after_act(t, Answer{true, false, Reason::none, 0, {}});
            return;
        }
        case InspectDo::How::aim:
            p.aim = d.cell;
            p.aim_kind = Play::AimKind::attack;
            publish(t);
            return;
        case InspectDo::How::act:
        {
            const Answer a = s.act(d.act);
            if (!a.text.empty())
            {
                say(t, a.text);
            }
            after_act(t, a);
            return;
        }
    }
}

namespace
{

/// The words of a sheet command, split at spaces; the last
/// word keeps the rest of the line (a loadout's name).
std::vector<std::string>
words_of(std::string_view line, std::size_t most)
{
    std::vector<std::string> out;
    while (!line.empty() && out.size() + 1 < most)
    {
        const auto sp = line.find(' ');
        if (sp == std::string_view::npos)
        {
            break;
        }
        out.emplace_back(line.substr(0, sp));
        line.remove_prefix(sp + 1);
    }
    if (!line.empty())
    {
        out.emplace_back(line);
    }
    return out;
}

std::int64_t
number_of(const std::vector<std::string> &w, std::size_t i)
{
    if (i >= w.size())
    {
        return -1;
    }
    std::int64_t v = -1;
    const auto *b = w[i].data();
    static_cast<void>(std::from_chars(b, b + w[i].size(), v));
    return v;
}

std::vector<std::string>
list_of(std::string_view s)
{
    std::vector<std::string> out;
    if (s == "-" || s.empty())
    {
        return out;
    }
    for (const auto part : std::views::split(s, ','))
    {
        std::string w(part.begin(), part.end());
        if (!w.empty())
        {
            out.push_back(std::move(w));
        }
    }
    return out;
}

std::string
grams(std::int64_t g)
{
    return std::format("{}.{} kg", g / 1000, (g % 1000) / 100);
}

std::string
litres(std::int64_t ml)
{
    return std::format("{}.{} L", ml / 1000, (ml % 1000) / 100);
}

/// What a condition does, in plain words (sheets.md,
/// section 8; the numbers combat.cppm's condition_term and
/// damage.md use).
std::string_view
condition_does(Condition c)
{
    switch (c)
    {
        case Condition::injured:
            return "-1 to every total for each stack, up to -5";
        case Condition::wounded:
            return "PDC lost to wounds";
        case Condition::bleeding:
            return "loses PDC each turn until treated";
        case Condition::pain:
            return "harder to act";
        case Condition::fatigued:
            return "-2 to every total";
        case Condition::exhausted:
            return "-5 to every total";
        case Condition::mental_fog:
            return "slower to think";
        case Condition::infected:
            return "an infection, until treated";
        case Condition::prone:
            return "-2 to its attacks, +2 to attacks on it";
        case Condition::hypoxia:
            return "short of air";
        case Condition::vacuum:
            return "in vacuum";
        case Condition::incapacitated:
            return "can't act";
    }
    return "";
}

} // namespace

void
GameModel::on_sheet(Telegraph &t, std::string_view line)
{
    Play &p = *play_;
    Session &s = *p.session;
    Game &g = s.game();
    const Handle pc = s.player();
    const std::vector<std::string> w = words_of(line, 8);
    if (w.empty())
    {
        return;
    }
    const std::string &verb = w[0];
    const auto act = [&](const Act &a)
    {
        const Answer ans = s.act(a);
        if (!ans.text.empty())
        {
            say(t, ans.text);
        }
        else if (!ans.done && !ans.queued && ans.reason != Reason::none)
        {
            say(t, std::string(name_of(ans.reason)));
        }
        after_act(t, ans);
    };
    if (verb == "item" || verb == "move")
    {
        p.card_item = static_cast<WorldId>(std::max<std::int64_t>(0, number_of(w, 1)));
        p.card_move = verb == "move";
        publish_info(t);
        return;
    }
    if (verb == "close")
    {
        p.card_item = 0;
        p.card_move = false;
        publish_info(t);
        return;
    }
    if (verb == "do" || verb == "move_do")
    {
        const std::vector<Act> &list = verb == "do" ? p.card_acts : p.move_acts;
        const std::int64_t n = number_of(w, 1);
        if (n >= 0 && static_cast<std::size_t>(n) < list.size())
        {
            const Act a = list[static_cast<std::size_t>(n)];
            p.card_move = false;
            act(a);
            return;
        }
        publish_info(t);
        return;
    }
    if (verb == "hand_do")
    {
        const auto found = p.hand_acts.find(static_cast<std::int32_t>(number_of(w, 1)));
        const std::int64_t n = number_of(w, 2);
        if (found != p.hand_acts.end() && n >= 0 && static_cast<std::size_t>(n) < found->second.size())
        {
            act(found->second[static_cast<std::size_t>(n)]);
            return;
        }
        publish_info(t);
        return;
    }
    // A loadout's name is the rest of the line: it may have
    // spaces ("Night watch").
    const auto rest = [&line](std::size_t skip)
    {
        std::string_view r = line;
        for (std::size_t i = 0; i < skip; ++i)
        {
            const auto sp = r.find(' ');
            r = sp == std::string_view::npos ? std::string_view() : r.substr(sp + 1);
        }
        return std::string(r);
    };
    if (verb == "loadout_save" && w.size() > 1)
    {
        const std::string name = rest(1);
        static_cast<void>(save_loadout(g, pc, name));
        say(t, "Saved loadout " + name);
        publish_info(t);
        return;
    }
    if (verb == "loadout_switch")
    {
        Act a;
        a.verb = Verb::switch_loadout;
        a.actor = s.player_id();
        a.param = static_cast<std::int32_t>(number_of(w, 1));
        act(a);
        return;
    }
    if (verb == "loadout_rename" && w.size() > 2)
    {
        static_cast<void>(rename_loadout(g, pc, static_cast<std::int32_t>(number_of(w, 1)), rest(2)));
        publish_info(t);
        return;
    }
    if (verb == "loadout_delete")
    {
        static_cast<void>(delete_loadout(g, pc, static_cast<std::int32_t>(number_of(w, 1))));
        publish_info(t);
        return;
    }
    if (verb == "transfer")
    {
        const auto dx = static_cast<std::int32_t>(std::clamp<std::int64_t>(number_of(w, 1), -1, 1));
        const auto dy = static_cast<std::int32_t>(std::clamp<std::int64_t>(number_of(w, 2), -1, 1));
        p.transfer = Delta{dx, dy, 0};
        publish_info(t);
        return;
    }
    if (verb == "transfer_off")
    {
        p.transfer.reset();
        publish_info(t);
        return;
    }
    if (verb == "rule" && w.size() >= 5)
    {
        const Handle c = g.store.find(static_cast<WorldId>(std::max<std::int64_t>(0, number_of(w, 1))));
        if (c && g.store.outermost(c) == pc)
        {
            PocketRule r;
            r.priority = static_cast<std::int32_t>(number_of(w, 3));
            r.manual = number_of(w, 4) == 1;
            r.allow = list_of(w.size() > 5 ? std::string_view(w[5]) : std::string_view());
            r.block = list_of(w.size() > 6 ? std::string_view(w[6]) : std::string_view());
            set_pocket_rule(g, c, static_cast<std::int32_t>(number_of(w, 2)), std::move(r));
        }
        publish_info(t);
        return;
    }
    publish_info(t);
}

void
GameModel::publish_sheets(sq::ArenaText &out)
{
    Play &p = *play_;
    Session &s = *p.session;
    Game &g = s.game();
    const Handle pc = s.player();
    if (!g.store.alive(pc))
    {
        return;
    }
    const auto check_line = [](const ItemAction &x)
    {
        return std::format(
            "{}\t{}\t{}\t{}",
            field(x.label),
            x.check.cost,
            x.check.ok() ? "1" : "0",
            field(x.check.ok() ? std::string() : std::string(name_of(x.check.reason))));
    };
    // The inventory (sheets.md, section 2): its header of
    // numbers, then the tree's rows.
    const InventoryTotals tot = inventory_totals(g, pc);
    out.format(
        "#inv_totals\n{}\t{}\t{}\t{}\t{}\t{}\t{}\t{}\n",
        grams(tot.carried_g),
        grams(tot.carry_g),
        litres(tot.volume_ml),
        litres(tot.room_ml),
        tot.longest_mm / 10,
        tot.holsters_used,
        tot.holsters,
        tot.over_ap);
    out += "#inv\n";
    for (const InventoryRow &r : inventory_rows(g, pc))
    {
        const char *kind = r.kind == InventoryRow::Kind::heading ? "h"
                           : r.kind == InventoryRow::Kind::hand  ? "a"
                           : r.kind == InventoryRow::Kind::pocket
                               ? "p"
                               : "i";
        out.format(
            "{}\t{}\t{}\t{}\t{}\t{}\t{}\t{}\n",
            kind,
            r.depth,
            field(r.label),
            field(r.detail),
            r.item,
            r.holder,
            r.slot,
            field(r.category));
    }
    // An item's card (sheets.md, section 6) and its actions.
    p.card_acts.clear();
    p.move_acts.clear();
    if (p.card_item != 0)
    {
        const Handle it = g.store.find(p.card_item);
        const ItemType *t = g.item_of(it);
        if (t == nullptr)
        {
            p.card_item = 0;
        }
        else
        {
            out += "#card\n" + field(name_of_entity(it)) + "\titem:" + field(t->id) + "\t"
                   + field(t->description) + "\t" + std::to_string(p.card_item) + "\t"
                   + (p.card_move ? "1" : "0") + "\n";
            const auto line = [&](std::string text) { out += "line\t" + field(text) + "\n"; };
            if (const Resist *r = g.store.get<Resist>(it); r && r->sdc.max > 0)
            {
                line(std::format("Condition: SDC {} of {}{}", r->sdc.cur, r->sdc.max, r->broken ? ", broken" : ""));
            }
            line(std::format("{} · {} · {} cm long · {}", grams(g.mass_g(it)), litres(g.volume_ml(it)),
                             t->length_mm / 10, t->category));
            if (t->main_material != 0)
            {
                line("Made of " + std::string(g.catalog.material(t->main_material).id));
            }
            if (t->melee)
            {
                std::int32_t dmg = 0;
                for (const DamageSpec &d : t->melee->damage)
                {
                    dmg += d.amount;
                }
                line(std::format("Hits for {}, {} AP, reach {}", dmg, t->melee->ap_cost, t->melee->reach));
            }
            if (t->ranged)
            {
                const Item *i = g.store.get<Item>(it);
                line(std::format("Fires {}: {} AP a shot, range {} of {}, loaded {} of {}", t->ranged->ammo_type,
                                 t->ranged->ap_cost, t->ranged->range_increment, t->ranged->range_max,
                                 i ? i->charges : 0, t->ranged->magazine));
            }
            if (t->hands > 0)
            {
                line(std::format("{} · {}", t->hands >= 2 ? "Two hands" : "One hand",
                                 grip_name(grip_of(g, it))));
                const GripTerms gt = grip_terms(g, pc, it);
                if (gt.accuracy != 0 || gt.ap_pct != 0 || gt.ap_add != 0)
                {
                    line(std::format("As held: accuracy {:+}, AP +{}% +{}", gt.accuracy, gt.ap_pct, gt.ap_add));
                }
            }
            if (t->armour)
            {
                const Resistance r = item_resistance(g, it);
                std::string dr;
                for (std::size_t k = 0; k < damage_type_count; ++k)
                {
                    const auto d = static_cast<DamageType>(k);
                    if (r[d] != 0)
                    {
                        dr += (dr.empty() ? "" : ", ") + std::string(name_of(d)) + " " + std::to_string(r[d]);
                    }
                }
                std::string covers;
                for (const std::string &c : t->armour->covers)
                {
                    covers += (covers.empty() ? "" : ", ") + c;
                }
                line(std::format("Worn {} over {}{}: coverage {} per 1000, encumbrance {}",
                                 name_of(t->armour->layer), covers, t->armour->sided ? " (one side)" : "",
                                 t->armour->coverage, t->armour->encumbrance));
                if (!dr.empty())
                {
                    line("Resists " + dr);
                }
            }
            for (std::size_t k = 0; k < t->pockets.size(); ++k)
            {
                const PocketSpec &pk = t->pockets[k];
                const PocketFill f = pocket_fill(g, it, static_cast<std::int32_t>(k));
                line(std::format("{}: {} item{}{}{} · reach {} AP", pk.name, f.items, f.items == 1 ? "" : "s",
                                 pk.max_volume_ml > 0 ? " · " + litres(f.volume) + " of " + litres(pk.max_volume_ml)
                                                      : std::string(),
                                 pk.max_weight_g > 0 ? " · " + grams(f.weight) + " of " + grams(pk.max_weight_g)
                                                     : std::string(),
                                 pocket_reach(g, pc, it, static_cast<std::int32_t>(k))));
            }
            out += "#card_do\n";
            for (const ItemAction &x : item_actions(g, pc, it))
            {
                out += check_line(x) + "\n";
                p.card_acts.push_back(x.act);
            }
            if (p.card_move)
            {
                out += "#move_to\n";
                for (const MoveSpot &m : move_to_spots(g, pc, it))
                {
                    out += check_line(m.action) + "\t"
                           + field(m.spot.to.kind == PlaceKind::wielded
                                       ? std::string("a hand")
                                       : litres(std::max<std::int64_t>(0, m.spot.room_ml)) + " left")
                           + "\n";
                    p.move_acts.push_back(m.action.act);
                }
            }
        }
    }
    // The Hands view (sheets.md, section 4): each hand, what
    // it holds and how, and its buttons; the loadouts.
    p.hand_acts.clear();
    out += "#hands\n";
    const BodyPlan *plan = g.plan_of(pc);
    for (const std::int32_t h : g.hand_parts(pc))
    {
        const Handle in = g.in_hand(pc, h);
        std::string side = plan ? plan->parts[static_cast<std::size_t>(h)].id : "hand";
        side = side.ends_with("left") ? "Left hand" : side.ends_with("right") ? "Right hand" : side;
        if (is_primary(g, pc, h))
        {
            side += " (primary)";
        }
        std::string terms;
        if (in)
        {
            const GripTerms gt = grip_terms(g, pc, in);
            if (gt.off_hand)
            {
                terms = std::format("off hand: accuracy {:+}, AP +{}%", gt.accuracy, gt.ap_pct);
            }
            else if (gt.accuracy != 0 || gt.ap_add != 0)
            {
                terms = std::format("accuracy {:+}, AP +{}", gt.accuracy, gt.ap_add);
            }
        }
        out.format("{}\t{}\t{}\t{}\t{}\t{}\n", h, field(side), in ? g.store.id(in) : 0,
                           field(in ? name_of_entity(in) : std::string("empty")),
                           field(in ? std::string(grip_name(grip_of(g, in))) : std::string()), field(terms));
        if (in && hand_of(g, in) == h)
        {
            std::vector<Act> &acts = p.hand_acts[h];
            for (const ItemAction &x : item_actions(g, pc, in))
            {
                if (x.act.verb == Verb::drop)
                {
                    continue;
                }
                out.format("hand_do\t{}\t{}\t{}\n", h, acts.size(), check_line(x));
                acts.push_back(x.act);
            }
        }
    }
    out += "#loadouts\n";
    if (const Hands *hs = g.store.get<Hands>(pc))
    {
        for (std::size_t k = 0; k < hs->loadouts.size(); ++k)
        {
            const Loadout &l = hs->loadouts[k];
            Act a;
            a.verb = Verb::switch_loadout;
            a.actor = s.player_id();
            a.param = static_cast<std::int32_t>(k);
            const ActCheck c = can(g, a);
            std::string holds;
            for (const LoadoutHand &e : l.hands)
            {
                const Handle it = g.store.find(e.item);
                holds += (holds.empty() ? "" : ", ") + (it ? name_of_entity(it) : std::string("(gone)"))
                         + (e.both ? " in both hands" : "");
            }
            out.format("{}\t{}\t{}\t{}\t{}\t{}\n", k, field(l.name), c.cost, c.ok() ? "1" : "0",
                               field(c.ok() ? std::string() : std::string(name_of(c.reason))),
                               field(holds.empty() ? std::string("empty hands") : holds));
        }
    }
    // The body (sheets.md, section 7).
    out += "#body\n";
    for (const PartState &ps : body_state(g, pc))
    {
        std::string layers;
        std::string layer_rows;
        for (const LayerState &l : ps.layers)
        {
            std::string dr;
            for (std::size_t k = 0; k < damage_type_count; ++k)
            {
                const auto d = static_cast<DamageType>(k);
                if (l.resist[d] != 0)
                {
                    dr += (dr.empty() ? (is_physical(d) ? " DR " : " ER ") : ", ") + std::string(name_of(d)) + " "
                          + std::to_string(l.resist[d]);
                }
            }
            const std::string one
                = std::format("{} ({}, SDC {} of {}{})", l.name, name_of(l.layer), l.sdc, l.sdc_max, dr);
            layers += (layers.empty() ? "" : "; ") + one;
            layer_rows += std::format("layer\t{}\t{}\t{}\n", ps.index, l.item, field(one));
        }
        std::string injuries;
        for (const auto &[kind, wound] : ps.injuries)
        {
            injuries += (injuries.empty() ? "" : ", ") + std::string(name_of(kind)) + (wound ? " (wound)" : "");
        }
        std::string state = ps.severed ? "severed" : ps.broken ? "broken" : "";
        const Handle holds = g.store.find(ps.holds);
        out.format(
            "{}\t{}\t{}\t{}\t{}\t{}\t{}\t{}\t{}\t{}\t{}\t{}\t{}\n",
            ps.index,
            field(ps.id),
            ps.row,
            ps.column,
            ps.hp,
            ps.hp_max,
            ps.pdc,
            ps.pdc_max,
            ps.encumbrance,
            field(holds ? name_of_entity(holds) + " (" + std::string(grip_name(ps.grip)) + ")"
                        : ps.hand ? std::string("empty hand") : std::string()),
            field(state),
            field(layers),
            field(injuries));
        out += layer_rows;
    }
    // Pools and conditions (sheets.md, section 8).
    out += "#pools\n";
    if (const Pools *pl = g.store.get<Pools>(pc))
    {
        out.format("HP\t{}\t{}\nPDC\t{}\t{}\nStamina\t{}\t{}\nFocus\t{}\t{}\n", pl->hp.cur, pl->hp.max,
                           pl->pdc.cur, pl->pdc.max, pl->stamina.cur, pl->stamina.max, pl->focus.cur, pl->focus.max);
        if (pl->energy.max > 0)
        {
            out.format("Energy\t{}\t{}\n", pl->energy.cur, pl->energy.max);
        }
    }
    out += "#conditions\n";
    if (const Conditions *c = g.store.get<Conditions>(pc))
    {
        for (const ConditionAt &x : c->list)
        {
            out.format("{}\t{}\t{}\t{}\n", name_of(x.kind), x.stacks, field(condition_does(x.kind)),
                               x.turns < 0 ? std::string("until treated") : std::format("{} turns", x.turns));
        }
    }
    // Stats, skills, traits (sheets.md, section 9).
    out += "#stats\n";
    if (const Sheet *sh = g.store.get<Sheet>(pc))
    {
        for (std::size_t i = 0; i < attr_count; ++i)
        {
            const auto a = static_cast<Attr>(i);
            out.format("{}\t{}\t{:+}\t{}\n", attr_name(a), sh->current[a], sh->current.modifier(a),
                               sh->potential[a]);
        }
        const Derived d = g.derived(pc);
        out += "#derived\n";
        out.format(
            "HP\t{}\nPDC\t{}\nWound threshold\t{}\nAP a turn\t{}\nStamina\t{}\nFocus\t{}\nCarry\t{}\n"
            "Walk\t{}.{} m a second\nRun\t{}.{} m a second\nJump\t{} cm\nLeap\t{} cm\n",
            d.hp_max, d.pdc_max, d.wound_threshold, g.budget(pc), d.stamina_max, d.focus_max, grams(d.carry_g),
            d.walk_mm / 1000, (d.walk_mm % 1000) / 100, d.run_mm / 1000, (d.run_mm % 1000) / 100, d.jump_mm / 10,
            d.leap_mm / 10);
        out += "#skills\n";
        for (const SkillInfo &k : g.catalog.skills())
        {
            if (!k.visible)
            {
                continue;
            }
            std::int64_t unused = -1;
            for (const SkillEntry &e : sh->skills.entries())
            {
                if (e.skill == k.id && e.last_used > 0)
                {
                    unused = std::max<std::int64_t>(0, static_cast<std::int64_t>(g.day()) - e.last_used);
                }
            }
            out.format("{}\t{}\t{}\n", field(k.name), sh->skills.level(k.id),
                               unused < 0 ? std::string("never used") : std::format("{} days unused", unused));
        }
        out += "#traits\n";
        if (const Mind *m = g.store.get<Mind>(pc))
        {
            for (std::size_t i = 0; i < engine_trait_count && i < m->traits.size(); ++i)
            {
                out.format("{}\t{}\n", name_of(static_cast<Trait>(i)), m->traits[i]);
            }
        }
        if (g.ambidextrous(pc))
        {
            out += "ambidextrous\tboth hands work as the primary\n";
        }
        if (sh->has(Proficiency::off_hand))
        {
            out += "off-hand weapons\tno off-hand penalty\n";
        }
        if (sh->has(Proficiency::combat_reflexes))
        {
            out += "combat reflexes\ta proficiency\n";
        }
    }
    // The transfer pane (sheets.md, section 5): a cell
    // beside, and what lies there.
    if (p.transfer)
    {
        const Location here = g.store.place(pc);
        const TileAbs cell = here.cell + *p.transfer;
        out.format("#transfer\n{}\t{}\n", p.transfer->x, p.transfer->y);
        if (here.kind == PlaceKind::grid)
        {
            for (const Handle h : g.store.at(here.grid, cell))
            {
                if (g.store.get<Item>(h) == nullptr || g.is_living(h))
                {
                    continue;
                }
                out.format("item\t{}\t{}\t{}\n", g.store.id(h), field(name_of_entity(h)),
                                   field(grams(g.mass_g(h)) + " · " + litres(g.volume_ml(h))));
                for (const Held &x : g.store.held_by(h))
                {
                    out.format("inside\t{}\t{}\t{}\n", g.store.id(x.what), field(name_of_entity(x.what)),
                                       field(grams(g.mass_g(x.what))));
                }
            }
        }
    }
}

void
GameModel::on_command(Telegraph &t, std::string_view line)
{
#if defined(SQGAME_CONSOLE)
    Play &p = *play_;
    CommandContext
        ctx{*p.session, p.inspected, 0, {}, false};
    if (!p.choices.empty() && p.chosen < p.choices.size())
    {
        ctx.target = p.choices[p.chosen].what;
    }
    const auto ran = p.commands.run(ctx, line);
    const bool ok = ran.has_value();
    if (!ran.has_value())
    {
        ctx.say(ran.error());
    }
    if (ctx.save)
    {
        p.save_asked = true;
        auto done = save_game();
        ctx.say(done.has_value() ? "saved" : done.error());
    }
    std::string out;
    for (const std::string &l : ctx.lines)
    {
        out += l;
        out += '\n';
    }
    if (out.empty())
    {
        out = ok ? "ok\n" : "failed\n";
    }
    ++console_seq_;
    if (t.state(keys::console, std::string_view(out))
        == sq::messaging::SendResult::too_large)
    {
        // Never an empty answer: what came of it, in a
        // line.
        const std::string said = std::format(
            "the answer was {} bytes, more than the "
            "console's link to the game takes\n",
            out.size());
        static_cast<void>(
            t.state(keys::console, std::string_view(said)));
    }
    static_cast<void>(
        t.state(keys::console_seq, console_seq_));
    run_until_waiting();
    publish(t);
#else
    static_cast<void>(t);
    static_cast<void>(line);
#endif
}

void
GameModel::note_log()
{
    Play &p = *play_;
    const Game &g = p.session->game();
    for (p.log_at = g.log_from(p.log_at); p.log_at < g.log_end(); ++p.log_at)
    {
        if (auto line = log_text(
                g,
                g.log_at(p.log_at),
                p.session->player_id()))
        {
            log_lines_.push_back(std::move(*line));
        }
    }
    if (log_lines_.size() > 100)
    {
        log_lines_.erase(
            log_lines_.begin(),
            log_lines_.end() - 100);
    }
}

std::vector<std::string>
GameModel::life_record()
{
    Play &p = *play_;
    Session &s = *p.session;
    const Game &g = s.game();
    const LifeStats &l = s.life();
    const Handle pc = s.player();
    std::vector<std::string> out;
    const std::string who = species_name(g, pc);
    const std::int64_t end = l.died_turn >= 0 ? l.died_turn : g.turn;
    const std::int64_t lived = std::max<std::int64_t>(0, end - l.born_turn);
    // The life (death.md, section 2; ours).
    out.push_back(l.died_turn >= 0
                      ? std::format("You died on {}.", game_date(l.died_turn))
                      : std::format("You live, on {}.", game_date(g.turn)));
    std::string cause;
    if (l.died_turn >= 0)
    {
        if (l.killer_species != 0)
        {
            const Species &k = g.catalog.species(l.killer_species);
            cause = "Killed by a " + (k.name.empty() ? k.id : k.name) + ".";
        }
        else if (l.last_damage_note == "bleed")
        {
            cause = "Bled to death.";
        }
        else
        {
            cause = "Died of your wounds.";
        }
        out.push_back(cause);
    }
    const auto count = [](std::int64_t n, std::string_view one)
    {
        return std::format("{} {}{}", n, one, n == 1 ? "" : "s");
    };
    out.push_back(std::format(
        "A {}, alive {}, {} and {} of play.",
        who,
        count(lived / 86400, "day"),
        count(lived / 3600 % 24, "hour"),
        count(lived / 60 % 60, "minute")));
    const Location at = s.where();
    out.push_back(std::format(
        "Last seen at {}, {} on storey {}.",
        at.cell.x,
        at.cell.y,
        at.cell.z));
    // The stats (ours).
    out.push_back("");
    std::string kills = std::format("Kills: {}", l.total_kills());
    if (!l.kills.empty())
    {
        kills += " (";
        bool first = true;
        for (const auto &[species, n] : l.kills)
        {
            std::string name = "something";
            if (species != 0)
            {
                const Species &k = g.catalog.species(species);
                name = k.name.empty() ? k.id : k.name;
            }
            kills += std::format("{}{} {}", first ? "" : ", ", n, name);
            first = false;
        }
        kills += ")";
    }
    out.push_back(kills + ".");
    out.push_back(std::format(
        "Attacks: {}, {} hit and {} missed.", l.attacks, l.hits, l.misses));
    out.push_back(std::format(
        "Damage dealt: {}. Damage taken: {}, from {} blows that landed.",
        l.damage_dealt,
        l.damage_taken,
        l.hit_by));
    out.push_back(std::format("Steps walked: {}.", l.steps));
    // The world (Jesse: "world data"; what it holds is ours).
    out.push_back("");
    std::string campaign = p.campaign.empty() ? std::string("this campaign") : p.campaign;
    for (const Installed &i : library_.cartridges())
    {
        if (i.manifest.id == p.campaign && !i.manifest.title.empty())
        {
            campaign = i.manifest.title;
        }
    }
    out.push_back(std::format("The world: {}, {}.", campaign, game_date(g.turn)));
    std::size_t living = 0;
    for (const Handle h : g.store.with<Sheet>())
    {
        living += g.is_living(h) ? 1 : 0;
    }
    out.push_back(std::format(
        "Beings alive in the world: {}. Cells you remembered: {}.",
        living,
        s.memory().count()));
    return out;
}

std::string
GameModel::name_of_entity(Handle h) const
{
    return species_name(play_->session->game(), h);
}

void
GameModel::publish(Telegraph &t)
{
    if (!play_)
    {
        return;
    }
    Session &s = *play_->session;
    const View v = s.view();
    const auto bytes = write_view(v);
    put(t, view_snapshot, bytes);
    note_log();
    // Counted as the log is read, so a long game's dropped
    // events are counted first.
    static_cast<void>(s.life());
    if (s.dead())
    {
        // Nothing left to aim (the attack window showed beside
        // the death screen in Jesse's play, 2026-12-24).
        play_->aim.reset();
    }
    publish_info(t);
    if (s.dead() && !play_->death_shown)
    {
        play_->death_shown = true;
        open_screen(t, "death");
    }
}

void
GameModel::publish_names(Telegraph &t)
{
    if (!play_)
    {
        return;
    }
    sq::ArenaText out(sq::scratch());
    for (const std::string_view kind :
         {"terrain",
          "furniture",
          "species",
          "item",
          "field"})
    {
        for (const Record &r :
             play_->content->records(kind))
        {
            std::string name(r.text("name"));
            if (name.empty())
            {
                name = r.id;
            }
            std::string symbol(r.text("symbol"));
            if (symbol.empty() && !name.empty())
            {
                symbol = name.substr(0, 1);
            }
            out.format(
                "{}\t{}\t{}\t{}\t{}\t{}\n",
                kind,
                r.number,
                field(r.full_id),
                field(symbol),
                field(r.text("color")),
                field(name));
        }
    }
    put_text(t, names_snapshot, out);
}

void
GameModel::publish_info(Telegraph &t)
{
    // Built in the turn's scratch and copied by the send: no heap
    // block for the text, however long it grows.
    sq::ArenaText out(sq::scratch());
    out += "#campaigns\n";
    for (const Installed &i : library_.cartridges())
    {
        if (i.manifest.kind != CartridgeKind::campaign)
        {
            continue;
        }
        std::string universe;
        for (const Requirement &r : i.manifest.needs)
        {
            if (const Installed *u = library_.find(r.id);
                u != nullptr
                && u->manifest.kind
                       == CartridgeKind::universe)
            {
                universe = u->manifest.title.empty()
                               ? u->manifest.id
                               : u->manifest.title;
            }
        }
        out.format(
            "{}\t{}\t{}\n",
            field(i.manifest.id),
            field(
                i.manifest.title.empty()
                    ? i.manifest.id
                    : i.manifest.title),
            field(universe));
    }
    out += "#saves\n";
    for (const Slot &s : library_.saves())
    {
        const auto when = std::chrono::sys_seconds(
            std::chrono::seconds(s.written));
        out.format(
            "{}\t{}\t{}\t{:%Y-%m-%d %H:%M}\t{}\n",
            field(s.slot),
            field(s.campaign),
            s.turn > 0 ? game_date(s.turn)
                       : std::string("unknown date"),
            when,
            field(s.problem));
    }
    out += "#cartridges\n";
    for (const Installed &i : library_.cartridges())
    {
        out.format(
            "{}\t{}\t{}\t{}\n",
            kind_name(i.manifest.kind),
            field(i.manifest.id),
            field(i.manifest.version),
            field(i.manifest.title));
    }
    if (play_)
    {
        Play &p = *play_;
        Session &s = *p.session;
        Game &g = s.game();
        out += "#log\n";
        const std::size_t from
            = log_lines_.size() > 40
                  ? log_lines_.size() - 40
                  : 0;
        for (std::size_t i = from; i < log_lines_.size();
             ++i)
        {
            out += field(log_lines_[i]) + "\n";
        }
        // The date, and the turn for the calendar.
        out += "#date\n" + game_date(g.turn) + "\t" + std::to_string(g.turn) + "\n";
        if (!time_lines_.empty())
        {
            out += "#time\n";
            std::uint64_t n = times_noted_ - time_lines_.size();
            for (const std::string &line : time_lines_)
            {
                out += std::to_string(++n) + "\t" + field(line)
                       + "\n";
            }
        }
        if (s.dead())
        {
            out += "#death\n";
            for (const std::string &line : life_record())
            {
                out += field(line) + "\n";
            }
        }
        if (!p.modes.empty())
        {
            const BindingSet &b = p.modes.current();
            out += "#mode\n" + field(b.id) + "\t"
                   + field(b.name.empty() ? b.id : b.name)
                   + "\n#keys\n";
            for (std::size_t k = 0; k < b.keys.size(); ++k)
            {
                for (std::size_t slot = 0; slot < 9; ++slot)
                {
                    const std::string &a
                        = b.keys[k].slots[slot];
                    if (!a.empty())
                    {
                        out.format(
                            "{}\t{}\t{}\n",
                            k,
                            slot,
                            field(a));
                    }
                }
            }
        }
        const TileAbs pc = s.where().cell;
        const TileAbs corner{
            pc.x - s.views.width / 2,
            pc.y - s.views.height / 2,
            pc.z};
        auto local = [&](TileAbs c)
        {
            return std::format(
                "{}\t{}\t{}",
                c.x - corner.x,
                c.y - corner.y,
                corner.z - c.z);
        };
        if (!p.choosing.empty())
        {
            out += "#choosing\n" + field(p.choosing) + "\t"
                   + std::to_string(p.chosen) + "\n";
            for (const TargetChoice &c : p.choices)
            {
                std::string what = "here";
                if (c.what != 0)
                {
                    what = name_of_entity(
                        g.store.find(c.what));
                }
                out += local(c.cell) + "\t"
                       + (c.valid ? "1" : "0") + "\t"
                       + field(what) + "\n";
            }
        }
        if (p.aim)
        {
            // The target square and the attack window's lines:
            // label, action points, 1 when it can be thrown,
            // and why not.
            const char *kind = p.aim_kind == Play::AimKind::attack    ? "attack"
                               : p.aim_kind == Play::AimKind::inspect ? "inspect"
                                                                       : "peek";
            out += "#aim\n" + local(*p.aim) + "\t" + kind + "\n#attacks\n";
            for (const AttackOption &o : p.aim_kind == Play::AimKind::attack
                                             ? attack_options(s, *p.aim)
                                             : std::vector<AttackOption>{})
            {
                // label, action points, can be thrown, why not,
                // hidden, the line's key
                out += field(o.label) + "\t" + std::to_string(o.cost) + "\t"
                       + (o.valid ? "1" : "0") + "\t"
                       + field(o.valid ? std::string() : std::string(name_of(o.reason))) + "\t"
                       + (o.hidden ? "1" : "0") + "\t" + field(o.key) + "\n";
            }
        }
        if (p.inspected)
        {
            const TileAbs cell = *p.inspected;
            const std::uint32_t grid = s.where().grid;
            out += "#inspect\n" + local(cell) + "\n";
            // What the player character sees or remembers
            // in the cell: beings, items, furniture, field,
            // terrain (hud.md, section 5).
            const View v = s.view();
            const std::int32_t lx = cell.x - v.corner.x;
            const std::int32_t ly = cell.y - v.corner.y;
            Visibility seen = Visibility::unseen;
            if (lx >= 0 && ly >= 0 && lx < v.width
                && ly < v.height)
            {
                seen = v.cell(lx, ly).seen();
            }
            const Content &content = *p.content;
            p.inspect_dos.clear();
            auto line = [&](std::string_view kind,
                            const Record *r,
                            std::string_view prefix,
                            std::vector<InspectDo> dos = {})
            {
                if (r == nullptr)
                {
                    return;
                }
                std::string name(r->text("name"));
                if (name.empty())
                {
                    name = r->id;
                }
                out.format(
                    "{}\t{}\t{}\t{}:{}",
                    kind,
                    field(std::string(prefix) + name),
                    field(r->text("description")),
                    kind,
                    field(r->full_id));
                // Its action buttons' labels after the picture.
                for (const InspectDo &d : dos)
                {
                    out += "\t" + field(d.label);
                }
                out += "\n";
                p.inspect_dos.push_back(std::move(dos));
            };
            const TileAbs pc_cell = s.where().cell;
            const auto ok = [&](const Act &a) { return can(g, a).ok(); };
            const auto act_of = [&](Verb v)
            {
                Act a;
                a.verb = v;
                a.actor = s.player_id();
                return a;
            };
            // Inspect its features: a close look, 100 points.
            const auto features = [&](WorldId target)
            {
                Act a = act_of(Verb::inspect);
                a.target = target;
                a.point = cell;
                a.param = 1;
                return InspectDo{"Inspect features", InspectDo::How::act, a, cell};
            };
            // A cell's own: doors open and close, a peek past one
            // beside, stairs to climb, a place to walk to.
            const auto cell_dos = [&]()
            {
                std::vector<InspectDo> dos;
                for (const Verb v : {Verb::open, Verb::close})
                {
                    Act a = act_of(v);
                    a.point = cell;
                    if (ok(a))
                    {
                        dos.push_back({v == Verb::open ? "Open" : "Close", InspectDo::How::act, a, cell});
                    }
                }
                if (Game::steps(pc_cell, cell) == 1 && cell.z == pc_cell.z)
                {
                    for (std::int32_t h = 0; h < 8; ++h)
                    {
                        if (pc_cell + headings[static_cast<std::size_t>(h)] == cell)
                        {
                            Act a = act_of(Verb::peek);
                            a.param = h;
                            if (ok(a))
                            {
                                dos.push_back({"Peek", InspectDo::How::act, a, cell});
                            }
                        }
                    }
                }
                const Cell here_c = g.cell(grid, cell);
                const TileAbs under{cell.x, cell.y, static_cast<std::int8_t>(cell.z - 1)};
                const bool up = g.terrain_of(here_c).climbs;
                const bool down = g.terrain_of(g.cell(grid, under)).climbs;
                if (cell != pc_cell && !s.route_to(cell).cells.empty())
                {
                    if (up || down)
                    {
                        dos.push_back({up ? "Go up" : "Go down", InspectDo::How::walk, {}, cell});
                        dos.push_back({up ? "Run up" : "Run down", InspectDo::How::run, {}, cell});
                    }
                    else
                    {
                        dos.push_back({"Go here", InspectDo::How::walk, {}, cell});
                    }
                }
                else if (cell == pc_cell && (up || down))
                {
                    Act a = act_of(Verb::move);
                    a.param = up ? 8 : 9;
                    if (ok(a))
                    {
                        dos.push_back({up ? "Go up" : "Go down", InspectDo::How::act, a, cell});
                        a.param2 = 1;
                        dos.push_back({up ? "Run up" : "Run down", InspectDo::How::act, a, cell});
                    }
                }
                dos.push_back(features(0));
                return dos;
            };
            if (seen == Visibility::unseen)
            {
                out += "none\tUnseen\tYou have not seen "
                       "this "
                       "place.\t\n";
            }
            else
            {
                if (seen == Visibility::visible)
                {
                    for (const Handle h :
                         g.store.at(grid, cell))
                    {
                        const Identity *id
                            = &g.store.identity(h);
                        if (g.store.get<Item>(h) != nullptr)
                        {
                            std::vector<InspectDo> dos;
                            Act a = act_of(Verb::pick_up);
                            a.target = g.store.id(h);
                            if (ok(a))
                            {
                                dos.push_back({"Pick up", InspectDo::How::act, a, cell});
                            }
                            dos.push_back(features(g.store.id(h)));
                            line(
                                "item",
                                content.find(
                                    "item",
                                    id->templ),
                                "",
                                std::move(dos));
                        }
                        else
                        {
                            std::vector<InspectDo> dos;
                            if (h != s.player())
                            {
                                dos.push_back({"Attack", InspectDo::How::aim, {}, cell});
                                dos.push_back(features(g.store.id(h)));
                            }
                            line(
                                "species",
                                content.find(
                                    "species",
                                    id->templ),
                                h == s.player() ? "You: "
                                                : "",
                                std::move(dos));
                        }
                    }
                }
                const Cell c = g.cell(grid, cell);
                // The cell's own buttons go on its furniture's
                // card, else its terrain's.
                if (c.furniture != 0)
                {
                    line(
                        "furniture",
                        content.find(
                            "furniture",
                            c.furniture),
                        "",
                        cell_dos());
                }
                line(
                    "terrain",
                    content.find("terrain", c.terrain),
                    seen == Visibility::remembered
                        ? "Remembered: "
                        : "",
                    c.furniture != 0 ? std::vector<InspectDo>{} : cell_dos());
            }
            const Route r = s.route_to(cell);
            if (!r.cells.empty())
            {
                out += "#route\n";
                for (const TileAbs &c : r.cells)
                {
                    out += local(c) + "\n";
                }
            }
        }
        // The wielded item's card and the armour card (Jesse,
        // 2026-12-24): name, picture id, then its lines.
        {
            const Handle pc_h = s.player();
            const auto sdc_line = [&](Handle h) -> std::string
            {
                if (const Resist *r = g.store.get<Resist>(h); r && r->sdc.max > 0)
                {
                    return std::format("SDC {}/{}", r->sdc.cur, r->sdc.max);
                }
                return {};
            };
            const auto resist_of = [&](Handle h, const ItemType &t)
            {
                Resistance r = t.armour ? t.armour->resist : t.resist;
                if (const Resist *x = g.store.get<Resist>(h))
                {
                    r.add(x->extra);
                }
                return r;
            };
            // "DR bash 2, cut 1" (physical) or "ER heat 1"
            // (energy); every type when `all`, else the ones
            // above zero.
            const auto resist_line = [](const Resistance &r, bool physical, bool all)
            {
                std::string line;
                for (std::size_t i = 0; i < damage_type_count; ++i)
                {
                    const auto d = static_cast<DamageType>(i);
                    if (is_physical(d) != physical || (!all && r[d] == 0))
                    {
                        continue;
                    }
                    line += (line.empty() ? std::string(physical ? "DR " : "ER ") : std::string(", "))
                            + std::string(name_of(d)) + " " + std::to_string(r[d]);
                }
                return line;
            };
            std::string wielded;
            std::string armour;
            for (const Held &x : g.store.held_by(pc_h))
            {
                const ItemType *type = g.item_of(x.what);
                if (type == nullptr)
                {
                    continue;
                }
                const std::string name = field(name_of_entity(x.what));
                if (x.how == PlaceKind::wielded)
                {
                    wielded += name + "\titem:" + field(type->id);
                    if (type->melee)
                    {
                        std::int32_t dmg = 0;
                        for (const DamageSpec &d : type->melee->damage)
                        {
                            dmg += d.amount;
                        }
                        wielded += std::format("\tHits for {}, {} AP", dmg, type->melee->ap_cost);
                    }
                    if (type->ranged)
                    {
                        const Item *it = g.store.get<Item>(x.what);
                        wielded += std::format("\tLoaded {} of {}", it ? it->charges : 0, type->ranged->magazine);
                    }
                    if (const std::string c = sdc_line(x.what); !c.empty())
                    {
                        wielded += "\t" + c;
                    }
                    wielded += "\n";
                }
                else if (x.how == PlaceKind::worn && type->armour)
                {
                    const Resistance r = resist_of(x.what, *type);
                    std::string covers;
                    for (const std::string &c : type->armour->covers)
                    {
                        covers += (covers.empty() ? "" : ", ") + c;
                    }
                    // name, picture, layer, SDC, DR, ER (the
                    // card's lines), then the details a tap
                    // shows: every DR and ER, covers, coverage,
                    // encumbrance, description.
                    armour += std::format(
                        "{}\titem:{}\t{}\t{}\t{}\t{}\t{}\t{}\tCovers {}\tCoverage {} per 1000\tEncumbrance {}\t{}\n",
                        name,
                        field(type->id),
                        field("Layer: " + std::string(name_of(type->armour->layer))),
                        field(sdc_line(x.what)),
                        field(resist_line(r, true, false)),
                        field(resist_line(r, false, false)),
                        field(resist_line(r, true, true)),
                        field(resist_line(r, false, true)),
                        field(covers),
                        type->armour->coverage,
                        type->armour->encumbrance,
                        field(type->description));
                }
            }
            if (!wielded.empty())
            {
                out += "#wielded\n" + wielded;
            }
            if (!armour.empty())
            {
                out += "#armour\n" + armour;
            }
        }
        // The character sheet's tabs (sheets.md).
        publish_sheets(out);
        // The sheets: stats, conditions, inventory.
        out += "#sheet\n";
        const Handle pc_h = s.player();
        if (const Sheet *sh = g.store.get<Sheet>(pc_h))
        {
            for (std::size_t i = 0; i < attr_count; ++i)
            {
                const auto a = static_cast<Attr>(i);
                out.format(
                    "Stats\t{}\t{}\n",
                    attr_name(a),
                    sh->current[a]);
            }
        }
        if (const Conditions *c
            = g.store.get<Conditions>(pc_h))
        {
            for (const ConditionAt &x : c->list)
            {
                out.format(
                    "Conditions\t{}\t{}\n",
                    name_of(x.kind),
                    x.stacks);
            }
        }
        for (const Held &x : g.store.held_by(pc_h))
        {
            const char *how
                = x.how == PlaceKind::wielded ? "in hand"
                  : x.how == PlaceKind::worn  ? "worn"
                                              : "carried";
            out.format(
                "Inventory\t{}\t{}\n",
                field(name_of_entity(x.what)),
                how);
        }
    }
    put_text(t, info_snapshot, out);
}

} // namespace sqgame::player
