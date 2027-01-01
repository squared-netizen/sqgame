// The player program on the desktop build (player-app.md,
// section 10; hud.md, section 8): squared's App and Stage on
// the host with the null graphics backend, the model on its
// own thread, driven as a finger would drive it. Cartridges
// imported from "shared storage" and exported again are the
// same bytes; a new game starts in the test compound; acts
// from the pad and the keys reach the model; Back opens the
// pause menu; a save, a quit to the title and Continue give
// the same world; background saves and no turn passes; the
// model ends its turns with the UI stopped; a tap inspects,
// a second walks; the crash log exports; the look pane stays
// sound while a hound it shows fights the player character;
// idle frames allocate nothing; a soak of random play with a
// pack of hounds stays sound; death shows the life and its
// stats, which export.
#include "check.hpp"

import std;
import sq.app;
import sq.console;
import sq.assets;
import sq.dev;
import sq.drive;
import sq.files;
import sq.graphics;
import sq.gui;
import sq.messaging;
import sq.settings;
import sq.stage;
import sqgame;
import sqgame.player.library;
import sqgame.player.model;
import sqgame.player.ui;

#include "fixtures.hpp"

/// What lets the test look at the Stage's widgets.
struct sq::detail::StageProbe final
{
    [[nodiscard]] static sq::gui::Ui *
    ui(sq::Stage &stage) noexcept
    {
        return stage.ui();
    }
};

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

// Landscape, as Jesse's phone is held: 2340 by 1080
// pixels, 1560 by 720 units.
constexpr int pixel_width = 2340;
constexpr int pixel_height = 1080;
constexpr float logical_width = 1560.0F;
constexpr float logical_height = 720.0F;

std::vector<std::string> reports;

void
collect(void * /*context*/, std::string_view line) noexcept
{
    reports.emplace_back(line);
}

[[nodiscard]] bool
reported(std::string_view part)
{
    for (const std::string &line : reports)
    {
        if (line.find(part) != std::string::npos)
        {
            return true;
        }
    }
    return false;
}

sq::files::PosixFileSystemRoots
roots_at(const std::string &assets, const std::string &local)
{
    sq::files::PosixFileSystemRoots roots;
    roots.internal_root = assets;
    roots.local_root = local;
    return roots;
}

struct Platform
{
    Platform(const std::string &assets, const std::string &local)
        : files(roots_at(assets, local))
        , cache(files)
        , runtime{graphics, files, cache}
    {
        sq::graphics::ContextConfig config;
        config.logical_width = pixel_width;
        config.logical_height = pixel_height;
        CHECK(graphics.create(config));
    }

    sq::graphics::Context graphics;
    sq::files::PosixFileSystem files;
    sq::assets::AssetManager cache;
    sq::app::Runtime runtime;

    void
    open(sq::App &app)
    {
        app.set_report({.write = collect, .context = nullptr});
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

/// Frames until `done`, or about `ms` milliseconds.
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

void
event_at(sq::App &app, float x, float y, sq::app::Event::Type type)
{
    sq::app::Event e;
    e.x = x * static_cast<float>(pixel_width) / logical_width;
    e.y = y * static_cast<float>(pixel_height) / logical_height;
    e.type = type;
    app.handle_event(e);
}

/// A finger down at (x, y), moved to (x2, y2), lifted.
void
swipe(sq::App &app, float x, float y, float x2, float y2)
{
    event_at(app, x, y, sq::app::Event::Type::PointerDown);
    event_at(app, (x + x2) * 0.5F, (y + y2) * 0.5F, sq::app::Event::Type::PointerMove);
    event_at(app, x2, y2, sq::app::Event::Type::PointerMove);
    event_at(app, x2, y2, sq::app::Event::Type::PointerUp);
}

void
tap_point(sq::App &app, float x, float y)
{
    swipe(app, x, y, x + 0.5F, y + 0.5F);
}

sq::gui::Button *
button_in(sq::gui::Widget &w, std::string_view text)
{
    for (std::size_t i = 0; i < w.child_count(); ++i)
    {
        auto *child = static_cast<sq::gui::Widget *>(w.child_at(i));
        if (auto *b = sq::gui::actor_cast<sq::gui::Button>(child))
        {
            if (b->text() == text)
            {
                return b;
            }
        }
        if (auto *found = button_in(*child, text))
        {
            return found;
        }
    }
    return nullptr;
}

/// Tap the button that says `text`, on a pane or the screen.
bool
tap(sq::App &app, std::string_view text)
{
    sq::gui::Ui *ui = sq::detail::StageProbe::ui(app.stage);
    if (ui == nullptr || ui->content() == nullptr)
    {
        return false;
    }
    sq::gui::Group &root = *ui->content()->parent();
    sq::gui::Button *b = nullptr;
    for (std::size_t i = root.child_count(); i > 0 && b == nullptr; --i)
    {
        b = button_in(*static_cast<sq::gui::Widget *>(root.child_at(i - 1)), text);
    }
    if (b == nullptr)
    {
        return false;
    }
    float x = b->width() * 0.5F;
    float y = b->height() * 0.5F;
    for (const sq::gui::Actor *a = b; a != nullptr; a = a->parent())
    {
        x += a->x();
        y += a->y();
    }
    tap_point(app, x, y);
    return true;
}

std::string
bytes_of(const std::filesystem::path &p)
{
    std::ifstream in(p, std::ios::binary);
    return {std::istreambuf_iterator<char>(in), {}};
}

std::int64_t
message_seq(sq::App &app)
{
    return app.telegraph().value(keys::message_seq).value_or(0);
}

std::string
message(sq::App &app)
{
    return std::string(app.telegraph().value(keys::message).value_or(""));
}

/// Wait for the model's next message line.
std::string
next_message(Platform &p, sq::App &app, std::int64_t after)
{
    pump(p, app, [&] { return message_seq(app) > after; });
    return message(app);
}

/// The view without what changes from one snapshot to the
/// next of the same world: its sequence, events and log.
View
steady(View v)
{
    v.sequence = 0;
    v.events.clear();
    v.log.clear();
    return v;
}

std::pair<std::int32_t, std::int32_t>
self_of(const View &v)
{
    for (const ViewEntity &e : v.entities)
    {
        if (e.relation == Relation::self)
        {
            return {v.corner.x + e.x, v.corner.y + e.y};
        }
    }
    return {0, 0};
}

std::pair<float, float>
centre(const sq::gui::Rectangle &r, float fx = 0.5F, float fy = 0.5F)
{
    return {r.x + r.width * fx, r.y + r.height * fy};
}

} // namespace

/// The dev log lines written on this thread (the play view's).
std::vector<std::string> dev_lines;

void
keep_dev_line(void *, sq::dev::LogLevel, std::string_view line) noexcept
{
    try
    {
        dev_lines.emplace_back(line);
    }
    catch (...)
    {
    }
}

[[nodiscard]] bool
dev_line_starting(std::string_view start)
{
    return std::ranges::any_of(dev_lines, [&](const std::string &l) { return l.starts_with(start); });
}

int
main()
{
    work_dir("player_test");
    sq::dev::set_log_listener(keep_dev_line, nullptr);
    // Shared storage: the test universe and campaign, packed.
    const auto shared = work / "shared";
    std::filesystem::create_directories(shared);
    const auto universe = pack_folder("test/data/universe.colony");
    const auto campaign = pack_folder("test/data/campaign.first-landing");
    std::filesystem::copy_file(universe, shared / "universe.colony.sq");
    std::filesystem::copy_file(campaign, shared / "campaign.first-landing.sq");
    const auto local = std::filesystem::absolute(work / "local");
    std::filesystem::create_directories(local);

    // The app's assets: a small dev tileset, as the debug
    // build bundles CDDA's, so play draws each cell through
    // the tileset's lookups (Jesse's phone log, 2026-12-27:
    // about 100 allocations a frame there, which a test
    // without a tileset never saw). Its one page is missing:
    // cells fall back to their glyphs.
    const auto assets = std::filesystem::absolute(work / "assets");
    std::filesystem::create_directories(assets / "dev" / "ultica");
    std::ofstream(assets / "dev" / "ultica" / "tileset.json")
        << R"({"id": "test", "cell": 32, "pages": ["missing.png"],
        "sprites": [{"id": "x", "for": ["terrain:none"], "image": [0, 0, 0, 32, 32]}],
        "looks_like": {"terrain:a long target that no record has": "terrain:none"},
        "glyphs": {"terrain:another long target that no record has": [".", "gray"]}})";
    Platform platform(assets.string(), local.string());
    sq::App app;
    const auto started = Steady::now();
    platform.open(app);
    pump(platform, app, [&] { return app.stage.top_name() == "title"; });
    const auto title_ms = std::chrono::duration_cast<std::chrono::milliseconds>(Steady::now() - started).count();
    CHECK(app.stage.top_name() == "title");

    // The look: Bunker until the player picks another.
    {
        const sq::graphics::Color have = app.stage.look().background;
        const sq::graphics::Color want
            = sq::gui::bunker_tokens().background;
        CHECK(have.red == want.red && have.green == want.green
              && have.blue == want.blue);
    }

    // Settings: squared's screen with the game's section.
    CHECK(tap(app, "Settings"));
    pump(platform, app, [&] { return app.stage.top_name() == "settings"; });
    CHECK(app.stage.top_name() == "settings");
    CHECK(!reported("no layout or added screen"));
    // The game adds its card; the others are squared's, as in every app.
    {
        const sq::Settings *settings = sq::Settings::current();
        CHECK(settings != nullptr && settings->sections().size() == 1
              && settings->sections()[0].id == "game");
    }
    {
        sq::app::Event back;
        back.type = sq::app::Event::Type::BackRequested;
        app.handle_event(back);
    }
    pump(platform, app, [&] { return app.stage.top_name() == "title"; });
    CHECK(app.stage.top_name() == "title");

    // Import from shared storage, export back: the same bytes.
    {
        auto seq = message_seq(app);
        static_cast<void>(app.telegraph().do_(
            keys::import_file,
            std::string_view((shared / "universe.colony.sq").string())));
        CHECK(next_message(platform, app, seq).starts_with("Imported universe"));
        seq = message_seq(app);
        static_cast<void>(app.telegraph().do_(
            keys::import_file,
            std::string_view((shared / "campaign.first-landing.sq").string())));
        CHECK(next_message(platform, app, seq).starts_with("Imported campaign"));
        CHECK(std::filesystem::exists(local / "cartridges" / "universe.colony.sq"));
        seq = message_seq(app);
        const std::string line = "campaign.first-landing\t" + (shared / "exported.sq").string();
        static_cast<void>(app.telegraph().do_(keys::export_file, std::string_view(line)));
        CHECK(next_message(platform, app, seq).starts_with("Exported"));
        CHECK(bytes_of(shared / "exported.sq") == bytes_of(shared / "campaign.first-landing.sq"));
        // Something that is not a cartridge is refused.
        {
            std::ofstream(shared / "junk.sq") << "not a cartridge";
        }
        seq = message_seq(app);
        static_cast<void>(app.telegraph().do_(
            keys::import_file,
            std::string_view((shared / "junk.sq").string())));
        CHECK(next_message(platform, app, seq).find("not a cartridge") != std::string::npos);
    }

    // New game: the screen lists the campaign; starting it
    // brings Play up in the test compound.
    CHECK(tap(app, "New game"));
    pump(platform, app, [&] { return app.stage.top_name() == "new_game"; });
    CHECK(app.stage.top_name() == "new_game");
    const auto new_at = Steady::now();
    static_cast<void>(app.telegraph().do_(keys::new_game, std::string_view("campaign.first-landing")));
    const bool came = pump(platform, app, [&] {
        return app.stage.top_name() == "play" && seen_play().view.width > 0
               && seen_play().info.has("keys");
    });
    CHECK(came);
    if (!came)
    {
        std::println(std::cerr, "playing {}", app.telegraph().value(keys::playing).value_or(false));
        std::println(std::cerr, "top {} message '{}' shown {} width {} keys {}",
                     app.stage.top_name(), message(app), seen_play().shown,
                     seen_play().view.width, seen_play().info.has("keys"));
        for (const auto &r : reports)
        {
            std::println(std::cerr, "report: {}", r);
        }
        return 1;
    }
    const auto new_ms = std::chrono::duration_cast<std::chrono::milliseconds>(Steady::now() - new_at).count();
    PlaySeen seen = seen_play();
    CHECK(seen.shown);
    // The clock (Jesse, 2026-12-24): a tap opens the calendar,
    // not the map; its Close goes back to play.
    {
        const auto r = seen.parts["compass"];
        tap_point(app, r.x + r.width * 0.5F, r.y + r.height * 0.5F);
        pump(platform, app, [&] { return seen_play().calendar_text.starts_with("Today: day 1"); });
        CHECK(seen_play().calendar_text.starts_with("Today: day 1"));
        CHECK(seen_play().calendar_text.find("[1]") != std::string::npos);
        // Back closes the pane, as every pane's Close does.
        sq::app::Event back;
        back.type = sq::app::Event::Type::BackRequested;
        app.handle_event(back);
        pump(platform, app, [&] { return seen_play().calendar_text.empty(); });
        CHECK(seen_play().calendar_text.empty());
        seen = seen_play();
    }
    // The wielded item's card and the armour card (Jesse,
    // 2026-12-24): the pipe in hand, the padded jacket worn; a
    // tap on the armour card opens every piece, a tap on a
    // piece its details.
    {
        pump(platform, app, [&] { return seen_play().hud_cards.size() >= 2; });
        const PlaySeen now = seen_play();
        CHECK(now.hud_cards.size() >= 2);
        CHECK(!now.hud_cards.empty() && now.hud_cards[0].starts_with("steel pipe\nHits for"));
        CHECK(!now.hud_cards.empty() && now.hud_cards.back().starts_with("Armour\npadded jacket"));
        if (!now.hud_card_rects.empty())
        {
            // The middle of what shows of it: the cards scroll when they
            // are taller than the room down to the keys.
            const auto r = now.hud_card_rects.back();
            const auto v = now.hud_cards_view;
            const float top = std::max(r.y, v.y);
            const float bottom = std::min(r.y + r.height, v.y + v.height);
            CHECK(bottom > top);
            tap_point(app, r.x + r.width * 0.5F, (top + bottom) * 0.5F);
        }
        pump(platform, app, [&] { return !seen_play().armour_texts.empty(); });
        CHECK(!seen_play().armour_texts.empty() && seen_play().armour_texts[0].find("Tap for details") != std::string::npos);
        sq::app::Event back;
        back.type = sq::app::Event::Type::BackRequested;
        app.handle_event(back);
        pump(platform, app, [&] { return seen_play().armour_texts.empty(); });
        CHECK(seen_play().armour_texts.empty());
    }
    // The character sheets (sheets.md): the drawer's six
    // tabs; the inventory tree with its numbers on each row's
    // second line; an item's card and its Move to list; the
    // Hands view and a loadout saved from it; the Body tab;
    // the Conditions page's pools as numbers.
    {
        sheet_screen("inventory");
        pump(platform, app, [&] { return seen_play().drawer == 1 && !seen_play().inventory_rows.empty(); });
        PlaySeen s = seen_play();
        CHECK((s.drawer_tabs == std::vector<std::string>{"Inventory", "Body", "Conditions", "Stats", "Skills", "Traits"}));
        CHECK(s.inventory_header.starts_with("Carrying "));
        std::println("player_test: inventory: {}", s.inventory_header);
        for (const std::string &r : s.inventory_rows)
        {
            std::println("player_test:   {}", r);
        }
        const auto has_row = [&](std::string_view part)
        {
            return std::ranges::any_of(seen_play().inventory_rows, [&](const std::string &r) { return r.find(part) != std::string::npos; });
        };
        CHECK(has_row("flashlight"));
        CHECK(has_row("tool belt"));
        // A hold on the flashlight: its card, its actions with
        // their costs, and Move to.
        CHECK(sheet_open_row("tactical flashlight"));
        pump(platform, app, [&] { return !seen_play().sheet_title.empty(); });
        s = seen_play();
        std::println("player_test: card {}: {}", s.sheet_title, s.sheet_buttons);
        CHECK(s.sheet_title.find("flashlight") != std::string::npos);
        CHECK(std::ranges::any_of(s.sheet_buttons, [](const std::string &b) { return b.find(" AP") != std::string::npos; }));
        CHECK(sheet_press("Move to"));
        pump(platform, app, [&] { return seen_play().sheet_title.starts_with("Move "); });
        s = seen_play();
        std::println("player_test: {}: {}", s.sheet_title, s.sheet_buttons);
        CHECK(s.sheet_title.starts_with("Move "));
        std::string spot;
        for (const std::string &b : s.sheet_buttons)
        {
            if (!b.starts_with("(off)") && b != "Close" && spot.empty())
            {
                spot = b;
            }
        }
        CHECK(!spot.empty() && sheet_press(spot));
        pump(platform, app, [&] { return seen_play().sheet_title.empty(); });
        CHECK(seen_play().sheet_title.empty());
        // The Hands view: the pipe in a hand; save it as a
        // loadout, named with a space in it.
        sheet_screen("hands");
        pump(platform, app, [&] { return seen_play().inventory_view == 2 && !seen_play().inventory_texts.empty(); });
        s = seen_play();
        std::println("player_test: hands: {}", s.inventory_texts);
        CHECK(std::ranges::any_of(s.inventory_texts, [](const std::string &t) { return t.find("steel pipe") != std::string::npos; }));
        CHECK(sheet_press("Save what I hold"));
        pump(platform, app, [&] { return seen_play().sheet_title.starts_with("Save what"); });
        CHECK(sheet_type("Night watch"));
        CHECK(sheet_press("Save"));
        pump(platform, app, [&] { return std::ranges::any_of(seen_play().inventory_texts, [](const std::string &t) { return t.starts_with("Night watch\n"); }); });
        CHECK(std::ranges::any_of(seen_play().inventory_texts, [](const std::string &t) { return t.starts_with("Night watch\n"); }));
        // The Body tab: a card a part, with its HP.
        sheet_screen("body");
        pump(platform, app, [&] { return !seen_play().body_cards.empty(); });
        s = seen_play();
        std::println("player_test: body: {}", s.body_cards);
        CHECK(!s.body_cards.empty() && s.body_cards[0].find("HP ") != std::string::npos);
        // Conditions: every pool as numbers.
        const auto found = s.drawer_pages.find("Conditions");
        CHECK(found != s.drawer_pages.end() && found->second.starts_with("HP "));
        std::println("player_test: conditions: {}", found != s.drawer_pages.end() ? found->second : std::string());
        CHECK(tap(app, "Close"));
        pump(platform, app, [&] { return seen_play().drawer == 0; });
        CHECK(seen_play().drawer == 0);
    }
    // The measurements' times reach the dev log on the play
    // view's thread (player-ui-on-squared.md, step 4).
    pump(platform, app, [&] { return dev_line_starting("time: new game in "); });
    CHECK(dev_line_starting("time: new game in "));
    CHECK(dev_line_starting("time: save in "));
    CHECK(std::filesystem::exists(local / "saves" / "save.campaign.first-landing.sq"));
    // The window covers the screen plus the margin.
    CHECK(seen.view.width >= static_cast<std::int32_t>(seen.width / seen.cell));
    // The HUD: every part on screen, the minimap between the
    // Settings and Action pane keys (hud.md, section 8).
    for (const auto &[name, r] : seen.parts)
    {
        CHECK(r.x >= seen.x - 0.5F && r.y >= seen.y - 0.5F
              && r.x + r.width <= seen.x + seen.width + 0.5F
              && r.y + r.height <= seen.y + seen.height + 0.5F);
    }
    CHECK(seen.parts["settings_key"].x < seen.parts["minimap"].x);
    CHECK(seen.parts["minimap"].x + seen.parts["minimap"].width <= seen.parts["action_key"].x);
    // The target banner under the clock, the log beside it at the top left.
    CHECK(seen.parts["banner"].y >= seen.parts["compass"].y + seen.parts["compass"].height);
    CHECK(seen.parts["log"].x + seen.parts["log"].width <= seen.parts["compass"].x);
    // squared's widgets (player-ui-on-squared.md): cells of
    // 48 at first (decision 59), the keys labelled from the
    // mode's bindings, the log's lines whole in a
    // SelectableText.
    CHECK(seen.cell == 48.0F);
    CHECK(seen.key_taps[3] == "Settings" && seen.key_taps[4] == "Actions");
    CHECK(!seen.key_taps[0].empty());
    const auto start_at = self_of(seen.view);
    CHECK(start_at == (std::pair<std::int32_t, std::int32_t>{2008, 1507}));

    // Acts from the pad: a press in a direction walks a step.
    {
        const auto pad = seen.parts["pad"];
        const std::array<std::pair<float, float>, 4> dirs{
            centre(pad, 0.9F, 0.5F), // east
            centre(pad, 0.9F, 0.5F),
            centre(pad, 0.5F, 0.9F),  // south
            centre(pad, 0.1F, 0.5F)}; // west
        for (const auto &[x, y] : dirs)
        {
            const auto seq = seen_play().view.sequence;
            event_at(app, x, y, sq::app::Event::Type::PointerDown);
            event_at(app, x, y, sq::app::Event::Type::PointerUp);
            pump(platform, app, [&] { return seen_play().view.sequence != seq; });
        }
        // A pad as well as a button: press east, slide to
        // north without lifting: a step each way.
        {
            const auto before = self_of(seen_play().view);
            const auto [ex, ey] = centre(pad, 0.9F, 0.5F);
            const auto [nx, ny] = centre(pad, 0.5F, 0.1F);
            auto seq = seen_play().view.sequence;
            event_at(app, ex, ey, sq::app::Event::Type::PointerDown);
            pump(platform, app, [&] { return seen_play().view.sequence != seq; });
            const auto east = self_of(seen_play().view);
            seq = seen_play().view.sequence;
            event_at(app, nx, ny, sq::app::Event::Type::PointerMove);
            pump(platform, app, [&] { return seen_play().view.sequence != seq; });
            event_at(app, nx, ny, sq::app::Event::Type::PointerUp);
            const auto north = self_of(seen_play().view);
            CHECK(east.first == before.first + 1);
            CHECK(north.second < east.second);
        }
        const auto now_at = self_of(seen_play().view);
        CHECK(now_at != start_at);
        // A tap at the centre waits a turn: time passes.
        const auto turn = seen_play().view.turn;
        const auto [cx, cy] = centre(pad);
        tap_point(app, cx, cy);
        pump(platform, app, [&] { return seen_play().view.turn != turn; });
        CHECK(seen_play().view.turn > turn);
        CHECK(self_of(seen_play().view) == now_at);
    }

    // A swipe on the Action pane key: the next mode, whose
    // bindings the keys then show (hud.md, section 7).
    {
        const auto r = seen_play().parts["action_key"];
        const auto seq = message_seq(app);
        const auto [x, y] = centre(r);
        swipe(app, x, y, x, y - r.height * 0.45F);
        CHECK(next_message(platform, app, seq).starts_with("Mode:"));
        auto mode = [&]
        {
            const PlaySeen now = seen_play();
            const auto &m = now.info.rows("mode");
            return m.empty() || m[0].empty() ? std::string() : m[0][0];
        };
        pump(platform, app, [&] { return mode().ends_with("fight"); });
        CHECK(mode().ends_with("fight"));
        const auto seq2 = message_seq(app);
        swipe(app, x, y, x, y + r.height * 0.45F);
        next_message(platform, app, seq2);
        pump(platform, app, [&] { return mode().ends_with("explore"); });
        CHECK(mode().ends_with("explore"));
    }

    // The log shows its newest line whole (never cut with
    // "..."), selectable.
    {
        const PlaySeen now = seen_play();
        const auto &rows = now.info.rows("log");
        if (!rows.empty() && !rows.back().empty())
        {
            CHECK(now.log_text.ends_with(rows.back()[0]));
        }
    }

    // Tap a cell: it is inspected, and nothing moves; tap it
    // again: the player character walks there.
    {
        const View v = seen_play().view;
        const auto [px, py] = self_of(v);
        // A floor cell beside the player, east or west.
        const std::int32_t wx = px - v.corner.x;
        const std::int32_t wy = py - v.corner.y;
        const std::int32_t to = v.cell(wx + 1, wy).terrain == v.cell(wx, wy).terrain ? wx + 1 : wx - 1;
        const auto [cx, cy] = seen_play().cell_at(to, wy);
        const float c = seen_play().cell;
        CHECK(!seen_play().info.has("inspect"));
        tap_point(app, cx + c * 0.5F, cy + c * 0.5F);
        pump(platform, app, [&] { return seen_play().info.has("inspect"); });
        CHECK(seen_play().info.has("inspect"));
        // The cell, then a line or more: what is there.
        CHECK(seen_play().info.rows("inspect").size() >= 2);
        // Shown as squared Cards, a thing each (decision 62).
        pump(platform, app, [&] { return !seen_play().inspect_cards.empty(); });
        CHECK(seen_play().inspect_cards.size() + 1 == seen_play().info.rows("inspect").size());
        // It opens under the status and over the cards, wherever play.json
        // puts them.
        {
            const auto now = seen_play();
            const auto pane = now.parts.at("pane");
            const auto status = now.parts.at("status");
            CHECK(pane.y >= status.y + status.height);
            CHECK(!now.hud_cards_shown);
        }
        // A thing the map draws (the cell's terrain at
        // least) has its picture, its tile or glyph, on its
        // card.
        CHECK(seen_play().inspect_pictures > 0);
        CHECK(self_of(seen_play().view) == std::make_pair(px, py));
        const auto [cx2, cy2] = seen_play().cell_at(to, wy);
        tap_point(app, cx2 + c * 0.5F, cy2 + c * 0.5F);
        pump(platform, app, [&] {
            return self_of(seen_play().view) == std::make_pair(v.corner.x + to, py);
        });
        CHECK(self_of(seen_play().view) == std::make_pair(v.corner.x + to, py));
        CHECK(!seen_play().info.has("inspect"));
    }

    // The model never waits on the UI: with no frames drawn,
    // its acts end their turns and it publishes on.
    {
        const auto turn = seen_play().view.turn;
        for (int i = 0; i < 6; ++i)
        {
            static_cast<void>(app.telegraph().do_(keys::pad, std::int64_t{-1}));
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(400));
        pump(platform, app, [&] { return seen_play().view.turn >= turn + 6; });
        CHECK(seen_play().view.turn >= turn + 6);
    }

    // The log panel opens the social drawer, squared's
    // tabbed pane: its tabs and Close along the bottom
    // (decision 61); Close closes it.
    {
        const auto [x, y] = centre(seen_play().parts["log"]);
        tap_point(app, x, y);
        pump(platform, app, [&] { return seen_play().drawer == 2; });
        CHECK(seen_play().drawer == 2);
        const auto s = seen_play();
        CHECK((s.drawer_tabs == std::vector<std::string>{"Log", "Map", "Quests"}));
        CHECK(s.drawer_tab.y > s.y + s.height * 0.75F);
        CHECK(s.drawer_close.y > s.y + s.height * 0.75F
              && s.drawer_close.x > s.drawer_tab.x);
        CHECK(tap(app, "Close"));
        pump(platform, app, [&] { return seen_play().drawer == 0; });
        CHECK(seen_play().drawer == 0);
    }
    // A tap on the Action pane key: the actions drawer, each
    // binding a button.
    {
        const auto [x, y] = centre(seen_play().parts["action_key"]);
        tap_point(app, x, y);
        pump(platform, app, [&] { return seen_play().drawer == 3; });
        CHECK(seen_play().drawer == 3);
        CHECK((seen_play().drawer_tabs == std::vector<std::string>{"Actions"}));
        CHECK(tap(app, "Close"));
        pump(platform, app, [&] { return seen_play().drawer == 0; });
        CHECK(seen_play().drawer == 0);
    }

    // The console on squared's tui (decision 63): its lines in
    // a tui Screen shown by a CellView; a command typed and
    // run prints its answer there; Close goes back to play.
    {
        static sq::console::Console console;
        connect_console(console);
        console.print("console up");
        static_cast<void>(app.stage.push<ConsoleScreen>());
        pump(platform, app, [&] { return console_text().find("console up") != std::string::npos; });
        CHECK(console_text().find("console up") != std::string::npos);
        CHECK(console_columns() > 10);
        sq::gui::Ui *ui = sq::detail::StageProbe::ui(app.stage);
        sq::gui::TextField *field = nullptr;
        const std::function<void(sq::gui::Widget &)> find = [&](sq::gui::Widget &w)
        {
            if (auto *f = sq::gui::actor_cast<sq::gui::TextField>(&w))
            {
                field = f;
            }
            for (std::size_t i = 0; i < w.child_count(); ++i)
            {
                find(*static_cast<sq::gui::Widget *>(w.child_at(i)));
            }
        };
        find(*ui->content());
        CHECK(field != nullptr);
        if (field != nullptr)
        {
            field->set_text("help");
            CHECK(tap(app, "Run"));
            pump(platform, app, [&] { return console_text().find("> help") != std::string::npos; });
            CHECK(console_text().find("> help") != std::string::npos);
        }
        // `commands` (sqIDE asks it on connect,
        // editor-link.md section 4) answers here, the whole
        // list: it once went to the model, whose answer was
        // too large to come back, and printed nothing
        // (Jesse, Dec 30).
        {
            console.run("commands");
            std::string all;
            for (const sq::console::Line line :
                 console.lines())
            {
                all += line.text;
                all += '\n';
            }
            CHECK(
                all.find("{\"command\": [")
                != std::string::npos);
            CHECK(
                all.find("\"console\": \"time\"")
                != std::string::npos);
        }
        // Scrolling (Jesse, 2026-12-24: "I cant scroll on the
        // console"): 200 more lines push "console up" off the
        // top; a finger dragged down the lines brings older
        // ones back, and the foot row says there are newer.
        for (int i = 0; i < 200; ++i)
        {
            console.print(std::format("line {}", i));
        }
        pump(platform, app, [&] { return console_text().find("line 199") != std::string::npos; });
        CHECK(console_text().find("console up") == std::string::npos);
        {
            const float mid_x = logical_width * 0.5F;
            for (int d = 0; d < 6 && console_text().find("newer rows below") == std::string::npos; ++d)
            {
                swipe(app, mid_x, logical_height * 0.15F, mid_x, logical_height * 0.7F);
                platform.frame(app);
            }
            CHECK(console_text().find("newer rows below") != std::string::npos);
            CHECK(console_text().find("line 199") == std::string::npos);
            // Far enough back, the first lines show again.
            for (int d = 0; d < 60 && console_text().find("console up") == std::string::npos; ++d)
            {
                swipe(app, mid_x, logical_height * 0.15F, mid_x, logical_height * 0.7F);
                platform.frame(app);
            }
            CHECK(console_text().find("console up") != std::string::npos);
        }
        // The screen's Close (the drawer's, hidden under Play,
        // has the same text).
        sq::gui::Button *close = button_in(*ui->content(), "Close");
        CHECK(close != nullptr);
        if (close != nullptr)
        {
            float cx = close->width() * 0.5F;
            float cy = close->height() * 0.5F;
            for (const sq::gui::Actor *a = close; a != nullptr; a = a->parent())
            {
                cx += a->x();
                cy += a->y();
            }
            tap_point(app, cx, cy);
        }
        pump(platform, app, [&] { return app.stage.top_name() == "play"; });
        CHECK(app.stage.top_name() == "play");
    }

    // Back on Play opens the pause menu, never leaves the
    // game; Save there, then Quit to title.
    View saved;
    {
        sq::app::Event back;
        back.type = sq::app::Event::Type::BackRequested;
        app.handle_event(back);
        pump(platform, app, [&] { return app.stage.top_name() == "play" && app.stage.panes() == 1; });
        CHECK(app.stage.top_name() == "play");
        CHECK(app.stage.pane_name() == "pause");
        const auto seq = message_seq(app);
        CHECK(tap(app, "Save"));
        CHECK(next_message(platform, app, seq) == "Saved");
        pump(platform, app, [] { return false; }, 100);
        saved = steady(seen_play().view);
        CHECK(tap(app, "Quit to title"));
        pump(platform, app, [&] { return app.stage.top_name() == "title"; });
        CHECK(app.stage.top_name() == "title");
        CHECK(!app.telegraph().value(keys::playing).value_or(true));
    }

    // Continue: the same world, clock and things.
    {
        const auto at = Steady::now();
        static_cast<void>(app.telegraph().do_(keys::continue_game));
        CHECK(pump(platform, app, [&] {
            return app.stage.top_name() == "play" && seen_play().view.width > 0;
        }));
        const auto load_ms = std::chrono::duration_cast<std::chrono::milliseconds>(Steady::now() - at).count();
        pump(platform, app, [] { return false; }, 100);
        const View back = steady(seen_play().view);
        CHECK(back.turn == saved.turn);
        CHECK(back.corner == saved.corner);
        CHECK(back.entities == saved.entities);
        CHECK(back.items == saved.items);
        CHECK(back.cells == saved.cells);
        CHECK(back.hud == saved.hud);
        std::println("player_test: title in {} ms, a new game in {} ms, Continue in {} ms",
                     title_ms,
                     new_ms,
                     load_ms);
    }

    // The Settings key in play: Settings with Quit to title
    // first (Jesse's play, 2026-12-24), which goes to the
    // title; Continue comes back.
    {
        const auto r = seen_play().parts["settings_key"];
        tap_point(app, r.x + r.width * 0.5F, r.y + r.height * 0.5F);
        pump(platform, app, [&] { return app.stage.top_name() == "settings"; });
        CHECK(app.stage.top_name() == "settings");
        CHECK(pump(platform, app, [&] { return tap(app, "Quit to title"); }));
        pump(platform, app, [&] { return app.stage.top_name() == "title"; });
        CHECK(app.stage.top_name() == "title");
        static_cast<void>(app.telegraph().do_(keys::continue_game));
        CHECK(pump(platform, app, [&] {
            return app.stage.top_name() == "play" && seen_play().view.width > 0;
        }));
    }

    // Leaving the screen saves; coming back, no turn passed.
    {
        const auto turn = seen_play().view.turn;
        std::filesystem::remove(local / "saves" / "save.campaign.first-landing.turn");
        app.background();
        pump(platform, app, [&] {
            return std::filesystem::exists(local / "saves" / "save.campaign.first-landing.turn");
        });
        CHECK(std::filesystem::exists(local / "saves" / "save.campaign.first-landing.turn"));
        app.foreground();
        pump(platform, app, [] { return false; }, 200);
        CHECK(seen_play().view.turn == turn);
    }

    // The crash log exports to the folder picked.
    {
        std::filesystem::create_directories(local / "crash");
        {
            std::ofstream(local / "crash" / "crash.txt") << "CRASH SIGSEGV (11)\n";
        }
        const auto to = shared / "logs";
        std::filesystem::create_directories(to);
        const auto seq = message_seq(app);
        static_cast<void>(app.telegraph().do_(keys::export_crash, std::string_view(to.string())));
        CHECK(next_message(platform, app, seq).starts_with("Exported 1 crash log"));
        CHECK(bytes_of(to / "sqgame-crash.txt") == "CRASH SIGSEGV (11)\n");
    }

    // The console's commands reach the model (the debug
    // build; the tests build it).
    {
        const auto seq = app.telegraph().value(keys::console_seq).value_or(0);
        static_cast<void>(app.telegraph().do_(keys::command, std::string_view("stats")));
        pump(platform, app, [&] { return app.telegraph().value(keys::console_seq).value_or(0) > seq; });
        CHECK(app.telegraph().value(keys::console_seq).value_or(0) > seq);
        CHECK(!std::string(app.telegraph().value(keys::console).value_or("")).empty());
    }

    // The hound comes; inspected while it bites, and
    // fought back with taps on it (Jesse's crash, Dec 24):
    // the look pane's cards are made again each turn and
    // nothing points at the old ones.
    {
        const auto hostile = [](const View &v) -> std::optional<std::pair<std::int32_t, std::int32_t>>
        {
            for (const ViewEntity &e : v.entities)
            {
                if (e.relation == Relation::hostile)
                {
                    return std::make_pair(e.x, e.y);
                }
            }
            return std::nullopt;
        };
        const auto beside = [&](const View &v)
        {
            const auto h = hostile(v);
            const auto [sx, sy] = self_of(v);
            return h && std::abs(v.corner.x + h->first - sx) <= 1
                   && std::abs(v.corner.y + h->second - sy) <= 1;
        };
        // One brought beside the player (the console's spawn),
        // then a turn for it to be seen.
        // God mode (the console's) keeps the player character
        // alive for the fight and the soak after it; the
        // hound's blows still land and are logged.
        static_cast<void>(app.telegraph().do_(keys::command, std::string_view("god")));
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        for (int f = 0; f < 5; ++f)
        {
            platform.frame(app);
        }
        static_cast<void>(app.telegraph().do_(keys::command, std::string_view("spawn universe.colony:hound")));
        {
            const auto turn = seen_play().view.turn;
            static_cast<void>(app.telegraph().do_(keys::pad, std::int64_t{-1}));
            pump(platform, app, [&] { return seen_play().view.turn > turn && beside(seen_play().view); });
        }
        CHECK(beside(seen_play().view));
        // The attack window (Jesse, 2026-12-24): Attack opens
        // it over the interact key with the target square on
        // the hound; the pad moves the square, not the player
        // character; a tap on an attack throws it at once;
        // Move goes back to the move pad.
        {
            // Explore mode (back from fight above): key 1's
            // north swipe is Attack.
            static_cast<void>(app.telegraph().do_(keys::key, std::int64_t{0}));
            pump(platform, app, [&] { return !seen_play().attack_texts.empty(); });
            const auto texts = seen_play().attack_texts;
            // The pipe held earlier first, then the body's.
            CHECK(!texts.empty() && texts[0].starts_with("Steel pipe"));
            CHECK(std::ranges::any_of(texts, [](const std::string &t) { return t.starts_with("Fist  30 AP"); }));
            CHECK(std::ranges::any_of(texts, [](const std::string &t) { return t.starts_with("Kick  45 AP"); }));
            CHECK(std::ranges::any_of(texts, [](const std::string &t) { return t.starts_with("Power fist"); }));
            CHECK(seen_play().info.has("aim"));
            // It lies over key 1, which is play.json's node under it.
            CHECK(seen_play().attack_over_key1);
            const auto aim_at = seen_play().info.rows("aim");
            const auto where = self_of(seen_play().view);
            static_cast<void>(app.telegraph().do_(keys::pad, std::int64_t{4}));
            pump(platform, app, [&] { return seen_play().info.rows("aim") != aim_at; });
            CHECK(seen_play().info.rows("aim") != aim_at);
            CHECK(self_of(seen_play().view) == where);
            static_cast<void>(app.telegraph().do_(keys::pad, std::int64_t{0}));
            pump(platform, app, [&] { return seen_play().info.rows("aim") == aim_at; });
            CHECK(seen_play().info.rows("aim") == aim_at);
            const auto log_before = seen_play().info.rows("log").size();
            const auto turn = seen_play().view.turn;
            static_cast<void>(app.telegraph().do_(keys::attack_pick, std::int64_t{0}));
            pump(platform, app, [&] {
                return seen_play().info.rows("log").size() != log_before || seen_play().view.turn != turn;
            });
            CHECK(seen_play().info.rows("log").size() != log_before || seen_play().view.turn != turn);
            CHECK(!seen_play().attack_texts.empty()); // the window stays
            // The log at the top left follows: its newest line is
            // the attack's (Jesse's play, 2026-12-24: the messages
            // stopped).
            {
                const auto newest = [] {
                    const PlaySeen now = seen_play();
                    const auto &rows = now.info.rows("log");
                    return !rows.empty() && !rows.back().empty() && now.log_text.ends_with(rows.back()[0]);
                };
                pump(platform, app, newest);
                CHECK(newest());
            }
            // The stances are lines too; arranging hides one and
            // moves another, kept with the game.
            CHECK(std::ranges::any_of(seen_play().attack_texts,
                                      [](const std::string &t) { return t.starts_with("Stance: dodge"); }));
            static_cast<void>(app.telegraph().do_(keys::attack_arrange, std::string_view("hide\tKick")));
            pump(platform, app, [&] {
                return std::ranges::none_of(seen_play().attack_texts, [](const std::string &t) { return t.starts_with("Kick"); });
            });
            CHECK(std::ranges::none_of(seen_play().attack_texts, [](const std::string &t) { return t.starts_with("Kick"); }));
            static_cast<void>(app.telegraph().do_(keys::attack_arrange, std::string_view("up\tFist")));
            pump(platform, app, [&] { return !seen_play().attack_texts.empty() && seen_play().attack_texts[0].starts_with("Fist"); });
            CHECK(!seen_play().attack_texts.empty() && seen_play().attack_texts[0].starts_with("Fist"));
            static_cast<void>(app.telegraph().do_(keys::attack_arrange, std::string_view("show\tKick")));
            pump(platform, app, [&] {
                return std::ranges::any_of(seen_play().attack_texts, [](const std::string &t) { return t.starts_with("Kick"); });
            });
            CHECK(std::ranges::any_of(seen_play().attack_texts, [](const std::string &t) { return t.starts_with("Kick"); }));
            static_cast<void>(app.telegraph().do_(keys::aim_off));
            pump(platform, app, [&] { return seen_play().attack_texts.empty(); });
            CHECK(seen_play().attack_texts.empty());
            CHECK(!seen_play().info.has("aim"));
        }
        // Inspect the same way: key 2's north swipe; the pad
        // moves the looked-at cell and the look pane follows.
        {
            static_cast<void>(app.telegraph().do_(keys::key, std::int64_t{1 * 16 + 0}));
            pump(platform, app, [&] { return seen_play().info.has("aim") && seen_play().info.has("inspect"); });
            CHECK(seen_play().info.has("aim") && seen_play().info.rows("aim")[0].size() > 3
                  && seen_play().info.rows("aim")[0][3] == "inspect");
            const auto first = seen_play().info.rows("inspect");
            const auto where = self_of(seen_play().view);
            static_cast<void>(app.telegraph().do_(keys::pad, std::int64_t{2}));
            pump(platform, app, [&] { return seen_play().info.rows("inspect") != first; });
            CHECK(seen_play().info.rows("inspect") != first);
            CHECK(self_of(seen_play().view) == where);
            static_cast<void>(app.telegraph().do_(keys::aim_off));
            static_cast<void>(app.telegraph().do_(keys::cancel));
            pump(platform, app, [&] { return !seen_play().info.has("aim") && !seen_play().info.has("inspect"); });
            CHECK(!seen_play().info.has("aim"));
        }
        // The look pane's cards carry action buttons (Jesse,
        // 2026-12-24): the hound's card has Attack and Inspect
        // features; Attack opens the attack window on it.
        {
            const auto h = *hostile(seen_play().view);
            const auto [hx, hy] = seen_play().cell_at(h.first, h.second);
            const float c = seen_play().cell;
            tap_point(app, hx + c * 0.5F, hy + c * 0.5F);
            pump(platform, app, [&] { return !seen_play().inspect_actions.empty(); });
            const auto acts = seen_play().inspect_actions;
            std::size_t row = acts.size();
            for (std::size_t i = 0; i < acts.size(); ++i)
            {
                if (!acts[i].empty() && acts[i][0] == "Attack")
                {
                    row = i;
                }
            }
            CHECK(row < acts.size());
            CHECK(row < acts.size() && acts[row].size() >= 2 && acts[row][1] == "Inspect features");
            // Every card's buttons on the terrain too: its last
            // is Inspect features.
            CHECK(!acts.empty() && !acts.back().empty() && acts.back().back() == "Inspect features");
            if (row < acts.size())
            {
                static_cast<void>(app.telegraph().do_(keys::inspect_do, static_cast<std::int64_t>(row) * 16));
                pump(platform, app, [&] { return !seen_play().attack_texts.empty(); });
                CHECK(!seen_play().attack_texts.empty());
                static_cast<void>(app.telegraph().do_(keys::aim_off));
                static_cast<void>(app.telegraph().do_(keys::cancel));
                pump(platform, app, [&] { return seen_play().attack_texts.empty() && !seen_play().info.has("inspect"); });
            }
        }
        // Peek (key 2's east swipe, Look): the window asks for
        // a way; a press on the pad peeks there, the player
        // character staying put.
        {
            static_cast<void>(app.telegraph().do_(keys::key, std::int64_t{1 * 16 + 2}));
            pump(platform, app, [&] { return seen_play().info.has("aim"); });
            CHECK(seen_play().info.has("aim") && seen_play().info.rows("aim")[0].size() > 3
                  && seen_play().info.rows("aim")[0][3] == "peek");
            const auto where = self_of(seen_play().view);
            static_cast<void>(app.telegraph().do_(keys::pad, std::int64_t{6}));
            for (int f = 0; f < 10; ++f)
            {
                platform.frame(app);
            }
            CHECK(self_of(seen_play().view) == where);
            static_cast<void>(app.telegraph().do_(keys::aim_off));
            pump(platform, app, [&] { return !seen_play().info.has("aim"); });
            CHECK(!seen_play().info.has("aim"));
        }
        int looked = 0;
        for (int round = 0; round < 12 && hostile(seen_play().view); ++round)
        {
            const auto h = *hostile(seen_play().view);
            const auto [hx, hy] = seen_play().cell_at(h.first, h.second);
            const float c = seen_play().cell;
            tap_point(app, hx + c * 0.5F, hy + c * 0.5F);
            if (pump(platform, app, [&] { return !seen_play().inspect_cards.empty(); }, 1000))
            {
                ++looked;
            }
            for (int f = 0; f < 4; ++f)
            {
                platform.frame(app);
            }
            const auto turn = seen_play().view.turn;
            tap_point(app, hx + c * 0.5F, hy + c * 0.5F);
            pump(platform, app, [&] { return seen_play().view.turn > turn; }, 1000);
            for (int f = 0; f < 4; ++f)
            {
                platform.frame(app);
            }
        }
        CHECK(looked > 0);
    }

    // Frames allocate nothing while play stands still, and
    // little while turns pass: the info is parsed into the
    // storage of the last (squared's counter, per thread).
    {
        // This test's keeper of log lines allocates each one it
        // keeps: put away while frames are counted.
        sq::dev::set_log_listener(nullptr, nullptr);
        const auto count = [&](auto &&step, int n)
        {
            std::uint64_t total = 0;
            for (int i = 0; i < n; ++i)
            {
                sq::dev::frame_begin();
                step();
                total += sq::dev::frame_end().count;
            }
            return total;
        };
        // The game's thread can answer some frames later. Settled:
        // a command sent now is answered, so every step before it
        // was, and then 20 quiet frames.
        const auto settle = [&]
        {
            const auto seq = app.telegraph().value(keys::console_seq).value_or(0);
            static_cast<void>(app.telegraph().do_(keys::command, std::string_view("stats")));
            CHECK(pump(platform, app, [&] { return app.telegraph().value(keys::console_seq).value_or(0) > seq; },
                       10000));
            for (int quiet = 0, i = 0; quiet < 20 && i < 1000; ++i)
            {
                quiet = count([&] { platform.frame(app); }, 1) == 0 ? quiet + 1 : 0;
                std::this_thread::sleep_for(std::chrono::milliseconds(2));
            }
        };
        for (int i = 0; i < 30; ++i)
        {
            platform.frame(app);
        }
        const auto idle = count([&] { platform.frame(app); }, 60);
        const auto turns = count([&] {
            static_cast<void>(app.telegraph().do_(keys::pad, std::int64_t{-1}));
            platform.frame(app);
        }, 60);
        settle();  // the last turns' views: counted as theirs, not the walk's
        // Walking east and west, a step each ten frames, the
        // beings sliding between (Jesse's phone log, 2026-12-25:
        // a turn's view was read into new memory, about 20 KB,
        // and the cards, the log and the layouts measured anew).
        const auto walking = count([&, i = 0]() mutable {
            if (i % 10 == 0)
            {
                static_cast<void>(app.telegraph().do_(keys::pad, std::int64_t{(i / 10) % 2 == 0 ? 2 : 6}));
            }
            ++i;
            platform.frame(app);
        }, 120);
        std::printf("player_test: %llu allocations in 60 idle frames, %llu in 60 with turns, %llu in 120 walking\n",
                    static_cast<unsigned long long>(idle), static_cast<unsigned long long>(turns),
                    static_cast<unsigned long long>(walking));
        // Drawn whole each frame, as while the in-app console is
        // open (Jesse's log, 2026-12-26): nothing either.
        // The walk's last step settles first: its view is a
        // turn's cost, counted above.
        settle();
        const auto whole = count([&] { app.redraw_all(); platform.frame(app); }, 120);
        CHECK(whole == 0);
        CHECK(idle == 0);
        // A turn's view, info, log and HUD reuse what the last
        // held; what is left is the info's log growing to its 40
        // lines (once) and a new date's glyphs.
        CHECK(turns < 60);
        CHECK(walking < 12);
        sq::dev::set_log_listener(keep_dev_line, nullptr);
    }

    // Soak (the console's god mode on, from the hound fight):
    // a pack of hounds, and a thumb that does anything:
    // pad steps and waits, key taps and swipes, taps on cells
    // (inspect, then walk or attack), drawers opened.
    {
        std::uint32_t seed = 12345;
        const auto next = [&seed](std::uint32_t n)
        {
            seed = seed * 1664525U + 1013904223U;
            return (seed >> 8) % n;
        };
        for (const std::string_view c : {"heal", "spawn universe.colony:hound 8"})
        {
            static_cast<void>(app.telegraph().do_(keys::command, c));
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            for (int f = 0; f < 5; ++f)
            {
                platform.frame(app);
            }
        }
        const auto start_turn = seen_play().view.turn;
        int inspected = 0;
        int away = 0;
        for (int i = 0; i < 600; ++i)
        {
            switch (next(6))
            {
            case 0:
            case 1:
                static_cast<void>(app.telegraph().do_(
                    keys::pad, static_cast<std::int64_t>(next(11)) - 1));
                break;
            case 2:
                static_cast<void>(app.telegraph().do_(
                    keys::key, static_cast<std::int64_t>(next(5) * 16 + next(16))));
                break;
            case 3:
            case 4:
            {
                const View v = seen_play().view;
                if (v.width > 0 && v.height > 0)
                {
                    const auto [x, y] = seen_play().cell_at(
                        static_cast<std::int32_t>(next(static_cast<std::uint32_t>(v.width))),
                        static_cast<std::int32_t>(next(static_cast<std::uint32_t>(v.height))));
                    const float c = seen_play().cell;
                    tap_point(app, x + c * 0.5F, y + c * 0.5F);
                }
                break;
            }
            default:
            {
                const char *parts[] = {"log", "action_key", "minimap", "settings_key"};
                const auto r = seen_play().parts[parts[next(4)]];
                if (r.width > 0.0F && seen_play().shown)
                {
                    const auto [x, y] = centre(r);
                    tap_point(app, x, y);
                }
                break;
            }
            }
            for (int f = 0; f < 3; ++f)
            {
                platform.frame(app);
            }
            inspected += seen_play().inspect_cards.empty() ? 0 : 1;
            if (seen_play().drawer != 0 && next(3) == 0)
            {
                const auto r = seen_play().drawer_close;
                const auto [x, y] = centre(r);
                tap_point(app, x, y);
                platform.frame(app);
            }
            if (!seen_play().shown)
            {
                ++away;
                // A drawer or another screen: Back to play.
                sq::app::Event back;
                back.type = sq::app::Event::Type::BackRequested;
                app.handle_event(back);
                platform.frame(app);
            }
        }
        std::printf("player_test: soak: turns %lld to %lld, %d rounds with the look pane, %d off play\n",
                    static_cast<long long>(start_turn), static_cast<long long>(seen_play().view.turn),
                    inspected, away);
        CHECK(seen_play().view.turn > start_turn);
        CHECK(inspected > 0);
        // The last touches may open a screen (a key's swipe,
        // the Console) once the game's thread has them: a
        // command sent now is answered after them. Once left
        // covering play, the fight below waited 500 ms a turn
        // on a map that was not shown.
        {
            const auto seq = app.telegraph().value(keys::console_seq).value_or(0);
            static_cast<void>(app.telegraph().do_(keys::command, std::string_view("stats")));
            CHECK(pump(platform, app, [&] { return app.telegraph().value(keys::console_seq).value_or(0) > seq; },
                       20000));
        }
        for (int i = 0; i < 10 && !seen_play().shown; ++i)
        {
            sq::app::Event back;
            back.type = sq::app::Event::Type::BackRequested;
            app.handle_event(back);
            pump(platform, app, [] { return seen_play().shown; }, 500);
        }
        CHECK(seen_play().shown);
        // A long fight's log, past the 40 lines the info
        // carries: the top left still shows its newest line.
        {
            const auto newest = [] {
                const PlaySeen now = seen_play();
                const auto &rows = now.info.rows("log");
                std::printf("player_test: log rows %zu, newest \"%s\", shown \"%s\"\n", rows.size(),
                            rows.empty() || rows.back().empty() ? "" : rows.back()[0].c_str(), now.log_text.c_str());
                return !rows.empty() && !rows.back().empty() && now.log_text.ends_with(rows.back()[0]);
            };
            for (int f = 0; f < 4; ++f)
            {
                platform.frame(app);
            }
            CHECK(newest());
        }
        // A turn's time each 50 acts, the frames' each 600.
        CHECK(dev_line_starting("time: 50 acts: mean "));
        CHECK(dev_line_starting("time: 600 frames: mean "));
        for (const auto &l : dev_lines)
        {
            if (l.starts_with("time: "))
            {
                std::printf("player_test: %s\n", l.c_str());
            }
        }
    }

    // Death (death.md, section 2): god mode off, a pack bites
    // until the player character dies. The death pane shows
    // the life, the stats and the world; Export stats writes
    // them to the folder picked; Title goes back to the title,
    // the save kept.
    {
        for (const std::string_view c : {"god", "spawn universe.colony:hound 6"})
        {
            static_cast<void>(app.telegraph().do_(keys::command, c));
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            for (int f = 0; f < 5; ++f)
            {
                platform.frame(app);
            }
        }
        int stood = 0;  // turns that did not pass
        for (int i = 0; i < 3000 && stood < 20 && seen_play().death_text.empty(); ++i)
        {
            const auto turn = seen_play().view.turn;
            static_cast<void>(app.telegraph().do_(keys::pad, std::int64_t{-1}));
            stood += pump(platform, app, [&] { return seen_play().view.turn > turn || !seen_play().death_text.empty(); }, 500)
                         ? 0
                         : 1;
        }
        CHECK(stood < 20);
        const std::string record = seen_play().death_text;
        std::printf("player_test: the death pane reads:\n%s", record.c_str());
        CHECK(record.starts_with("You died on day "));
        CHECK(record.find("Kills: ") != std::string::npos);
        CHECK(record.find("Damage taken: ") != std::string::npos);
        CHECK(record.find("The world: ") != std::string::npos);
        const auto to = shared / "stats";
        std::filesystem::create_directories(to);
        // Waits queued before the death are answered first
        // ("You are dead"): the export's own line comes after.
        static_cast<void>(app.telegraph().do_(keys::export_life, std::string_view(to.string())));
        pump(platform, app, [&] { return message(app).starts_with("Exported sqgame-"); }, 20000);
        CHECK(message(app).starts_with("Exported sqgame-"));
        std::string exported;
        for (const auto &e : std::filesystem::directory_iterator(to))
        {
            exported = bytes_of(e.path());
        }
        CHECK(exported.starts_with("You died on day "));
        CHECK(exported.find("The last of the log:") != std::string::npos);
        CHECK(tap(app, "Title"));
        pump(platform, app, [&] { return app.stage.top_name() == "title"; });
        CHECK(app.stage.top_name() == "title");
        CHECK(seen_play().death_text.empty());
    }

    // Quit to title, then quit.
    static_cast<void>(app.telegraph().do_(keys::to_title));
    pump(platform, app, [&] { return app.stage.top_name() == "title"; });
    CHECK(tap(app, "Quit"));
    pump(platform, app, [&] { return app.quit_requested(); });
    CHECK(app.quit_requested());
    app.dispose();

    // Started again in the same process, as Android does when
    // the app opens again before the system ends it: the
    // library's statics live on, the Stage is new, and Settings
    // still opens (Jesse's log, 2026-12-26: "settings: no
    // custom type of that name").
    platform.open(app);
    pump(platform, app, [&] { return app.stage.top_name() == "title"; });
    CHECK(app.stage.top_name() == "title");
    CHECK(tap(app, "Settings"));
    pump(platform, app, [&] { return app.stage.top_name() == "settings"; });
    CHECK(app.stage.top_name() == "settings");
    CHECK(!reported("no custom type"));
    CHECK(pump(platform, app, [&] { return tap(app, "Back"); }));
    pump(platform, app, [&] { return app.stage.top_name() == "title"; });
    CHECK(app.stage.top_name() == "title");
    app.dispose();
    return checks_done("player_test");
}
