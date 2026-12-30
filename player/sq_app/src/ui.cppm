// sqgame.player.ui: the player's screens and its play view
// (player-app.md, section 3; hud.md; bubble-view.md,
// sections 3 and 6).
//
// The screens are C++ screens on squared's Stage: Title,
// New game, Load, Cartridges, the Pause pane, and Play,
// whose one custom widget draws the map from the model's
// snapshot and the HUD over it, and turns touches into the
// telegrams the model reads (sqgame.player.model). Nothing
// here changes the game: the UI only asks.
export module sqgame.player.ui;

import std;
import sq.app;
import sq.dialogs;
import sq.files;
import sq.graphics;
import sq.gui;
import sq.messaging;
import sq.preferences;
import sq.settings;
import sq.stage;
#if defined(SQGAME_CONSOLE) || defined(ANDROID)
import sq.console;
#endif
#if defined(SQGAME_CONSOLE)
import sq.dev;
import sq.code;
import sq.term;
import sq.tui;
#endif
import sqgame;
import sqgame.player.library;
import sqgame.player.model;

export namespace sqgame::player
{

/// Set the app up on its Stage: the screens, the custom
/// widgets, Settings and the model; then the title screen.
/// squared_main calls it once. False when the model could
/// not start.
bool
install(sq::App &app);

/// The model's paths, from the Stage's file system: the
/// app's private files.
[[nodiscard]] Paths
paths_of(sq::Stage &stage);

/// Test play (sqIDE's play window, test-play.md): the start
/// file's path, set before install(). The game starts from
/// it straight into play, and ending the game ends the
/// window. Empty: the player's own start, the title.
void
set_test_play(std::string start_file);

/// A console command sent to the model has not been
/// answered yet (at most ten seconds): the bridge holds the
/// command's end mark until it has (editor-link.md,
/// section 3).
[[nodiscard]] bool
console_busy() noexcept;

#if defined(SQGAME_CONSOLE)
/// The debug build's Console: sqgame's commands, sent to
/// the model, their answers printed back (commands.md).
void
connect_console(sq::console::Console &console);

/// The console screen's text as shown, a row a line, and
/// its CellView's columns; empty when it is not up (tests).
[[nodiscard]] std::string
console_text();
[[nodiscard]] std::uint16_t
console_columns();
#endif

/// The model's info snapshot, read: sections of rows of
/// tab-separated fields.
struct Info
{
    std::map<
        std::string,
        std::vector<std::vector<std::string>>,
        std::less<>>
        sections;

    [[nodiscard]] const std::vector<
        std::vector<std::string>> &
    rows(std::string_view name) const;

    [[nodiscard]] bool
    has(std::string_view name) const
    {
        return sections.contains(name);
    }

    /// The sections filled by the parse under way, and how
    /// many rows of each; kept so a parse allocates nothing.
    std::vector<std::pair<std::vector<std::vector<std::string>> *, std::size_t>> filling;
};

[[nodiscard]] Info
parse_info(std::string_view text);

/// parse_info into `out`, reusing its storage: once a turn's
/// info has been seen in this shape (the same sections, rows
/// and fields), parsing it again allocates nothing.
void
parse_info_into(Info &out, std::string_view text);

/// What the play view shows now, for tests: where it is
/// on the stage, its parts by name, the cell size, the
/// view and info it last read.
struct PlaySeen
{
    bool shown = false;
    float x = 0.0F;
    float y = 0.0F;
    float width = 0.0F;
    float height = 0.0F;
    float cell = 0.0F;
    std::map<std::string, sq::gui::Rectangle, std::less<>>
        parts;
    View view;
    Info info;
    /// 0 closed, 1 character, 2 social, 3 actions
    std::int32_t drawer = 0;
    /// what the log's SelectableText shows
    std::string log_text;
    /// each key's tap label (key1-3, Settings, Actions)
    std::array<std::string, 5> key_taps;
    /// an open drawer's first tab and its Close, on the
    /// stage
    sq::gui::Rectangle drawer_tab{};
    sq::gui::Rectangle drawer_close{};
    /// the open drawer's tab titles
    std::vector<std::string> drawer_tabs;
    /// the look pane's cards: each thing's name
    std::vector<std::string> inspect_cards;
    /// how many of them have a picture
    std::size_t inspect_pictures = 0;
    /// each look pane card's action buttons
    std::vector<std::vector<std::string>> inspect_actions;
    /// the attack window's buttons, while it shows
    std::vector<std::string> attack_texts;
    /// the wielded and armour cards: title and lines; where
    std::vector<std::string> hud_cards;
    std::vector<sq::gui::Rectangle> hud_card_rects;
    /// Where the cards show on screen (they scroll inside it).
    sq::gui::Rectangle hud_cards_view;
    /// Whether the cards show (the look pane opens over them).
    bool hud_cards_shown = false;
    /// While aiming: whether a touch on key 1's left half reaches the attack
    /// window, which covers it.
    bool attack_over_key1 = false;
    /// the armour pane's cards, while it is open
    std::vector<std::string> armour_texts;
    /// the character drawer's Inventory tab: its numbers, its
    /// tree's rows ("words | detail"), the Hands or Ground
    /// view's cards and buttons, and the view shown (0 to 3)
    std::string inventory_header;
    std::vector<std::string> inventory_rows;
    std::vector<std::string> inventory_texts;
    std::int32_t inventory_view = -1;
    /// the Body tab's cards
    std::vector<std::string> body_cards;
    /// the drawer's text pages, by title
    std::map<std::string, std::string, std::less<>> drawer_pages;
    /// the sheet open over the drawer: its title, and its
    /// buttons ("(off) " before a disabled one)
    std::string sheet_title;
    std::vector<std::string> sheet_buttons;
    /// the death pane's text, while it is open
    std::string death_text;
    /// the calendar pane's text, while it is open
    std::string calendar_text;
    /// where window cells are drawn: (x, y) to the top
    /// left of the cell, on the stage
    std::function<
        std::pair<float, float>(std::int32_t, std::int32_t)>
        cell_at;
};

[[nodiscard]] PlaySeen
seen_play();

// Test hooks for the character sheets (sheets.md): open a
// screen as the model would ("inventory", "hands", "body");
// open the inventory tree's row whose words start with
// `text` as a hold would; press the open sheet's button whose
// words start with `label`, else the Inventory tab's (Hands
// or Ground view); type into the open sheet's field.
void
sheet_screen(std::string_view screen);
bool
sheet_open_row(std::string_view text);
bool
sheet_press(std::string_view label);
bool
sheet_type(std::string_view text);

// The screens and panes are layout files (sq/layouts/*.json, compiled by
// sqgui-gen; docs in squared's docs/programmer/layouts.md), so sqIDE's GUI
// editor shows and edits them: title, new_game, load, cartridges, play,
// and the panes death, calendar, armour and pause. C++ finds them by name
// (show_screen and friends below). Only the debug build's Console stays a
// C++ screen, since a release build has none.
#if defined(SQGAME_CONSOLE)
/// The debug build's console (player-ui-on-squared.md): the
/// Console's lines drawn into a tui Screen, shown in squared's
/// CellView so its text zooms; typed in a text field.
struct ConsoleScreen
{
    static constexpr std::string_view name = "console";
    static void
    build(sq::gui::LayoutWriter &root);
};
#endif


/// The settings the game adds (player-app.md, section 3).
namespace settings
{
inline constexpr auto left_handed
    = sq::SettingEntry::toggle(
          "game.left_handed",
          "Left-handed HUD",
          false)
          .described(
              "The HUD's pads and buttons on the left");
inline constexpr std::array<std::string_view, 3>
    animation_choices{"full", "reduced", "off"};
inline constexpr auto animations = sq::SettingEntry::choice(
    "game.animations",
    "Animations",
    animation_choices,
    "full")
    .described("How much moves on the map: full, reduced or off");
} // namespace settings

} // namespace sqgame::player

namespace sqgame::player
{

namespace
{

/// The layout called `name` (sq/layouts/NAME.json, sqgui-gen's table);
/// nullptr when the build has none. layouts::all() called here, from the
/// app's own code, so a static archive links sqgui-gen's definitions and
/// not squared's weak empty ones (stage/src/catalog.cpp).
const sq::gui::Layout *
layout_named(std::string_view name) noexcept
{
    for (const sq::gui::Layout *layout : layouts::all())
    {
        if (layout->name() == name)
        {
            return layout;
        }
    }
    return nullptr;
}

/// The layout called `name`: pushed, put in place of the screen shown, or
/// opened as a pane. False when the build has no layout by that name,
/// which the Stage then says.
bool
push_layout(sq::Stage &stage, std::string_view name) noexcept
{
    const sq::gui::Layout *layout = layout_named(name);
    return layout != nullptr ? stage.push(*layout) : stage.visit(name);
}

bool
replace_layout(sq::Stage &stage, std::string_view name) noexcept
{
    const sq::gui::Layout *layout = layout_named(name);
    return layout != nullptr ? stage.replace(*layout) : stage.visit(name);
}

bool
open_layout(sq::Stage &stage, std::string_view name) noexcept
{
    const sq::gui::Layout *layout = layout_named(name);
    return layout != nullptr ? stage.open(*layout) : stage.visit(name);
}

using sq::graphics::Color;
using sq::gui::Painter;
using sq::gui::PointerAction;
using sq::gui::PointerEvent;
using sq::gui::Rectangle;
using sq::gui::Size;
using sq::gui::Skin;
using sq::messaging::TelegraphUi;
using Clock = std::chrono::steady_clock;

// --- what the app keeps on the UI thread ----------------

/// The app's preferences and settings, made at install.
struct Kept
{
    std::optional<sq::preferences::Preferences> preferences;
    std::unique_ptr<sq::Settings> settings;
    sq::Stage *stage = nullptr;
#if defined(SQGAME_CONSOLE)
    sq::console::Console *console = nullptr;
    std::int64_t console_seq = 0;
    /// the console's text size, kept as a pinch leaves it
    float console_font = 18.0F;
#endif
    /// what an export dialog is exporting
    std::string exporting;
    sq::App *app = nullptr;
    /// test play: the start file, and whether its game began
    std::string test_play;
    bool test_play_began = false;
    /// a console command sent, not yet answered: when
    std::optional<std::chrono::steady_clock::time_point> console_sent;
};

Kept &
kept()
{
    static Kept k;
    return k;
}

bool
left_handed()
{
    Kept &k = kept();
    return settings::left_handed.get_bool(
        k.preferences ? &*k.preferences : nullptr);
}

/// CDDA's colour names (the test universe's), as colours.
Color
color_named(std::string_view n)
{
    struct Named
    {
        std::string_view name;
        std::uint8_t r, g, b;
    };
    static constexpr std::array<Named, 18> table{{
        {"black", 40, 40, 40},
        {"white", 250, 250, 250},
        {"light_gray", 190, 190, 190},
        {"gray", 150, 150, 150},
        {"dark_gray", 110, 110, 110},
        {"red", 200, 40, 40},
        {"light_red", 255, 110, 110},
        {"green", 40, 160, 40},
        {"light_green", 120, 230, 120},
        {"blue", 60, 80, 220},
        {"light_blue", 120, 150, 255},
        {"cyan", 40, 170, 170},
        {"light_cyan", 120, 240, 240},
        {"magenta", 200, 60, 200},
        {"pink", 255, 140, 200},
        {"light_magenta", 255, 120, 255},
        {"brown", 150, 100, 40},
        {"yellow", 240, 230, 60},
    }};
    // "c_" prefixes and "i_" inverses read as the colour.
    if (n.starts_with("c_") || n.starts_with("i_"))
    {
        n.remove_prefix(2);
    }
    for (const Named &x : table)
    {
        if (x.name == n)
        {
            return Color::from_rgba8(x.r, x.g, x.b, 255);
        }
    }
    return Color::from_rgba8(190, 190, 190, 255);
}

Color
scaled(Color c, std::int32_t num, std::int32_t den)
{
    const float f
        = static_cast<float>(num) / static_cast<float>(den);
    return {c.red * f, c.green * f, c.blue * f, c.alpha};
}

Color
grey(std::uint8_t v, std::uint8_t a = 255)
{
    return Color::from_rgba8(v, v, v, a);
}

bool
inside(const Rectangle &r, float x, float y)
{
    return x >= r.x && y >= r.y && x < r.x + r.width
           && y < r.y + r.height;
}

std::vector<std::string>
split(std::string_view s, char by)
{
    std::vector<std::string> out;
    std::size_t at = 0;
    while (true)
    {
        const auto n = s.find(by, at);
        out.emplace_back(s.substr(
            at,
            n == std::string_view::npos
                ? std::string_view::npos
                : n - at));
        if (n == std::string_view::npos)
        {
            return out;
        }
        at = n + 1;
    }
}

std::int32_t
to_int(std::string_view s)
{
    std::int32_t v = 0;
    std::from_chars(s.data(), s.data() + s.size(), v);
    return v;
}

const std::vector<std::vector<std::string>> no_rows;

/// The record names the renderer maps through the tileset.
struct NameRow
{
    std::string full_id;
    std::string symbol;
    std::string color;
    std::string name;
};

struct Names
{
    std::map<std::string, std::vector<NameRow>, std::less<>>
        by_kind;

    [[nodiscard]] const NameRow *
    get(std::string_view kind, std::uint32_t number) const
    {
        const auto it = by_kind.find(kind);
        if (it == by_kind.end()
            || number >= it->second.size())
        {
            return nullptr;
        }
        const NameRow &r = it->second[number];
        return r.full_id.empty() ? nullptr : &r;
    }

    void
    read(std::string_view text)
    {
        by_kind.clear();
        for (const auto &line : split(text, '\n'))
        {
            const auto f = split(line, '\t');
            if (f.size() < 6)
            {
                continue;
            }
            const auto n
                = static_cast<std::size_t>(to_int(f[1]));
            auto &list = by_kind[f[0]];
            if (list.size() <= n)
            {
                list.resize(n + 1);
            }
            list[n] = NameRow{f[2], f[3], f[4], f[5]};
        }
    }
};

/// The art: a tileset bundled with the app (the debug
/// build's dev tiles, tileset.md section 1), its pages
/// loaded as they are first drawn; none means glyphs.
class Art
{
public:
    void
    load(sq::files::FileSystem *files)
    {
        files_ = files;
        set_.reset();
        pages_.clear();
        if (files == nullptr)
        {
            return;
        }
        const auto text = files->read(
            sq::files::FileType::Internal,
            std::string(dir) + "tileset.json");
        if (!text.has_value())
        {
            return;
        }
        const auto &bytes = *text;
        auto parsed = Tileset::parse(
            std::string_view(
                reinterpret_cast<const char *>(
                    bytes.data()),
                bytes.size()));
        if (!parsed.has_value())
        {
            return;
        }
        set_ = std::move(*parsed);
        pages_.resize(set_->pages.size());
    }

    [[nodiscard]] const Tileset *
    tileset() const
    {
        return set_ ? &*set_ : nullptr;
    }

    /// The page's texture, loaded now if it must be;
    /// null when it would not load.
    [[nodiscard]] const sq::graphics::Texture *
    page(std::int32_t i)
    {
        if (!set_ || i < 0
            || static_cast<std::size_t>(i) >= pages_.size())
        {
            return nullptr;
        }
        auto &p = pages_[static_cast<std::size_t>(i)];
        if (!p.tried)
        {
            p.tried = true;
            const sq::files::FileHandle h(
                *files_,
                sq::files::FileType::Internal,
                std::string(dir)
                    + set_->pages[static_cast<std::size_t>(
                        i)]);
            if (p.texture.load(h))
            {
                p.texture.set_filter(
                    sq::graphics::TextureFilter::Nearest,
                    sq::graphics::TextureFilter::Nearest);
            }
        }
        return p.texture.valid() ? &p.texture : nullptr;
    }

    /// Drop pages (low memory; tileset.md, section 7).
    void
    drop()
    {
        for (auto &p : pages_)
        {
            p.texture.destroy();
            p.tried = false;
        }
    }

    static constexpr std::string_view dir = "dev/ultica/";

private:
    struct Page
    {
        sq::graphics::Texture texture;
        bool tried = false;
    };
    sq::files::FileSystem *files_ = nullptr;
    std::optional<Tileset> set_;
    std::vector<Page> pages_;
};

Art &
art()
{
    static Art a;
    return a;
}

/// The newest of a snapshot, read when it changed.
template <typename T>
struct Follow
{
    std::uint64_t sequence = 0;
    T value;
};

/// Draw text centred in a rectangle.
void
centred(
    Painter &p,
    std::string_view text,
    const Rectangle &r,
    Color c)
{
    const Size s = p.measure_text(text);
    p.draw_text(
        text,
        r.x + (r.width - s.width) * 0.5F,
        r.y + (r.height - s.height) * 0.5F,
        c);
}

void
panel(
    Painter &p,
    const Rectangle &r,
    std::uint8_t alpha = 170)
{
    p.fill_rectangle(
        r,
        Color::from_rgba8(16, 18, 22, alpha));
    p.stroke_rectangle(r, grey(90), 1.0F);
}

/// Text broken into lines that fit a width: at spaces, and
/// inside a word only when the word alone is wider. No text is
/// ever cut (Jesse, 2026-12-24: "no text in the game may be
/// unreadable"), so the caller makes room for every line.
void
wrap_into(Painter &p, std::string_view text, float width, std::vector<std::string> &lines)
{
    // Each line is a piece of its paragraph (words and the
    // spaces between), so it is measured and kept as a view:
    // wrapping again into the same lines allocates nothing
    // once they have held text as long.
    std::size_t count = 0;
    const auto put = [&](std::string_view l)
    {
        if (count == lines.size())
        {
            lines.emplace_back();
        }
        lines[count++].assign(l);
    };
    const auto fits = [&](std::string_view t) { return p.measure_text(t).width <= width; };
    std::size_t at = 0;
    while (at <= text.size())
    {
        const std::size_t nl = text.find('\n', at);
        const std::string_view para = text.substr(at, nl == std::string_view::npos ? std::string_view::npos : nl - at);
        std::size_t i = 0;
        std::size_t from = std::string_view::npos; // the line's start
        std::size_t to = 0;                        // and end
        while (i < para.size())
        {
            std::size_t end = para.find(' ', i);
            if (end == std::string_view::npos)
            {
                end = para.size();
            }
            const std::size_t start = from == std::string_view::npos ? i : from;
            if (fits(para.substr(start, end - start)))
            {
                from = start;
                to = end;
            }
            else
            {
                if (from != std::string_view::npos)
                {
                    put(para.substr(from, to - from));
                }
                // A word wider than the width: as many letters
                // a line as fit (at least one, so it ends).
                std::string_view word = para.substr(i, end - i);
                while (!fits(word))
                {
                    std::size_t n = word.size();
                    while (n > 1 && !fits(word.substr(0, n)))
                    {
                        --n;
                    }
                    put(word.substr(0, n));
                    word.remove_prefix(n);
                }
                from = end - word.size();
                to = end;
            }
            i = end + 1;
        }
        put(from == std::string_view::npos ? std::string_view() : para.substr(from, to - from));
        if (nl == std::string_view::npos)
        {
            break;
        }
        at = nl + 1;
    }
    lines.resize(count);
}

std::vector<std::string>
wrap(Painter &p, std::string_view text, float width)
{
    std::vector<std::string> lines;
    wrap_into(p, text, width, lines);
    return lines;
}

/// A panel of wrapped lines, centred across `r` and growing
/// down from its top as tall as the lines need; returns its
/// height.
float
wrapped_panel(Painter &p, std::string_view text, Rectangle r, Color c, std::uint8_t alpha = 230)
{
    // The lines kept while the text and width stay the same,
    // so a panel shown frame after frame allocates nothing
    // (the toast, the banner: two kept).
    struct Kept
    {
        std::string text;
        float width = -1.0F;
        std::vector<std::string> lines;
    };
    static std::array<Kept, 2> kept_lines;
    static std::size_t next = 0;
    const float w = r.width - 16.0F;
    const Kept *k = nullptr;
    for (const Kept &one : kept_lines)
    {
        if (one.width == w && one.text == text)
        {
            k = &one;
        }
    }
    if (k == nullptr)
    {
        Kept &one = kept_lines[next];
        next = (next + 1) % kept_lines.size();
        one.text.assign(text);
        one.width = w;
        wrap_into(p, text, w, one.lines);
        k = &one;
    }
    const auto &lines = k->lines;
    const float line_h = p.measure_text("Ag").height * 1.25F;
    r.height = std::max(r.height, static_cast<float>(lines.size()) * line_h + 16.0F);
    panel(p, r, alpha);
    float y = r.y + (r.height - static_cast<float>(lines.size()) * line_h) * 0.5F;
    for (const std::string &l : lines)
    {
        const Size sz = p.measure_text(l);
        p.draw_text(l, r.x + (r.width - sz.width) * 0.5F, y + (line_h - sz.height) * 0.5F, c);
        y += line_h;
    }
    return r.height;
}


/// A message line: the model's newest, for a few seconds.
struct Toast
{
    std::int64_t seen = 0;
    std::string text;
    Clock::time_point until{};

    /// True when it changed.
    bool
    follow(TelegraphUi &t)
    {
        const auto seq = t.value(keys::message_seq);
        if (!seq || *seq == seen)
        {
            return false;
        }
        seen = *seq;
        if (const auto m = t.value(keys::message))
        {
            text = std::string(*m);
        }
        until = Clock::now() + std::chrono::seconds(3);
        return true;
    }

    [[nodiscard]] bool
    showing() const
    {
        return !text.empty() && Clock::now() < until;
    }
};

// --- navigation from a widget's act()
// -----------------------

/// A widget changes screens after the frame, never in its
/// own act(): the Stage is walking the widgets then, and a
/// new screen would replace them under it.
enum class Go : std::uint8_t
{
    none,
    push_play,
    replace_play,
    back,
};

struct Pending
{
    sq::Stage *stage = nullptr;
    Go go = Go::none;
    bool pause = false;
};

Pending &
pending()
{
    static Pending p;
    return p;
}

void
navigate(void * /*context*/) noexcept;

void
go(sq::Stage &stage, Go g, bool pause = false)
{
    pending() = Pending{&stage, g, pause};
    stage.after_next_frame(navigate, nullptr);
}

// --- the menu screens' widgets
// ----------------------------

/// What a menu screen watches: the model's messages, and
/// the game starting or running. A game that starts while a
/// menu screen shows brings Play up; a game still running
/// under a menu screen (Back on Play) brings Play back with
/// the pause menu, so Back never leaves the game
/// (player-app.md, section 3).
class Watcher final : public sq::gui::Widget
{
public:
    Watcher(sq::Stage &stage, bool at_title)
        : stage_(stage)
        , at_title_(at_title)
    {
        TelegraphUi &t = stage.telegraph();
        static_cast<void>(
            t.bind({keys::playing.name(), 0}));
        static_cast<void>(
            t.bind({keys::message.name(), 0}));
        static_cast<void>(
            t.bind({keys::message_seq.name(), 0}));
        was_playing_
            = t.value(keys::playing).value_or(false);
        toast_.seen
            = t.value(keys::message_seq).value_or(0);
    }

    [[nodiscard]] Size
    preferred_size(Painter & /*p*/, const Skin & /*s*/)
        const override
    {
        return {400.0F, 40.0F};
    }

    void
    act(double delta) override
    {
        Widget::act(delta);
        TelegraphUi &t = stage_.telegraph();
        if (toast_.follow(t))
        {
            request_frame();
        }
        const bool playing
            = t.value(keys::playing).value_or(false);
        if (playing && stage_.panes() == 0)
        {
            // Asked again each frame until the Stage has
            // done it (after a frame it drew).
            go(stage_,
               at_title_ ? Go::push_play : Go::replace_play,
               was_playing_);
            // A frame must be drawn for the hook: this one.
            repaint();
            request_frame();
        }
        // Test play: once its game has begun, the game
        // ending (Quit to title, the death screen's title)
        // ends the play window, back to sqIDE (test-play.md,
        // section 1).
        if (Kept &k = kept(); !k.test_play.empty())
        {
            if (playing)
            {
                k.test_play_began = true;
            }
            else if (k.test_play_began && k.app != nullptr)
            {
                k.app->quit();
            }
        }
        if (!playing)
        {
            moved_ = false;
            was_playing_ = false;
        }
        request_frame_in(0.25);
    }

    void
    paint(Painter &p, const Skin & /*s*/, float x, float y)
        const override
    {
        if (!toast_.text.empty())
        {
            const float line_h = p.measure_text("Ag").height * 1.25F;
            float ly = y + 8.0F;
            for (const std::string &l : wrap(p, toast_.text, width()))
            {
                p.draw_text(l, x, ly, Color::from_rgba8(240, 210, 120, 255));
                ly += line_h;
            }
        }
    }

private:
    sq::Stage &stage_;
    bool at_title_;
    bool was_playing_ = false;
    bool moved_ = false;
    Toast toast_;
};

/// A list of the model's info rows as cards in a scroll: the
/// campaigns (New game), the saves (Load), the cartridges
/// (Cartridges: a tap exports one). Cards wrap their lines
/// and the scroll reaches every row, so no row is cut or out
/// of reach (Jesse, 2026-12-24: "no text in the game may be
/// unreadable").
class MenuList final : public sq::gui::Widget
{
public:
    enum class Kind : std::uint8_t
    {
        campaigns,
        saves,
        cartridges,
    };

    MenuList(sq::Stage &stage, Kind kind)
        : stage_(stage)
        , kind_(kind)
    {
        static_cast<void>(
            stage.telegraph().do_(keys::rescan));
        auto scroll = std::make_unique<sq::gui::ScrollPane>();
        auto list = std::make_unique<sq::gui::LinearLayout>();
        list_ = list.get();
        scroll->set_content(std::move(list));
        scroll_ = &static_cast<sq::gui::ScrollPane &>(add_actor(std::move(scroll)));
    }

    [[nodiscard]] Size
    preferred_size(Painter & /*p*/, const Skin & /*s*/)
        const override
    {
        return {600.0F, 400.0F};
    }

    void
    act(double delta) override
    {
        Widget::act(delta);
        if (const auto shot
            = stage_.telegraph().snapshot(info_snapshot))
        {
            if (shot->sequence != info_.sequence)
            {
                info_.sequence = shot->sequence;
                parse_info_into(
                    info_.value,
                    std::string_view(
                        reinterpret_cast<const char *>(
                            shot->bytes.data()),
                        shot->bytes.size()));
                fill();
            }
        }
        request_frame_in(0.5);
    }

    void
    layout(Painter &painter, const Skin &skin) override
    {
        scroll_->set_bounds(0.0F, 0.0F, width(), height());
        scroll_->validate_layout(painter, skin);
    }

    /// Each card's title and lines (tests read them).
    [[nodiscard]] std::vector<std::string>
    texts() const
    {
        std::vector<std::string> out;
        for (const sq::gui::Card *c : cards_)
        {
            std::string t = c->title();
            for (const std::string &l : c->lines())
            {
                t += "\n" + l;
            }
            out.push_back(std::move(t));
        }
        return out;
    }

private:
    [[nodiscard]] const std::vector<
        std::vector<std::string>> &
    rows() const
    {
        switch (kind_)
        {
            case Kind::campaigns:
                return info_.value.rows("campaigns");
            case Kind::saves:
                return info_.value.rows("saves");
            case Kind::cartridges:
                return info_.value.rows("cartridges");
        }
        return no_rows;
    }

    /// The cards made again when the rows change.
    void
    fill()
    {
        const auto &r = rows();
        if (r == shown_ && !cards_.empty())
        {
            return;
        }
        shown_ = r;
        while (list_->child_count() > 0)
        {
            static_cast<void>(list_->remove_actor(*list_->child_at(list_->child_count() - 1)));
        }
        cards_.clear();
        if (r.empty())
        {
            auto card = std::make_unique<sq::gui::Card>(
                kind_ == Kind::saves ? "No saves yet."
                                     : "Nothing imported yet: Cartridges, then Import.");
            cards_.push_back(card.get());
            list_->add(std::move(card));
            invalidate_layout();
            return;
        }
        for (std::size_t i = 0; i < r.size(); ++i)
        {
            const auto &f = r[i];
            if (f.empty())
            {
                continue;
            }
            std::string top;
            std::string under;
            switch (kind_)
            {
                case Kind::campaigns:
                    top = f.size() > 1 ? f[1] : f[0];
                    under = f.size() > 2 ? f[2] : "";
                    break;
                case Kind::saves:
                    top = f.size() > 1 ? f[1] : f[0];
                    under = (f.size() > 2 ? f[2] : "")
                            + "  ·  "
                            + (f.size() > 3 ? f[3] : "");
                    if (f.size() > 4 && !f[4].empty())
                    {
                        under = "Can't load: " + f[4];
                    }
                    break;
                case Kind::cartridges:
                    top
                        = (f.size() > 3 && !f[3].empty()
                               ? f[3]
                               : f[1]);
                    under = f[0] + "  "
                            + (f.size() > 1 ? f[1] : "")
                            + "  "
                            + (f.size() > 2 ? f[2] : "")
                            + "  · tap to export";
                    break;
            }
            auto card = std::make_unique<sq::gui::Card>(
                std::move(top),
                [this, i] { tapped(i); });
            if (!under.empty())
            {
                card->set_lines({std::move(under)});
            }
            cards_.push_back(card.get());
            list_->add(std::move(card));
        }
        invalidate_layout();
    }

    void
    tapped(std::size_t i)
    {
        const auto &r = rows();
        if (i >= r.size() || r[i].empty())
        {
            return;
        }
        TelegraphUi &t = stage_.telegraph();
        switch (kind_)
        {
            case Kind::campaigns:
                static_cast<void>(t.do_(
                    keys::new_game,
                    std::string_view(r[i][0])));
                break;
            case Kind::saves:
                static_cast<void>(t.do_(
                    keys::load,
                    std::string_view(r[i][0])));
                break;
            case Kind::cartridges:
            {
                if (r[i].size() < 2)
                {
                    break;
                }
                kept().exporting = r[i][1];
                sq::FileDialogOptions o;
                o.mode = sq::FileDialogMode::save;
                o.title = "Export " + r[i][1];
                o.name = r[i][1] + ".sq";
                o.extensions = {".sq"};
                o.chosen = &exported;
                o.context = &stage_;
                static_cast<void>(sq::FileDialog::show(
                    stage_,
                    std::move(o)));
                break;
            }
        }
    }

    static void
    exported(void *context, std::string_view path) noexcept
    {
        if (path.empty() || context == nullptr)
        {
            return;
        }
        auto &stage = *static_cast<sq::Stage *>(context);
        const std::string line
            = kept().exporting + "\t" + std::string(path);
        static_cast<void>(stage.telegraph().do_(
            keys::export_file,
            std::string_view(line)));
    }

    sq::Stage &stage_;
    Kind kind_;
    Follow<Info> info_;
    sq::gui::ScrollPane *scroll_ = nullptr;
    sq::gui::LinearLayout *list_ = nullptr;
    std::vector<sq::gui::Card *> cards_;
    std::vector<std::vector<std::string>> shown_;
};

/// Import...: a cartridge or a save from shared storage.
class ImportButton final : public sq::gui::Widget
{
public:
    explicit ImportButton(sq::Stage &stage)
        : stage_(stage)
    {
    }

    [[nodiscard]] Size
    preferred_size(Painter & /*p*/, const Skin & /*s*/)
        const override
    {
        return {240.0F, 64.0F};
    }

    void
    paint(Painter &p, const Skin & /*s*/, float x, float y)
        const override
    {
        const Rectangle r{x, y, width(), height()};
        panel(p, r, 230);
        centred(p, "Import...", r, grey(240));
    }

    bool
    pointer_event(const PointerEvent &e) override
    {
        if (e.action == PointerAction::up)
        {
            sq::FileDialogOptions o;
            o.mode = sq::FileDialogMode::open;
            o.title = "Import a cartridge or save";
            o.extensions = {".sq"};
            o.chosen = &chosen;
            o.context = &stage_;
            static_cast<void>(
                sq::FileDialog::show(stage_, std::move(o)));
        }
        return true;
    }

    static void
    chosen(void *context, std::string_view path) noexcept
    {
        if (path.empty() || context == nullptr)
        {
            return;
        }
        static_cast<void>(
            static_cast<sq::Stage *>(context)
                ->telegraph()
                .do_(keys::import_file, path));
    }

private:
    sq::Stage &stage_;
};

/// Continue: the newest save.
class ContinueButton final : public sq::gui::Widget
{
public:
    explicit ContinueButton(sq::Stage &stage)
        : stage_(stage)
    {
    }

    [[nodiscard]] Size
    preferred_size(Painter & /*p*/, const Skin & /*s*/)
        const override
    {
        return {320.0F, 64.0F};
    }

    void
    paint(Painter &p, const Skin & /*s*/, float x, float y)
        const override
    {
        const Rectangle r{x, y, width(), height()};
        panel(p, r, 230);
        centred(p, "Continue", r, grey(240));
    }

    bool
    pointer_event(const PointerEvent &e) override
    {
        if (e.action == PointerAction::up)
        {
            static_cast<void>(stage_.telegraph().do_(
                keys::continue_game));
        }
        return true;
    }

private:
    sq::Stage &stage_;
};

// --- the play view ---------------------------------------

/// The HUD's parts (hud.md, section 1).
enum class Part : std::uint8_t
{
    none,
    map,
    key1,
    key2,
    key3,
    settings_key,
    action_key,
    pad,
    log,
    status,
    compass,
    minimap,
    social_tab,
    character_tab,
    pane,
    drawer,
    banner,
};

enum class Drawer : std::uint8_t
{
    closed,
    character,
    social,
    actions,
};

/// A drawer's Map page: the window from memory, drawn by
/// the play view (the game's own picture, not a widget's).
class MapPage final : public sq::gui::Widget
{
public:
    using Draw = std::function<void(Painter &, Rectangle)>;
    explicit MapPage(Draw draw)
        : draw_(std::move(draw))
    {
    }
    void
    paint(Painter &p, const Skin & /*s*/, float x, float y)
        const override
    {
        draw_(p, Rectangle{x + 16.0F, y + 16.0F, width() - 32.0F, height() - 32.0F});
    }

private:
    Draw draw_;
};

std::int64_t
to_i64(std::string_view s)
{
    std::int64_t v = 0;
    std::from_chars(s.data(), s.data() + s.size(), v);
    return v;
}

/// Field `i` of a row, or empty past its end.
[[nodiscard]] const std::string &
at_or_empty(const std::vector<std::string> &f, std::size_t i)
{
    static const std::string none;
    return i < f.size() ? f[i] : none;
}

/// What the character sheets ask of the drawer that holds
/// them (sheets.md): a line to the model's sheet key, and the
/// sheets (squared Sheets, at the screen's foot) they open.
class SheetHost
{
public:
    SheetHost() = default;
    SheetHost(const SheetHost &) = delete;
    SheetHost &operator=(const SheetHost &) = delete;
    SheetHost(SheetHost &&) = delete;
    SheetHost &operator=(SheetHost &&) = delete;
    /// One line to the model ("item 42", "transfer 1 0").
    virtual void
    send(std::string_view line) = 0;
    /// The item card of world id `item` (sheets.md, section 6).
    virtual void
    open_item(std::int64_t item) = 0;
    /// A pocket's rules (sheets.md, section 3).
    virtual void
    open_rules(std::int64_t holder, std::int32_t slot, std::string name) = 0;
    /// A body part's layers and injuries (sheets.md, section 7).
    virtual void
    open_part(std::int32_t part) = 0;
    /// A loadout's name: to save the hands as one (`index`
    /// -1) or rename loadout `index`.
    virtual void
    ask_loadout_name(std::int32_t index, std::string name) = 0;

protected:
    ~SheetHost() = default;
};

/// The inventory tree's rows (sheets.md, section 2), from the
/// model's "#inv" rows: headings, hands, items and pockets,
/// each under the row before it one level up. A row's number
/// and fill show on its second line (squared's detail line).
/// A leaf tapped, or any row held, opens its card (a pocket:
/// its rules); a branch tapped folds or opens, and the folds
/// are kept while the app runs (not in the save).
class InventoryTree final : public sq::gui::TreeModel
{
public:
    struct Node
    {
        std::uint64_t id = 0;
        std::uint64_t parent = 0;
        std::string text;
        std::string detail;
        char kind = 'i';
        std::int64_t item = 0;
        std::int64_t holder = 0;
        std::int32_t slot = 0;
        bool branch = false;
    };

    explicit InventoryTree(SheetHost &host)
        : host_(host)
    {
    }

    /// The rows from `rows`; true when they changed.
    bool
    set(const std::vector<std::vector<std::string>> &rows)
    {
        if (rows == rows_)
        {
            return false;
        }
        rows_ = rows;
        nodes_.clear();
        std::vector<std::uint64_t> stack;
        for (std::size_t i = 0; i < rows.size(); ++i)
        {
            const auto &f = rows[i];
            if (f.size() < 7)
            {
                continue;
            }
            Node n;
            n.kind = f[0].empty() ? 'i' : f[0][0];
            const auto depth = static_cast<std::size_t>(std::max(0, to_int(f[1])));
            n.text = f[2];
            n.detail = f[3];
            n.item = to_i64(f[4]);
            n.holder = to_i64(f[5]);
            n.slot = to_int(f[6]);
            const std::uint64_t named = std::hash<std::string>{}(n.text) & 0xFFFF'FFFFULL;
            switch (n.kind)
            {
                case 'p':
                    n.id = (1ULL << 62) | (static_cast<std::uint64_t>(n.holder) << 8)
                           | static_cast<std::uint64_t>(n.slot & 0xFF);
                    break;
                case 'a':
                    n.id = (1ULL << 61) | named;
                    break;
                case 'h':
                    n.id = (1ULL << 60) | named;
                    break;
                default:
                    n.id = n.item > 0 ? static_cast<std::uint64_t>(n.item) : (1ULL << 59) | i;
                    break;
            }
            stack.resize(std::min(stack.size(), depth));
            n.parent = stack.empty() ? root : stack.back();
            stack.push_back(n.id);
            nodes_.push_back(std::move(n));
        }
        for (Node &n : nodes_)
        {
            n.branch = std::ranges::any_of(nodes_, [&n](const Node &c) { return c.parent == n.id; });
        }
        return true;
    }

    /// Every item at one level, those whose name holds
    /// `filter` (the List view), or the tree.
    void
    set_flat(bool flat, std::string filter)
    {
        flat_ = flat;
        filter_ = std::move(filter);
    }

    [[nodiscard]] const std::vector<Node> &
    nodes() const
    {
        return nodes_;
    }

    void
    children(sq::gui::Tree & /*tree*/, std::uint64_t parent, sq::gui::TreeChildren &out) override
    {
        if (flat_)
        {
            if (parent != root)
            {
                return;
            }
            // Each line says where the item is (sheets.md,
            // section 2): the pocket or hand it is in.
            for (const Node &n : nodes_)
            {
                if (n.kind == 'i' && (filter_.empty() || contains_folded(n.text, filter_)))
                {
                    std::string where;
                    for (const Node &up : nodes_)
                    {
                        if (up.id == n.parent)
                        {
                            where = up.text;
                        }
                    }
                    out.add(n.id, n.text, {}, where.empty() ? n.detail : n.detail + " · in " + where);
                }
            }
            return;
        }
        for (const Node &n : nodes_)
        {
            if (n.parent == parent)
            {
                sq::gui::TreeItem it;
                it.branch = n.branch;
                it.open = n.branch && !shut_.contains(n.id);
                out.add(n.id, n.text, it, n.detail);
            }
        }
    }

    void
    activated(sq::gui::Tree & /*tree*/, std::uint64_t id) override
    {
        open(id);
    }

    void
    held(sq::gui::Tree & /*tree*/, std::uint64_t id, float /*x*/, float /*y*/) override
    {
        open(id);
    }

    void
    toggled(sq::gui::Tree & /*tree*/, std::uint64_t id, bool now_open) override
    {
        if (now_open)
        {
            shut_.erase(id);
        }
        else
        {
            shut_.insert(id);
        }
    }

    /// Open row `id`'s card or rules, as a hold would (tests).
    void
    open(std::uint64_t id)
    {
        for (const Node &n : nodes_)
        {
            if (n.id != id)
            {
                continue;
            }
            if (n.kind == 'i' && n.item > 0)
            {
                host_.open_item(n.item);
            }
            else if (n.kind == 'a' && n.item > 0)
            {
                host_.open_item(n.item);
            }
            else if (n.kind == 'p')
            {
                host_.open_rules(n.holder, n.slot, n.text);
            }
            return;
        }
    }

private:
    [[nodiscard]] static bool
    contains_folded(std::string_view text, std::string_view part)
    {
        const auto lower = [](char c) { return static_cast<char>(std::tolower(static_cast<unsigned char>(c))); };
        const auto found = std::ranges::search(
            text,
            part,
            [&lower](char a, char b) { return lower(a) == lower(b); });
        return !found.empty();
    }

    SheetHost &host_;
    std::vector<std::vector<std::string>> rows_;
    std::vector<Node> nodes_;
    std::set<std::uint64_t> shut_;
    bool flat_ = false;
    std::string filter_;
};

/// The Inventory tab (sheets.md, sections 2 to 5): its
/// numbers at the top, then one of four views picked by the
/// buttons under them: Tree (everything carried, pockets and
/// all), List (items only, filtered by name), Hands (each
/// hand's grip and buttons, and the loadouts), Ground (a cell
/// beside, picked on a 3 by 3 pad, and what lies there).
class InventoryPage final : public sq::gui::Widget
{
public:
    enum class View : std::uint8_t
    {
        tree,
        list,
        hands,
        ground,
    };

    InventoryPage(SheetHost &host, sq::app::ClipboardService *clipboard)
        : host_(host)
        , model_(host)
    {
        auto header = std::make_unique<sq::gui::SelectableText>();
        header->set_clipboard(clipboard);
        header_ = &static_cast<sq::gui::SelectableText &>(add_actor(std::move(header)));
        auto bar = std::make_unique<sq::gui::LinearLayout>(sq::gui::Direction::horizontal);
        bar->set_spacing(6.0F);
        static constexpr std::array<std::string_view, 4> names{"Tree", "List", "Hands", "Ground"};
        for (std::size_t i = 0; i < names.size(); ++i)
        {
            auto b = std::make_unique<sq::gui::Button>(
                std::string(names[i]),
                [this, i] { show(static_cast<View>(i)); });
            view_buttons_[i] = b.get();
            bar->add(std::move(b), 1.0F);
        }
        bar_ = &static_cast<sq::gui::LinearLayout &>(add_actor(std::move(bar)));
        auto filter = std::make_unique<sq::gui::TextField>();
        filter->set_clipboard(clipboard);
        filter_ = &static_cast<sq::gui::TextField &>(add_actor(std::move(filter)));
        auto tree = std::make_unique<sq::gui::Tree>(&model_);
        tree->set_detail_lines(true);
        tree_ = &static_cast<sq::gui::Tree &>(add_actor(std::move(tree)));
        const auto pane = [this](sq::gui::LinearLayout *&list)
        {
            auto scroll = std::make_unique<sq::gui::ScrollPane>();
            auto l = std::make_unique<sq::gui::LinearLayout>();
            l->set_spacing(6.0F);
            list = l.get();
            scroll->set_content(std::move(l));
            return &static_cast<sq::gui::ScrollPane &>(add_actor(std::move(scroll)));
        };
        hands_scroll_ = pane(hands_);
        ground_scroll_ = pane(ground_);
        show(View::tree);
    }

    /// Show view `v`; Ground asks the model for the cell
    /// beside (here, at first), leaving it stops asking.
    void
    show(View v)
    {
        if (view_ == View::ground && v != View::ground)
        {
            host_.send("transfer_off");
        }
        if (v == View::ground && (view_ != View::ground || !asked_ground_))
        {
            asked_ground_ = true;
            host_.send(std::format("transfer {} {}", ground_dx_, ground_dy_));
        }
        if (v != View::ground)
        {
            asked_ground_ = false;
        }
        view_ = v;
        static constexpr std::array<std::string_view, 4> names{"Tree", "List", "Hands", "Ground"};
        for (std::size_t i = 0; i < names.size(); ++i)
        {
            // The view shown is marked in words, not only by
            // colour.
            view_buttons_[i]->set_text(
                static_cast<View>(i) == v ? std::format("[{}]", names[i]) : std::string(names[i]));
        }
        filter_->set_visible(v == View::list);
        tree_->set_visible(v == View::tree || v == View::list);
        hands_scroll_->set_visible(v == View::hands);
        ground_scroll_->set_visible(v == View::ground);
        model_.set_flat(v == View::list, filter_->text());
        shown_filter_ = filter_->text();
        tree_->reload();
        invalidate_layout();
    }

    [[nodiscard]] View
    view() const
    {
        return view_;
    }

    /// The tab's parts from `info` again.
    void
    refresh(const Info &info)
    {
        std::string head;
        for (const auto &f : info.rows("inv_totals"))
        {
            if (f.size() < 8)
            {
                continue;
            }
            head = std::format(
                "Carrying {} of {} · {} of {} room · longest {} cm · holsters {} of {}",
                f[0], f[1], f[2], f[3], f[4], f[5], f[6]);
            if (to_int(f[7]) > 0)
            {
                head += std::format("\nToo much on you: +{} AP for each 10 AP of reaching", f[7]);
            }
        }
        if (head.empty())
        {
            head = "Nothing carried.";
        }
        if (header_->text() != head)
        {
            header_->set_text(std::move(head));
            invalidate_layout();
        }
        if (model_.set(info.rows("inv")))
        {
            tree_->reload();
        }
        fill_hands(info);
        fill_ground(info);
    }

    void
    act(double delta) override
    {
        Widget::act(delta);
        if (view_ == View::list && filter_->text() != shown_filter_)
        {
            shown_filter_ = filter_->text();
            model_.set_flat(true, shown_filter_);
            tree_->reload();
        }
    }

    void
    layout(Painter &painter, const Skin &skin) override
    {
        const float w = width();
        const float pad = 8.0F;
        float y = pad;
        const float hh = header_->height_for_width(painter, skin, w - 2.0F * pad);
        header_->set_bounds(pad, y, w - 2.0F * pad, hh);
        header_->validate_layout(painter, skin);
        y += hh + pad;
        const float bh = std::max(48.0F, bar_->preferred_size(painter, skin).height);
        bar_->set_bounds(pad, y, w - 2.0F * pad, bh);
        bar_->validate_layout(painter, skin);
        y += bh + pad;
        if (view_ == View::list)
        {
            const float fh = std::max(48.0F, filter_->preferred_size(painter, skin).height);
            filter_->set_bounds(pad, y, w - 2.0F * pad, fh);
            filter_->validate_layout(painter, skin);
            y += fh + pad;
        }
        const float rest = std::max(0.0F, height() - y);
        for (sq::gui::Widget *c : {static_cast<sq::gui::Widget *>(tree_),
                                   static_cast<sq::gui::Widget *>(hands_scroll_),
                                   static_cast<sq::gui::Widget *>(ground_scroll_)})
        {
            c->set_bounds(pad, y, w - 2.0F * pad, rest);
            c->validate_layout(painter, skin);
        }
    }

    // What tests read and tap.
    [[nodiscard]] const InventoryTree &
    model() const
    {
        return model_;
    }
    [[nodiscard]] InventoryTree &
    model()
    {
        return model_;
    }
    [[nodiscard]] const sq::gui::Tree &
    tree() const
    {
        return *tree_;
    }
    [[nodiscard]] std::string
    header_text() const
    {
        return header_->text();
    }
    [[nodiscard]] std::vector<std::string>
    texts() const
    {
        std::vector<std::string> out;
        const sq::gui::LinearLayout *l = view_ == View::hands ? hands_ : ground_;
        for (std::size_t i = 0; i < l->child_count(); ++i)
        {
            const auto *a = l->child_at(i);
            if (const auto *c = dynamic_cast<const sq::gui::Card *>(a))
            {
                std::string t = c->title();
                for (const std::string &x : c->lines())
                {
                    t += "\n" + x;
                }
                out.push_back(std::move(t));
            }
            else if (const auto *b = dynamic_cast<const sq::gui::Button *>(a))
            {
                out.push_back("button: " + b->text());
            }
        }
        return out;
    }
    /// Press the button whose words start with `label` in the
    /// Hands or Ground view; false if there is none.
    bool
    press(std::string_view label)
    {
        for (const auto &[text, on, run] : presses_)
        {
            if (text.starts_with(label) && on && (view_ == View::hands) == (run.first == View::hands))
            {
                run.second();
                return true;
            }
        }
        return false;
    }

private:
    /// A button of view `v`, kept so tests can press it.
    std::unique_ptr<sq::gui::Button>
    button(View v, std::string text, std::function<void()> run, bool on = true)
    {
        presses_.emplace_back(text, on, std::pair<View, std::function<void()>>{v, run});
        auto b = std::make_unique<sq::gui::Button>(std::move(text), std::move(run));
        b->set_enabled(on);
        b->set_shrink_text(true);
        return b;
    }

    void
    clear(sq::gui::LinearLayout &l)
    {
        while (l.child_count() > 0)
        {
            static_cast<void>(l.remove_actor(*l.child_at(l.child_count() - 1)));
        }
    }

    [[nodiscard]] static std::string
    action_text(const std::vector<std::string> &f, std::size_t at)
    {
        // label, cost, valid, why: "Unwield · 30 AP", or why
        // not ("Unwield · nowhere to put").
        const std::string &label = at_or_empty(f, at);
        if (at_or_empty(f, at + 2) == "1")
        {
            return std::format("{} · {} AP", label, at_or_empty(f, at + 1));
        }
        return std::format("{} · {}", label, at_or_empty(f, at + 3));
    }

    void
    fill_hands(const Info &info)
    {
        const auto &hands = info.rows("hands");
        const auto &outs = info.rows("loadouts");
        if (hands == shown_hands_ && outs == shown_loadouts_ && hands_->child_count() > 0)
        {
            return;
        }
        shown_hands_ = hands;
        shown_loadouts_ = outs;
        clear(*hands_);
        std::erase_if(presses_, [](const auto &x) { return std::get<2>(x).first == View::hands; });
        for (const auto &f : hands)
        {
            if (f.size() >= 6 && f[0] != "hand_do")
            {
                const std::int64_t item = to_i64(f[2]);
                auto card = std::make_unique<sq::gui::Card>(
                    f[1],
                    [this, item]
                    {
                        if (item > 0)
                        {
                            host_.open_item(item);
                        }
                    });
                std::vector<std::string> lines{f[4].empty() ? f[3] : f[3] + ", " + f[4]};
                if (!f[5].empty())
                {
                    lines.push_back(f[5]);
                }
                card->set_lines(std::move(lines));
                hands_->add(std::move(card));
            }
            else if (f.size() >= 7 && f[0] == "hand_do")
            {
                const std::string line = std::format("hand_do {} {}", f[1], f[2]);
                hands_->add(button(View::hands, action_text(f, 3), [this, line] { host_.send(line); }, f[5] == "1"));
            }
        }
        hands_->add(std::make_unique<sq::gui::Label>("Loadouts"));
        for (const auto &f : outs)
        {
            if (f.size() < 6)
            {
                continue;
            }
            const std::int32_t k = to_int(f[0]);
            auto card = std::make_unique<sq::gui::Card>(f[1]);
            card->set_lines({f[5]});
            hands_->add(std::move(card));
            hands_->add(button(
                View::hands,
                f[3] == "1" ? std::format("Switch to {} · {} AP", f[1], f[2])
                            : std::format("Switch to {} · {}", f[1], f[4]),
                [this, k] { host_.send(std::format("loadout_switch {}", k)); },
                f[3] == "1"));
            const std::string name = f[1];
            hands_->add(button(View::hands, "Rename " + name, [this, k, name] { host_.ask_loadout_name(k, name); }));
            hands_->add(button(View::hands, "Delete " + name, [this, k] { host_.send(std::format("loadout_delete {}", k)); }));
        }
        hands_->add(button(
            View::hands,
            "Save what I hold as a loadout",
            [this] { host_.ask_loadout_name(-1, std::string()); }));
        invalidate_layout();
    }

    void
    fill_ground(const Info &info)
    {
        const auto &rows = info.rows("transfer");
        if (rows == shown_ground_ && ground_->child_count() > 0)
        {
            return;
        }
        shown_ground_ = rows;
        clear(*ground_);
        std::erase_if(presses_, [](const auto &x) { return std::get<2>(x).first == View::ground; });
        // The 3 by 3 pad: the cell picked shows in brackets.
        auto pad = std::make_unique<sq::gui::Table>();
        static constexpr std::array<std::string_view, 9> names{
            "NW", "N", "NE", "W", "Here", "E", "SW", "S", "SE"};
        for (std::int32_t dy = -1; dy <= 1; ++dy)
        {
            for (std::int32_t dx = -1; dx <= 1; ++dx)
            {
                const auto n = names[static_cast<std::size_t>((dy + 1) * 3 + dx + 1)];
                const bool picked = dx == ground_dx_ && dy == ground_dy_;
                pad->add(button(
                             View::ground,
                             picked ? std::format("[{}]", n) : std::string(n),
                             [this, dx, dy]
                             {
                                 ground_dx_ = dx;
                                 ground_dy_ = dy;
                                 host_.send(std::format("transfer {} {}", dx, dy));
                             }))
                    .fill_x()
                    .grow_x();
            }
            pad->row();
        }
        ground_->add(std::move(pad));
        bool any = false;
        for (const auto &f : rows)
        {
            if (f.size() < 4 || (f[0] != "item" && f[0] != "inside"))
            {
                continue;
            }
            any = true;
            const std::int64_t item = to_i64(f[1]);
            auto card = std::make_unique<sq::gui::Card>(
                f[0] == "inside" ? "  in it: " + f[2] : f[2],
                [this, item] { host_.open_item(item); });
            card->set_lines({f[3]});
            ground_->add(std::move(card));
        }
        if (!any)
        {
            ground_->add(std::make_unique<sq::gui::Label>("Nothing lies there."));
        }
        invalidate_layout();
    }

    SheetHost &host_;
    InventoryTree model_;
    View view_ = View::tree;
    sq::gui::SelectableText *header_ = nullptr;
    sq::gui::LinearLayout *bar_ = nullptr;
    std::array<sq::gui::Button *, 4> view_buttons_{};
    sq::gui::TextField *filter_ = nullptr;
    std::string shown_filter_;
    sq::gui::Tree *tree_ = nullptr;
    sq::gui::ScrollPane *hands_scroll_ = nullptr;
    sq::gui::LinearLayout *hands_ = nullptr;
    sq::gui::ScrollPane *ground_scroll_ = nullptr;
    sq::gui::LinearLayout *ground_ = nullptr;
    std::vector<std::vector<std::string>> shown_hands_;
    std::vector<std::vector<std::string>> shown_loadouts_;
    std::vector<std::vector<std::string>> shown_ground_;
    std::int32_t ground_dx_ = 0;
    std::int32_t ground_dy_ = 0;
    bool asked_ground_ = false;
    std::vector<std::tuple<std::string, bool, std::pair<View, std::function<void()>>>> presses_;
};

/// The Body tab (sheets.md, section 7): a card a body part,
/// laid out as the body is (head on top, arms beside the
/// torso, legs under it), with its HP and PDC, encumbrance,
/// what it holds and whether it is broken or gone. A tap
/// shows the part's layers and injuries; a layer opens its
/// item's card.
class BodyPage final : public sq::gui::Widget
{
public:
    explicit BodyPage(SheetHost &host)
        : host_(host)
    {
        auto scroll = std::make_unique<sq::gui::ScrollPane>();
        auto grid = std::make_unique<sq::gui::Table>();
        grid_ = grid.get();
        scroll->set_content(std::move(grid));
        scroll_ = &static_cast<sq::gui::ScrollPane &>(add_actor(std::move(scroll)));
    }

    void
    refresh(const Info &info)
    {
        const auto &rows = info.rows("body");
        if (rows == shown_ && !cards_.empty())
        {
            return;
        }
        shown_ = rows;
        while (grid_->child_count() > 0)
        {
            static_cast<void>(grid_->remove_actor(*grid_->child_at(grid_->child_count() - 1)));
        }
        cards_.clear();
        // Parts by their row and column; an empty cell where
        // none sits.
        std::map<std::pair<std::int32_t, std::int32_t>, const std::vector<std::string> *> at;
        std::int32_t rows_n = 0;
        std::int32_t cols_n = 0;
        for (const auto &f : rows)
        {
            if (f.size() < 13 || f[0] == "layer")
            {
                continue;
            }
            const std::int32_t r = to_int(f[2]);
            const std::int32_t c = to_int(f[3]);
            at[{r, c}] = &f;
            rows_n = std::max(rows_n, r + 1);
            cols_n = std::max(cols_n, c + 1);
        }
        for (std::int32_t r = 0; r < rows_n; ++r)
        {
            for (std::int32_t c = 0; c < cols_n; ++c)
            {
                const auto found = at.find({r, c});
                if (found == at.end())
                {
                    grid_->add(std::make_unique<sq::gui::Label>());
                    continue;
                }
                const auto &f = *found->second;
                const std::int32_t part = to_int(f[0]);
                auto card = std::make_unique<sq::gui::Card>(f[1], [this, part] { host_.open_part(part); });
                std::vector<std::string> lines{
                    std::format("HP {} of {} · PDC {} of {}", f[4], f[5], f[6], f[7]),
                    std::format("Encumbrance {}", f[8])};
                if (!f[9].empty())
                {
                    lines.push_back(f[9]);
                }
                if (!f[10].empty())
                {
                    lines.push_back(f[10]);
                }
                if (!f[12].empty())
                {
                    lines.push_back(f[12]);
                }
                card->set_lines(std::move(lines));
                cards_.push_back(card.get());
                grid_->add(std::move(card)).fill().grow_x();
            }
            grid_->row();
        }
        invalidate_layout();
    }

    void
    layout(Painter &painter, const Skin &skin) override
    {
        scroll_->set_bounds(8.0F, 8.0F, std::max(0.0F, width() - 16.0F), std::max(0.0F, height() - 16.0F));
        scroll_->validate_layout(painter, skin);
    }

    [[nodiscard]] std::vector<std::string>
    texts() const
    {
        std::vector<std::string> out;
        for (const sq::gui::Card *c : cards_)
        {
            std::string t = c->title();
            for (const std::string &l : c->lines())
            {
                t += "\n" + l;
            }
            out.push_back(std::move(t));
        }
        return out;
    }

private:
    SheetHost &host_;
    sq::gui::ScrollPane *scroll_ = nullptr;
    sq::gui::Table *grid_ = nullptr;
    std::vector<sq::gui::Card *> cards_;
    std::vector<std::vector<std::string>> shown_;
};

/// The character, social and action drawers (hud.md,
/// section 6) on squared's widgets
/// (player-ui-on-squared.md): a TabbedPane, its tabs along
/// the bottom, with Close beside them for one thumb
/// (Jesse, 2026-12-23: "tabs and x button need to be along
/// the bottom"). Text pages are SelectableTexts in scroll
/// panes, so nothing is cut and anything can be copied.
class DrawerView final : public sq::gui::Widget, public SheetHost
{
public:
    using Closed = void (*)(void *context) noexcept;
    using Acted = void (*)(
        void *context,
        std::int32_t key,
        std::int32_t slot) noexcept;
    using Changed = void (*)(void *context, std::int32_t tab) noexcept;
    using Send = void (*)(void *context, std::string_view line) noexcept;

    DrawerView(
        sq::app::ClipboardService *clipboard,
        void *context,
        Closed closed,
        Acted acted,
        Changed changed,
        Send send,
        MapPage::Draw map)
        : clipboard_(clipboard)
        , context_(context)
        , closed_(closed)
        , acted_(acted)
        , changed_(changed)
        , send_(send)
        , map_(std::move(map))
        , shared_(std::make_shared<Shared>(Shared{this}))
    {
        auto close = std::make_unique<sq::gui::Button>(
            "Close",
            [this] { closed_(context_); });
        close_ = &static_cast<sq::gui::Button &>(add_actor(std::move(close)));
    }

    ~DrawerView() override
    {
        shared_->view = nullptr;
    }
    DrawerView(const DrawerView &) = delete;
    DrawerView &operator=(const DrawerView &) = delete;
    DrawerView(DrawerView &&) = delete;
    DrawerView &operator=(DrawerView &&) = delete;

    /// Opens as `kind`, page `tab`, its pages made anew
    /// from `info`; the Inventory tab on `view` (0 Tree, 1
    /// List, 2 Hands, 3 Ground; -1 as it was).
    void
    open(Drawer kind, std::int32_t tab, const Info &info, std::int32_t view = -1)
    {
        if (tabs_ != nullptr)
        {
            static_cast<void>(remove_actor(*tabs_));
            tabs_ = nullptr;
        }
        texts_.clear();
        inventory_ = nullptr;
        body_ = nullptr;
        kind_ = kind;
        auto pane = std::make_unique<sq::gui::TabbedPane>();
        sq::gui::TabbedPane &tp = *pane;
        tabs_ = &static_cast<sq::gui::TabbedPane &>(add_actor(std::move(pane)));
        const auto text_page = [&](std::string title)
        {
            auto text = std::make_unique<sq::gui::SelectableText>();
            text->set_clipboard(clipboard_);
            texts_.emplace_back(title, text.get());
            auto scroll = std::make_unique<sq::gui::ScrollPane>();
            scroll->set_content(std::move(text));
            tp.add_tab(std::move(title), std::move(scroll));
        };
        if (kind == Drawer::character)
        {
            // The sheets' tabs (sheets.md, section 1), in the
            // order a fight needs them: what is on you, then
            // your body, then the rest.
            auto inv = std::make_unique<InventoryPage>(*this, clipboard_);
            inventory_ = inv.get();
            if (view >= 0)
            {
                last_view_ = static_cast<InventoryPage::View>(view);
            }
            tp.add_tab("Inventory", std::move(inv));
            auto body = std::make_unique<BodyPage>(*this);
            body_ = body.get();
            tp.add_tab("Body", std::move(body));
            for (const char *t : {"Conditions", "Stats", "Skills", "Traits"})
            {
                text_page(t);
            }
        }
        else if (kind == Drawer::social)
        {
            text_page("Log");
            tp.add_tab("Map", std::make_unique<MapPage>(map_));
            text_page("Quests");
        }
        else
        {
            auto list = std::make_unique<sq::gui::LinearLayout>();
            sq::gui::LinearLayout &l = *list;
            make_actions(l, info);
            auto scroll = std::make_unique<sq::gui::ScrollPane>();
            scroll->set_content(std::move(list));
            tp.add_tab("Actions", std::move(scroll));
        }
        refresh(info);
        if (inventory_ != nullptr)
        {
            inventory_->show(last_view_);
        }
        tp.select(static_cast<std::size_t>(std::max(tab, 0)));
        tp.set_on_change(
            [](void *self, sq::gui::TabbedPane & /*p*/, std::size_t i) noexcept
            {
                auto &d = *static_cast<DrawerView *>(self);
                d.changed_(d.context_, static_cast<std::int32_t>(i));
            },
            this);
        invalidate_layout();
    }

    /// Closed: the Ground view stops asking for its cell.
    void
    closing()
    {
        if (inventory_ != nullptr)
        {
            last_view_ = inventory_->view();
            if (last_view_ == InventoryPage::View::ground)
            {
                send("transfer_off");
            }
        }
    }

    /// The pages, and any sheet asked for, from `info` again.
    void
    refresh(const Info &info)
    {
        if (inventory_ != nullptr)
        {
            inventory_->refresh(info);
        }
        if (body_ != nullptr)
        {
            body_->refresh(info);
        }
        refresh_sheets(info);
        for (auto &[title, text] : texts_)
        {
            std::string out;
            const auto add = [&out](std::string_view line)
            {
                if (!out.empty())
                {
                    out += '\n';
                }
                out += line;
            };
            if (title == "Log")
            {
                for (const auto &row : info.rows("log"))
                {
                    if (!row.empty())
                    {
                        add(row[0]);
                    }
                }
                if (out.empty())
                {
                    out = "Nothing has happened yet.";
                }
            }
            else if (title == "Quests")
            {
                out = "No quests yet: they come with the agent sprints.";
            }
            else if (title == "Conditions")
            {
                // Pools as numbers (Jesse: "i always wanted
                // numbers"), then each condition, what it does
                // and for how long (sheets.md, section 8).
                for (const auto &f : info.rows("pools"))
                {
                    if (f.size() >= 3)
                    {
                        add(std::format("{} {} of {}", f[0], f[1], f[2]));
                    }
                }
                // Each part's HP and PDC, with its injuries.
                add("");
                for (const auto &f : info.rows("body"))
                {
                    if (f.size() >= 13 && f[0] != "layer")
                    {
                        add(std::format(
                            "{}: HP {} of {}, PDC {} of {}{}{}",
                            f[1], f[4], f[5], f[6], f[7],
                            f[10].empty() ? "" : ", " + f[10],
                            f[12].empty() ? "" : ", " + f[12]));
                    }
                }
                bool any = false;
                for (const auto &f : info.rows("conditions"))
                {
                    if (f.size() >= 4)
                    {
                        if (!any)
                        {
                            add("");
                        }
                        any = true;
                        add(std::format("{}{}: {} ({})", f[0], to_int(f[1]) > 1 ? " x" + f[1] : "", f[2], f[3]));
                    }
                }
                if (!any)
                {
                    add("");
                    add("No conditions.");
                }
            }
            else if (title == "Stats")
            {
                for (const auto &f : info.rows("stats"))
                {
                    if (f.size() >= 4)
                    {
                        add(std::format("{} {} ({}), potential {}", f[0], f[1], f[2], f[3]));
                    }
                }
                if (!info.rows("derived").empty())
                {
                    add("");
                }
                for (const auto &f : info.rows("derived"))
                {
                    if (f.size() >= 2)
                    {
                        add(f[0] + ": " + f[1]);
                    }
                }
            }
            else if (title == "Skills")
            {
                for (const auto &f : info.rows("skills"))
                {
                    if (f.size() >= 3)
                    {
                        add(std::format("{} {} · {}", f[0], f[1], f[2]));
                    }
                }
                if (out.empty())
                {
                    out = "No skills yet.";
                }
            }
            else if (title == "Traits")
            {
                for (const auto &f : info.rows("traits"))
                {
                    if (f.size() >= 2)
                    {
                        add(f[0] + ": " + f[1]);
                    }
                }
                if (out.empty())
                {
                    out = "No traits.";
                }
            }
            if (text->text() != out)
            {
                text->set_text(std::move(out));
            }
        }
    }

    // SheetHost: what the pages ask.
    void
    send(std::string_view line) override
    {
        send_(context_, line);
    }

    void
    open_item(std::int64_t item) override
    {
        want_ = Want::card;
        want_item_ = item;
        send(std::format("item {}", item));
    }

    void
    open_rules(std::int64_t holder, std::int32_t slot, std::string name) override
    {
        // A pocket's rules (sheets.md, section 3): what goes
        // first (priority), the kinds it takes or refuses,
        // and whether best fit may fill it at all.
        sheet_presses_.clear();
        auto sheet = std::make_unique<sq::gui::Sheet>();
        sheet->set_title("Rules for " + name);
        auto &b = sheet->body();
        const auto field = [&](std::string_view label, std::string text, sq::gui::TextField *&out)
        {
            b.add(std::make_unique<sq::gui::Label>(std::string(label))).fill_x();
            b.row();
            auto f = std::make_unique<sq::gui::TextField>(std::move(text));
            f->set_clipboard(clipboard_);
            out = f.get();
            b.add(std::move(f)).fill_x().grow_x();
            b.row();
        };
        field("Priority (higher fills first)", "0", rule_priority_);
        field("Only these kinds (commas, empty: any)", "", rule_allow_);
        field("Never these kinds (commas)", "", rule_block_);
        sheet_action(*sheet, rule_save, "Save");
        sheet_action(*sheet, rule_manual, "Save, by hand only");
        sheet_close(*sheet);
        sheet->set_on_run(&DrawerView::sheet_ran, this);
        rule_holder_ = holder;
        rule_slot_ = slot;
        put_sheet(std::move(sheet), false);
    }

    void
    open_part(std::int32_t part) override
    {
        const auto &rows = shown_info_ != nullptr ? shown_info_->rows("body") : no_rows;
        std::string title = "Body part";
        std::string text;
        std::vector<std::pair<std::string, std::int64_t>> layers;
        for (const auto &f : rows)
        {
            if (f.size() >= 13 && f[0] != "layer" && to_int(f[0]) == part)
            {
                title = f[1];
                text = std::format("HP {} of {} · PDC {} of {} · encumbrance {}", f[4], f[5], f[6], f[7], f[8]);
                if (!f[9].empty())
                {
                    text += "\nHolds " + f[9];
                }
                if (!f[10].empty())
                {
                    text += "\n" + f[10];
                }
                text += "\nInjuries: " + (f[12].empty() ? std::string("none") : f[12]);
                if (f[11].empty())
                {
                    text += "\nNothing worn here.";
                }
            }
            if (f.size() >= 4 && f[0] == "layer" && to_int(f[1]) == part)
            {
                layers.emplace_back(f[3], to_i64(f[2]));
            }
        }
        sheet_presses_.clear();
        auto sheet = std::make_unique<sq::gui::Sheet>();
        sheet->set_title(title);
        auto list = std::make_unique<sq::gui::LinearLayout>();
        list->set_spacing(6.0F);
        auto words = std::make_unique<sq::gui::SelectableText>();
        words->set_clipboard(clipboard_);
        words->set_text(text);
        list->add(std::move(words));
        // Each layer, outermost first: a tap opens its item's
        // card.
        for (const auto &[label, item] : layers)
        {
            list->add(sheet_button(
                label,
                [this, item]
                {
                    next_step();
                    open_item(item);
                }));
        }
        auto scroll = std::make_unique<sq::gui::ScrollPane>();
        scroll->set_content(std::move(list));
        sheet->body().add(std::move(scroll)).fill().grow();
        sheet_close(*sheet);
        put_sheet(std::move(sheet), false);
    }

    void
    ask_loadout_name(std::int32_t index, std::string name) override
    {
        sheet_presses_.clear();
        auto sheet = std::make_unique<sq::gui::Sheet>();
        sheet->set_title(index < 0 ? "Save what you hold as" : "Rename " + name + " to");
        auto f = std::make_unique<sq::gui::TextField>(name);
        f->set_clipboard(clipboard_);
        sheet->body().add(std::move(f)).fill_x().grow_x();
        sheet_action(*sheet, index < 0 ? loadout_save : loadout_rename, index < 0 ? "Save" : "Rename");
        sheet_close(*sheet, "Cancel");
        sheet->set_on_run(&DrawerView::sheet_ran, this);
        loadout_index_ = index;
        put_sheet(std::move(sheet), false);
    }

    [[nodiscard]] sq::gui::TabbedPane *
    tabs() const
    {
        return tabs_;
    }
    [[nodiscard]] const sq::gui::Button &
    close_button() const
    {
        return *close_;
    }
    [[nodiscard]] InventoryPage *
    inventory() const
    {
        return inventory_;
    }
    [[nodiscard]] const std::vector<std::pair<std::string, sq::gui::SelectableText *>> &
    pages() const
    {
        return texts_;
    }
    [[nodiscard]] BodyPage *
    body() const
    {
        return body_;
    }
    /// The sheet open now (tests read and press it).
    [[nodiscard]] sq::gui::Sheet *
    sheet() const
    {
        return sheet_;
    }
    /// The open sheet's buttons, as they read (tests).
    [[nodiscard]] std::vector<std::string>
    sheet_buttons() const
    {
        std::vector<std::string> out;
        if (sheet_ != nullptr)
        {
            for (const auto &[text, on, run] : sheet_presses_)
            {
                out.push_back(on ? text : "(off) " + text);
            }
        }
        return out;
    }
    /// Press the open sheet's button whose words start with
    /// `label`, as a finger would (tests); false if none.
    bool
    press_sheet(std::string_view label)
    {
        if (sheet_ == nullptr)
        {
            return false;
        }
        for (const auto &[text, on, run] : sheet_presses_)
        {
            if (on && text.starts_with(label))
            {
                const auto go = run; // the press may close the sheet
                go();
                return true;
            }
        }
        return false;
    }

    void
    layout(Painter &painter, const Skin &skin) override
    {
        // Close at the bottom right, as tall as the tabs;
        // the pages and their tabs in the rest.
        const Size c = close_->preferred_size(painter, skin);
        const float cw = std::max(c.width + 24.0F, 120.0F);
        if (tabs_ != nullptr)
        {
            tabs_->set_bounds(0.0F, 0.0F, width() - cw, height());
            tabs_->validate_layout(painter, skin);
        }
        float ch = std::max(c.height, 48.0F);
        if (tabs_ != nullptr && tabs_->tab_count() > 0)
        {
            ch = std::max(ch, tabs_->tab_bounds(0).height);
        }
        close_->set_bounds(width() - cw, height() - ch, cw, ch);
        close_->validate_layout(painter, skin);
    }

    void
    paint(Painter &p, const Skin &s, float x, float y) const override
    {
        p.fill_rectangle(Rectangle{x, y, width(), height()}, s.surface);
    }

private:
    enum class Want : std::uint8_t
    {
        none,
        card,
        move,
    };

    // The sheets' action ids.
    static constexpr std::uint32_t move_to = 1;
    static constexpr std::uint32_t rule_save = 2;
    static constexpr std::uint32_t rule_manual = 3;
    static constexpr std::uint32_t loadout_save = 4;
    static constexpr std::uint32_t loadout_rename = 5;

    /// What a sheet's closing is told: the drawer while it
    /// lives, which sheet, and whether the model hears of it.
    struct Shared
    {
        DrawerView *view = nullptr;
    };
    struct Token
    {
        std::shared_ptr<Shared> shared;
        std::uint32_t generation = 0;
        bool tells = false;
    };

    /// A button of the sheet being made, kept so tests can
    /// press it.
    std::unique_ptr<sq::gui::Button>
    sheet_button(std::string text, std::function<void()> run, bool on = true)
    {
        sheet_presses_.emplace_back(text, on, run);
        auto b = std::make_unique<sq::gui::Button>(std::move(text), std::move(run));
        b->set_enabled(on);
        b->set_shrink_text(true);
        return b;
    }
    /// A sheet action, kept so tests can press it.
    void
    sheet_action(sq::gui::Sheet &sheet, std::uint32_t id, std::string label)
    {
        sheet.add_action(id, label);
        sheet_presses_.emplace_back(
            label,
            true,
            [this, id]
            {
                if (sheet_ != nullptr)
                {
                    static_cast<void>(sheet_->run(id));
                }
            });
    }
    void
    sheet_close(sq::gui::Sheet &sheet, std::string label = "Close")
    {
        sheet.add_close(label);
        sheet_presses_.emplace_back(
            label,
            true,
            [this]
            {
                if (sheet_ != nullptr)
                {
                    sheet_->close();
                }
            });
    }

    /// Open `sheet` in place of any open now; `tells`: its
    /// closing tells the model ("close"), as an item card's
    /// does.
    void
    put_sheet(std::unique_ptr<sq::gui::Sheet> sheet, bool tells)
    {
        if (sheet_ != nullptr)
        {
            if (token_ != nullptr)
            {
                token_->tells = false;
            }
            sheet_->close();
            sheet_ = nullptr;
        }
        ++generation_;
        auto token = std::make_unique<Token>(Token{shared_, generation_, tells});
        Token *raw = token.get();
        sheet_ = sq::gui::Sheet::open(std::move(sheet), *this, &DrawerView::sheet_closed, raw);
        if (sheet_ != nullptr)
        {
            token_ = token.release(); // freed by sheet_closed
        }
        else
        {
            token_ = nullptr;
        }
    }

    /// The sheet open now leads to the next one: its closing
    /// tells the model nothing.
    void
    next_step()
    {
        if (token_ != nullptr)
        {
            token_->tells = false;
        }
    }

    static void
    sheet_closed(void *context) noexcept
    {
        const std::unique_ptr<Token> token(static_cast<Token *>(context));
        DrawerView *v = token->shared->view;
        if (v == nullptr)
        {
            return;
        }
        if (token->generation == v->generation_)
        {
            v->sheet_ = nullptr;
            v->token_ = nullptr;
        }
        if (token->tells)
        {
            v->send("close");
        }
    }

    static void
    sheet_ran(void *self, sq::gui::Sheet &sheet, std::uint32_t id)
    {
        auto &v = *static_cast<DrawerView *>(self);
        const auto text_of_field = [](sq::gui::TextField *f)
        {
            std::string s = f != nullptr ? f->text() : std::string();
            std::erase(s, ' ');
            std::erase(s, '\t');
            return s.empty() ? std::string("-") : s;
        };
        switch (id)
        {
            case move_to:
                v.next_step();
                v.want_ = Want::move;
                v.send(std::format("move {}", v.want_item_));
                return;
            case rule_save:
            case rule_manual:
            {
                std::string pr = text_of_field(v.rule_priority_);
                if (pr == "-")
                {
                    pr = "0";
                }
                v.send(std::format(
                    "rule {} {} {} {} {} {}",
                    v.rule_holder_,
                    v.rule_slot_,
                    to_int(pr),
                    id == rule_manual ? 1 : 0,
                    text_of_field(v.rule_allow_),
                    text_of_field(v.rule_block_)));
                return;
            }
            case loadout_save:
            case loadout_rename:
            {
                std::string name = sheet.field() != nullptr ? sheet.field()->text() : std::string();
                std::ranges::replace(name, '\t', ' ');
                std::ranges::replace(name, '\n', ' ');
                if (name.empty())
                {
                    name = "Loadout";
                }
                if (id == loadout_save)
                {
                    v.send("loadout_save " + name);
                }
                else
                {
                    v.send(std::format("loadout_rename {} {}", v.loadout_index_, name));
                }
                return;
            }
            default:
                return;
        }
    }

    [[nodiscard]] static std::string
    action_text(const std::vector<std::string> &f)
    {
        if (at_or_empty(f, 2) == "1")
        {
            return std::format("{} · {} AP", at_or_empty(f, 0), at_or_empty(f, 1));
        }
        return std::format("{} · {}", at_or_empty(f, 0), at_or_empty(f, 3));
    }

    /// The item card or its Move to list, once the model has
    /// sent what was asked for (sheets.md, section 6).
    void
    refresh_sheets(const Info &info)
    {
        shown_info_ = &info;
        if (want_ == Want::none)
        {
            return;
        }
        const auto &card = info.rows("card");
        if (card.empty() || card[0].size() < 5 || to_i64(card[0][3]) != want_item_)
        {
            return;
        }
        const auto &head = card[0];
        if (want_ == Want::card && head[4] == "0")
        {
            want_ = Want::none;
            sheet_presses_.clear();
            auto sheet = std::make_unique<sq::gui::Sheet>();
            sheet->set_title(head[0]);
            auto list = std::make_unique<sq::gui::LinearLayout>();
            list->set_spacing(6.0F);
            std::string text = head[2];
            for (std::size_t i = 1; i < card.size(); ++i)
            {
                if (card[i].size() >= 2 && card[i][0] == "line")
                {
                    text += (text.empty() ? "" : "\n") + card[i][1];
                }
            }
            auto words = std::make_unique<sq::gui::SelectableText>();
            words->set_clipboard(clipboard_);
            words->set_text(std::move(text));
            list->add(std::move(words));
            const auto &acts = info.rows("card_do");
            for (std::size_t k = 0; k < acts.size(); ++k)
            {
                list->add(sheet_button(
                    action_text(acts[k]),
                    [this, k]
                    {
                        send(std::format("do {}", k));
                        if (sheet_ != nullptr)
                        {
                            sheet_->close();
                        }
                    },
                    at_or_empty(acts[k], 2) == "1"));
            }
            auto scroll = std::make_unique<sq::gui::ScrollPane>();
            scroll->set_content(std::move(list));
            sheet->body().add(std::move(scroll)).fill().grow();
            sheet_action(*sheet, move_to, "Move to…");
            sheet_close(*sheet);
            sheet->set_on_run(&DrawerView::sheet_ran, this);
            put_sheet(std::move(sheet), true);
        }
        else if (want_ == Want::move && head[4] == "1" && info.has("move_to"))
        {
            want_ = Want::none;
            sheet_presses_.clear();
            auto sheet = std::make_unique<sq::gui::Sheet>();
            sheet->set_title("Move " + head[0] + " to");
            auto list = std::make_unique<sq::gui::LinearLayout>();
            list->set_spacing(6.0F);
            const auto &spots = info.rows("move_to");
            for (std::size_t k = 0; k < spots.size(); ++k)
            {
                std::string label = action_text(spots[k]);
                if (at_or_empty(spots[k], 2) == "1" && !at_or_empty(spots[k], 4).empty())
                {
                    label += " · " + spots[k][4];
                }
                list->add(sheet_button(
                    std::move(label),
                    [this, k]
                    {
                        send(std::format("move_do {}", k));
                        if (sheet_ != nullptr)
                        {
                            sheet_->close();
                        }
                    },
                    at_or_empty(spots[k], 2) == "1"));
            }
            if (spots.empty())
            {
                list->add(std::make_unique<sq::gui::Label>("Nowhere to move it."));
            }
            auto scroll = std::make_unique<sq::gui::ScrollPane>();
            scroll->set_content(std::move(list));
            sheet->body().add(std::move(scroll)).fill().grow();
            sheet_close(*sheet);
            put_sheet(std::move(sheet), true);
        }
    }

    void
    make_actions(sq::gui::LinearLayout &l, const Info &info)
    {
        // Each binding of the mode, done as its key would do
        // it when tapped (hud.md, section 7).
        static constexpr std::array<std::string_view, 5> names{
            "Key 1", "Key 2", "Key 3", "Settings key", "Action key"};
        static constexpr std::array<std::string_view, 9> slots{
            "tap", "N", "NE", "E", "SE", "S", "SW", "W", "NW"};
        for (const auto &f : info.rows("keys"))
        {
            if (f.size() < 3)
            {
                continue;
            }
            const std::int32_t key = to_int(f[0]);
            const std::int32_t slot = to_int(f[1]);
            if (slot == 0 && key >= 3)
            {
                continue; // the menu keys' taps open menus
            }
            const auto k = static_cast<std::size_t>(key);
            const auto sl = static_cast<std::size_t>(slot);
            l.add(std::make_unique<sq::gui::Button>(
                std::format(
                    "{}  ({} {})",
                    f[2],
                    k < names.size() ? names[k] : "?",
                    sl < slots.size() ? slots[sl] : "?"),
                [this, key, slot] { acted_(context_, key, slot); }));
        }
        const auto &mode = info.rows("mode");
        if (!mode.empty() && mode[0].size() > 1)
        {
            l.add(std::make_unique<sq::gui::Label>("Mode: " + mode[0][1]));
        }
    }

    sq::app::ClipboardService *clipboard_;
    void *context_;
    Closed closed_;
    Acted acted_;
    Changed changed_;
    Send send_;
    MapPage::Draw map_;
    Drawer kind_ = Drawer::closed;
    sq::gui::TabbedPane *tabs_ = nullptr;
    sq::gui::Button *close_ = nullptr;
    std::vector<std::pair<std::string, sq::gui::SelectableText *>> texts_;
    InventoryPage *inventory_ = nullptr;
    BodyPage *body_ = nullptr;
    InventoryPage::View last_view_ = InventoryPage::View::tree;
    const Info *shown_info_ = nullptr;
    std::shared_ptr<Shared> shared_;
    sq::gui::Sheet *sheet_ = nullptr;
    Token *token_ = nullptr;
    std::uint32_t generation_ = 0;
    Want want_ = Want::none;
    std::int64_t want_item_ = 0;
    std::int64_t rule_holder_ = 0;
    std::int32_t rule_slot_ = 0;
    sq::gui::TextField *rule_priority_ = nullptr;
    sq::gui::TextField *rule_allow_ = nullptr;
    sq::gui::TextField *rule_block_ = nullptr;
    std::int32_t loadout_index_ = -1;
    std::vector<std::tuple<std::string, bool, std::function<void()>>> sheet_presses_;
};

/// A thing's small picture: its map sprite drawn larger,
/// else its glyph (hud.md, section 5), by the play view.
class ThingPicture final : public sq::gui::Drawable
{
public:
    using Draw = std::function<void(Painter &, Rectangle)>;
    explicit ThingPicture(Draw draw)
        : draw_(std::move(draw))
    {
    }
    [[nodiscard]] Size
    minimum_size() const noexcept override
    {
        return {};
    }
    [[nodiscard]] sq::gui::Insets
    content_insets() const noexcept override
    {
        return {};
    }
    void
    draw(Painter &p, const Rectangle &r, Color /*tint*/) const override
    {
        draw_(p, r);
    }

private:
    Draw draw_;
};

/// The look pane (hud.md, section 5; CDDA's look list): a
/// tapped cell's things, each a squared Card, its name over
/// its description, wrapped whole; Close at the top right.
class DeathView;
/// The death view on the stage now (tests read it); null once
/// its pane closes.
DeathView *live_death = nullptr;

/// The death pane's body: the record (the model's "death"
/// rows) as selectable text in a scroll, then Export stats and
/// Title along the bottom, squared's widgets all.
class DeathView final : public sq::gui::Widget
{
public:
    explicit DeathView(sq::Stage &stage)
        : stage_(stage)
    {
        auto scroll = std::make_unique<sq::gui::ScrollPane>();
        auto text = std::make_unique<sq::gui::SelectableText>();
        text_ = text.get();
        scroll->set_content(std::move(text));
        scroll_ = &static_cast<sq::gui::ScrollPane &>(
            add_actor(std::move(scroll)));
        export_ = &static_cast<sq::gui::Button &>(add_actor(
            std::make_unique<sq::gui::Button>(
                "Export stats", [this] { choose_folder(); })));
        title_ = &static_cast<sq::gui::Button &>(add_actor(
            std::make_unique<sq::gui::Button>(
                "Title",
                [this]
                {
                    static_cast<void>(
                        stage_.telegraph().do_(keys::to_title));
                })));
    }

    [[nodiscard]] Size
    preferred_size(Painter & /*p*/, const Skin & /*s*/)
        const override
    {
        return {600.0F, 400.0F};
    }

    DeathView(const DeathView &) = delete;
    DeathView &
    operator=(const DeathView &)
        = delete;
    ~DeathView() override
    {
        if (live_death == this)
        {
            live_death = nullptr;
        }
    }

    [[nodiscard]] const std::string &
    text() const
    {
        return text_->text();
    }

    void
    act(double delta) override
    {
        Widget::act(delta);
        if (const auto shot
            = stage_.telegraph().snapshot(info_snapshot))
        {
            if (shot->sequence != info_.sequence)
            {
                info_.sequence = shot->sequence;
                parse_info_into(
                    info_.value,
                    std::string_view(
                        reinterpret_cast<const char *>(
                            shot->bytes.data()),
                        shot->bytes.size()));
                std::string all;
                for (const auto &row : info_.value.rows("death"))
                {
                    all += row.empty() ? std::string() : row[0];
                    all += '\n';
                }
                if (all != text_->text())
                {
                    text_->set_text(std::move(all));
                    invalidate_layout();
                }
            }
        }
    }

    void
    layout(Painter &painter, const Skin &skin) override
    {
        const Size e = export_->preferred_size(painter, skin);
        const float row = std::max(e.height, 48.0F);
        const float half = width() / 2.0F;
        scroll_->set_bounds(0.0F, 0.0F, width(), std::max(0.0F, height() - row));
        export_->set_bounds(0.0F, height() - row, half - 4.0F, row);
        title_->set_bounds(half + 4.0F, height() - row, half - 4.0F, row);
        for (sq::gui::Widget *w : {static_cast<sq::gui::Widget *>(scroll_),
                                   static_cast<sq::gui::Widget *>(export_),
                                   static_cast<sq::gui::Widget *>(title_)})
        {
            w->validate_layout(painter, skin);
        }
    }

private:
    void
    choose_folder()
    {
        sq::FileDialogOptions o;
        o.mode = sq::FileDialogMode::folder;
        o.title = "Export your stats to";
        o.chosen = [](void *c, std::string_view path) noexcept
        {
            if (!path.empty() && c != nullptr)
            {
                static_cast<void>(
                    static_cast<sq::Stage *>(c)->telegraph().do_(
                        keys::export_life, path));
            }
        };
        o.context = &stage_;
        static_cast<void>(sq::FileDialog::show(stage_, std::move(o)));
    }

    sq::Stage &stage_;
    Follow<Info> info_;
    sq::gui::ScrollPane *scroll_ = nullptr;
    sq::gui::SelectableText *text_ = nullptr;
    sq::gui::Button *export_ = nullptr;
    sq::gui::Button *title_ = nullptr;
};

std::unique_ptr<sq::gui::Widget>
make_death(sq::Stage &stage)
{
    auto view = std::make_unique<DeathView>(stage);
    live_death = view.get();
    return view;
}

/// The calendar pane's text: today, its part of the day, and
/// the week with today marked, from the info's date row.
[[nodiscard]] std::string
calendar_text(const Info &info)
{
    const auto &date = info.rows("date");
    if (date.empty() || date[0].size() < 2)
    {
        return "No game is running.";
    }
    std::int64_t turn = 0;
    std::from_chars(date[0][1].data(), date[0][1].data() + date[0][1].size(), turn);
    const std::int64_t day = turn / 86400 + 1;
    const std::int64_t hour = (turn % 86400) / 3600;
    const char *part = hour < 5    ? "night"
                       : hour < 12 ? "morning"
                       : hour < 17 ? "afternoon"
                       : hour < 21 ? "evening"
                                   : "night";
    const std::int64_t week = (day - 1) / 7 + 1;
    std::string out = std::format("Today: {}, {}.\nWeek {}:\n", date[0][0], part, week);
    for (std::int64_t d = (week - 1) * 7 + 1; d <= week * 7; ++d)
    {
        out += d == day ? std::format("[{}] ", d) : std::format("{} ", d);
    }
    out += "\n\nThe universe has no months yet, so weeks count from day 1. "
           "Events come with the agent sprints.";
    return out;
}

class CalendarView;
/// The calendar view on the stage now (tests read it).
CalendarView *live_calendar = nullptr;

/// The calendar pane's content: its text, selectable, in a
/// scroll, made again as the game's date changes.
class CalendarView final : public sq::gui::Widget
{
public:
    ~CalendarView() override
    {
        if (live_calendar == this)
        {
            live_calendar = nullptr;
        }
    }

    explicit CalendarView(sq::Stage &stage)
        : stage_(stage)
    {
        auto scroll = std::make_unique<sq::gui::ScrollPane>();
        auto text = std::make_unique<sq::gui::SelectableText>();
        text->set_clipboard(stage.clipboard());
        text_ = text.get();
        scroll->set_content(std::move(text));
        scroll_ = &static_cast<sq::gui::ScrollPane &>(add_actor(std::move(scroll)));
    }

    [[nodiscard]] Size
    preferred_size(Painter & /*p*/, const Skin & /*s*/) const override
    {
        return {520.0F, 220.0F};
    }

    void
    act(double delta) override
    {
        Widget::act(delta);
        if (const auto shot = stage_.telegraph().snapshot(info_snapshot))
        {
            if (shot->sequence != info_.sequence)
            {
                info_.sequence = shot->sequence;
                parse_info_into(
                    info_.value,
                    std::string_view(reinterpret_cast<const char *>(shot->bytes.data()), shot->bytes.size()));
                std::string t = calendar_text(info_.value);
                if (t != text_->text())
                {
                    text_->set_text(std::move(t));
                    invalidate_layout();
                }
            }
        }
    }

    void
    layout(Painter &painter, const Skin &skin) override
    {
        scroll_->set_bounds(0.0F, 0.0F, width(), height());
        scroll_->validate_layout(painter, skin);
    }

    /// What it shows (tests read it).
    [[nodiscard]] const std::string &
    text() const
    {
        return text_->text();
    }

private:
    sq::Stage &stage_;
    Follow<Info> info_;
    sq::gui::ScrollPane *scroll_ = nullptr;
    sq::gui::SelectableText *text_ = nullptr;
};

std::unique_ptr<sq::gui::Widget>
make_calendar(sq::Stage &stage)
{
    auto view = std::make_unique<CalendarView>(stage);
    live_calendar = view.get();
    return view;
}

class InspectView final : public sq::gui::Widget
{
public:
    using Closed = void (*)(void *context) noexcept;
    /// A card's action button: the thing's place * 16 + the
    /// action's.
    using Chose = void (*)(void *context, std::int64_t code) noexcept;
    /// A thing's picture from its "kind:id"; empty for none.
    using Picture = std::function<sq::gui::DrawablePtr(std::string_view)>;

    InspectView(void *context, Closed closed, Picture picture, Chose chose = nullptr)
        : context_(context)
        , closed_(closed)
        , chose_(chose)
        , picture_(std::move(picture))
    {
        title_ = &static_cast<sq::gui::Label &>(
            add_actor(std::make_unique<sq::gui::Label>("Look")));
        close_ = &static_cast<sq::gui::Button &>(add_actor(
            std::make_unique<sq::gui::Button>("Close", [this] { closed_(context_); })));
        auto scroll = std::make_unique<sq::gui::ScrollPane>();
        auto list = std::make_unique<sq::gui::LinearLayout>();
        list_ = list.get();
        scroll->set_content(std::move(list));
        scroll_ = &static_cast<sq::gui::ScrollPane &>(add_actor(std::move(scroll)));
    }

    /// The things of the inspect rows (the cell, then each
    /// thing: kind, name, description, id), made again only
    /// when they change.
    void
    show(const std::vector<std::vector<std::string>> &rows)
    {
        if (rows == shown_)
        {
            return;
        }
        shown_ = rows;
        while (list_->child_count() > 0)
        {
            static_cast<void>(list_->remove_actor(*list_->child_at(list_->child_count() - 1)));
        }
        cards_.clear();
        hooks_.clear();
        hooks_.reserve(rows.size());
        for (std::size_t i = 1; i < rows.size(); ++i)
        {
            const auto &f = rows[i];
            if (f.size() < 2)
            {
                continue;
            }
            auto card = std::make_unique<sq::gui::Card>(f[1]);
            // Its action buttons (Jesse, 2026-12-24: "One can
            // press the small bottons as shortcuts"), the fields
            // after the picture.
            if (f.size() > 4 && chose_ != nullptr)
            {
                card->set_actions(std::vector<std::string>(f.begin() + 4, f.end()));
                hooks_.push_back(Hook{this, static_cast<std::int64_t>(i - 1)});
                card->set_on_action(
                    [](void *h, std::size_t k) noexcept
                    {
                        const Hook &hook = *static_cast<Hook *>(h);
                        hook.view->chose_(hook.view->context_, hook.row * 16 + static_cast<std::int64_t>(k));
                    },
                    &hooks_.back());
            }
            if (f.size() > 2 && !f[2].empty())
            {
                card->set_lines({f[2]});
            }
            if (f.size() > 3 && !f[3].empty())
            {
                if (sq::gui::DrawablePtr pic = picture_(f[3]))
                {
                    card->set_picture(std::move(pic));
                }
            }
            cards_.push_back(card.get());
            list_->add(std::move(card));
        }
        invalidate_layout();
    }

    [[nodiscard]] const std::vector<sq::gui::Card *> &
    cards() const
    {
        return cards_;
    }

    void
    layout(Painter &painter, const Skin &skin) override
    {
        const Size c = close_->preferred_size(painter, skin);
        const float head = std::max(c.height, 48.0F);
        const float cw = std::max(c.width + 24.0F, 112.0F);
        title_->set_bounds(12.0F, 0.0F, width() - cw - 12.0F, head);
        close_->set_bounds(width() - cw, 0.0F, cw, head);
        scroll_->set_bounds(0.0F, head, width(), std::max(0.0F, height() - head));
        for (sq::gui::Widget *w : {static_cast<sq::gui::Widget *>(title_),
                                   static_cast<sq::gui::Widget *>(close_),
                                   static_cast<sq::gui::Widget *>(scroll_)})
        {
            w->validate_layout(painter, skin);
        }
    }

    void
    paint(Painter &p, const Skin &s, float x, float y) const override
    {
        p.fill_rectangle(Rectangle{x, y, width(), height()}, s.surface);
        p.stroke_rectangle(Rectangle{x, y, width(), height()}, s.border, 2.0F);
    }

private:
    struct Hook
    {
        InspectView *view;
        std::int64_t row;
    };

    void *context_;
    Closed closed_;
    Chose chose_ = nullptr;
    std::vector<Hook> hooks_;
    Picture picture_;
    sq::gui::Label *title_ = nullptr;
    sq::gui::Button *close_ = nullptr;
    sq::gui::ScrollPane *scroll_ = nullptr;
    sq::gui::LinearLayout *list_ = nullptr;
    std::vector<sq::gui::Card *> cards_;
    std::vector<std::vector<std::string>> shown_;
};

#if defined(SQGAME_CONSOLE)
class ConsoleView;
/// The console view on the stage now (tests read it).
ConsoleView *live_console = nullptr;

/// The console's view: its lines in a tui Screen as large as
/// the CellView holds, newest at the foot, long lines
/// wrapped; a text field and Run below (the screen's Close
/// under them).
class ConsoleView final : public sq::gui::Widget
{
public:
    explicit ConsoleView(sq::Stage &stage)
    {
        // The process's glyphs, made the first time (on the UI
        // thread), kept while screens come and go.
        static std::unique_ptr<sq::code::FontGlyphs> glyphs;
        if (glyphs == nullptr && stage.files() != nullptr)
        {
            glyphs = std::make_unique<sq::code::FontGlyphs>(
                *stage.files(),
                sq::code::FontFiles{
                    .regular = "fonts/JetBrainsMonoNL-Regular.ttf",
                    .bold = "fonts/JetBrainsMonoNL-Bold.ttf",
                    .symbols = {}});
        }
        auto cells = std::make_unique<sq::code::CellView>();
        cells->set_glyphs(glyphs.get(), std::max(1.0F, stage.pixels_per_unit()));
        cells->set_font_size(kept().console_font);
        cells->set_on_zoom(
            [](void *, float size) noexcept { kept().console_font = size; },
            nullptr);
        // A drag scrolls the older lines into view (Jesse,
        // 2026-12-24: "I cant scroll on the console").
        cells->set_on_scroll(
            [](void *self, int rows) noexcept { static_cast<ConsoleView *>(self)->scroll(rows); },
            this);
        cells_ = &static_cast<sq::code::CellView &>(add_actor(std::move(cells)));
        auto field = std::make_unique<sq::gui::TextField>();
        field->set_on_commit(
            [](void *self, sq::gui::TextField &) noexcept { static_cast<ConsoleView *>(self)->run(); },
            this);
        field_ = &static_cast<sq::gui::TextField &>(add_actor(std::move(field)));
        run_ = &static_cast<sq::gui::Button &>(add_actor(
            std::make_unique<sq::gui::Button>("Run", [this] { run(); })));
    }

    /// What it shows now, a line a row (tests read it).
    [[nodiscard]] std::string
    shown() const
    {
        std::string out;
        for (std::uint16_t r = 0; r < screen_.rows(); ++r)
        {
            for (const sq::term::Cell &c : screen_.row(r))
            {
                if (c.code != 0 && !c.flags.wide_tail)
                {
                    char buf[4];
                    const char32_t u = c.code;
                    std::size_t n = 0;
                    if (u < 0x80)
                    {
                        buf[n++] = static_cast<char>(u);
                    }
                    else
                    {
                        buf[n++] = '?';
                    }
                    out.append(buf, n);
                }
            }
            out += '\n';
        }
        return out;
    }
    [[nodiscard]] sq::gui::TextField &
    field()
    {
        return *field_;
    }
    /// Rows scrolled back from the newest (0: following them).
    [[nodiscard]] std::size_t
    scrolled_back() const
    {
        return back_;
    }
    /// `rows` rows further back (positive) or forward, as a
    /// drag does.
    void
    scroll(int rows)
    {
        const std::size_t most = wrapped_ > screen_.rows() ? wrapped_ - screen_.rows() : 0;
        const auto want = static_cast<std::int64_t>(back_) + rows;
        back_ = static_cast<std::size_t>(std::clamp<std::int64_t>(want, 0, static_cast<std::int64_t>(most)));
        redraw();
    }
    [[nodiscard]] std::uint16_t
    columns() const
    {
        return screen_.columns();
    }
    ~ConsoleView() override
    {
        if (live_console == this)
        {
            live_console = nullptr;
        }
    }

    void
    layout(Painter &painter, const Skin &skin) override
    {
        const Size b = run_->preferred_size(painter, skin);
        const float row = std::max(b.height, 48.0F);
        const float bw = std::max(b.width + 24.0F, 96.0F);
        cells_->set_bounds(0.0F, 0.0F, width(), std::max(0.0F, height() - row));
        field_->set_bounds(0.0F, height() - row, std::max(0.0F, width() - bw), row);
        run_->set_bounds(width() - bw, height() - row, bw, row);
        for (sq::gui::Widget *w : {static_cast<sq::gui::Widget *>(cells_),
                                   static_cast<sq::gui::Widget *>(field_),
                                   static_cast<sq::gui::Widget *>(run_)})
        {
            w->validate_layout(painter, skin);
        }
        redraw();
    }

    void
    act(double delta) override
    {
        Widget::act(delta);
        const sq::console::Console *c = kept().console;
        const std::size_t lines = c != nullptr ? c->lines().size() : 0;
        const std::uint64_t dropped = c != nullptr ? c->lines().dropped() : 0;
        if (lines != seen_lines_ || dropped != seen_dropped_
            || cells_->columns_that_fit() != screen_.columns()
            || cells_->rows_that_fit() != screen_.rows())
        {
            redraw();
        }
    }

    void
    paint(Painter &p, const Skin &s, float x, float y) const override
    {
        p.fill_rectangle(Rectangle{x, y, width(), height()}, s.surface);
    }

private:
    void
    run()
    {
        sq::console::Console *c = kept().console;
        const std::string line = field_->text();
        if (c == nullptr || line.empty())
        {
            return;
        }
        c->print("> " + line);
        c->run(line);
        field_->set_text("");
        back_ = 0; // a command run shows its answer
        redraw();
    }

    /// The Screen made again: as many columns and rows as fit,
    /// the newest lines at the foot.
    void
    redraw()
    {
        const std::uint16_t cols = cells_->columns_that_fit();
        const std::uint16_t rows = cells_->rows_that_fit();
        if (cols != screen_.columns() || rows != screen_.rows())
        {
            screen_.resize(cols, rows);
        }
        screen_.clear();
        const sq::console::Console *c = kept().console;
        seen_lines_ = c != nullptr ? c->lines().size() : 0;
        seen_dropped_ = c != nullptr ? c->lines().dropped() : 0;
        if (c != nullptr)
        {
            // Every line split into rows of `cols`, the last
            // `rows` of them drawn.
            std::vector<std::pair<std::string_view, sq::console::Level>> wrapped;
            for (const sq::console::Line line : c->lines())
            {
                std::string_view rest = line.text;
                do
                {
                    const std::size_t n = std::min<std::size_t>(rest.size(), cols);
                    wrapped.emplace_back(rest.substr(0, n), line.level);
                    rest.remove_prefix(n);
                } while (!rest.empty());
            }
            // Scrolled back: the view stays on the same lines
            // as new ones come, until it is dragged to the foot.
            if (back_ > 0 && wrapped.size() > wrapped_)
            {
                back_ += wrapped.size() - wrapped_;
            }
            wrapped_ = wrapped.size();
            const std::size_t most = wrapped.size() > rows ? wrapped.size() - rows : 0;
            back_ = std::min(back_, most);
            const std::size_t end = wrapped.size() - back_;
            const std::size_t from = end > rows ? end - rows : 0;
            for (std::size_t i = from; i < end; ++i)
            {
                sq::tui::Style style;
                if (wrapped[i].second == sq::console::Level::error)
                {
                    style.foreground = sq::tui::rgb(0xE65050);
                }
                else if (wrapped[i].second == sq::console::Level::warning)
                {
                    style.foreground = sq::tui::rgb(0xFFB02E);
                }
                screen_.put(0, static_cast<std::uint16_t>(i - from), wrapped[i].first, style);
            }
            if (back_ > 0 && rows > 1)
            {
                // The foot row says there is more below.
                std::string more = std::format("-- {} newer rows below: drag up --", back_);
                more.resize(std::min<std::size_t>(more.size(), cols), ' ');
                sq::tui::Style style;
                style.foreground = sq::tui::rgb(0x101216);
                style.background = sq::tui::rgb(0xFFB02E);
                screen_.put(0, static_cast<std::uint16_t>(rows - 1), std::string(cols, ' '), style);
                screen_.put(0, static_cast<std::uint16_t>(rows - 1), more, style);
            }
        }
        cells_->set_rows(
            {screen_.columns(),
             screen_.rows(),
             &screen_,
             [](const void *self, std::uint16_t r)
             { return static_cast<const sq::tui::Screen *>(self)->row(r); }});
    }

    sq::code::CellView *cells_ = nullptr;
    sq::gui::TextField *field_ = nullptr;
    sq::gui::Button *run_ = nullptr;
    /// rows scrolled back from the newest; wrapped rows in all
    std::size_t back_ = 0;
    std::size_t wrapped_ = 0;
    sq::tui::Screen screen_{1, 1};
    std::size_t seen_lines_ = 0;
    std::uint64_t seen_dropped_ = 0;
};

std::unique_ptr<sq::gui::Widget>
make_console(sq::Stage &stage)
{
    auto view = std::make_unique<ConsoleView>(stage);
    live_console = view.get();
    return view;
}
#endif

class PlayView;
/// The play view on the stage now (tests read it).
PlayView *live_play = nullptr;

class PlayView;
void
controls_gone();

/// A squared control of the HUD as play.json's own node (`hud.pad`,
/// `hud.key1` and the rest, docs/plans/hud-layout.md step 4): the control
/// fills the node; the play view sets it up as it did its own.
template<typename Control>
class HudControl final : public sq::gui::Widget
{
public:
    HudControl(sq::gui::Widget *&slot, Size size)
        : slot_(slot)
        , size_(size)
    {
        control_ = &static_cast<Control &>(add_actor(std::make_unique<Control>()));
        slot_ = this;
    }
    ~HudControl() override
    {
        if (slot_ == this)
        {
            slot_ = nullptr;
            controls_gone();
        }
    }
    HudControl(const HudControl &) = delete;
    HudControl &
    operator=(const HudControl &) = delete;

    [[nodiscard]] Control &
    control()
    {
        return *control_;
    }
    [[nodiscard]] Size
    preferred_size(Painter & /*p*/, const Skin & /*s*/) const override
    {
        return size_;
    }
    void
    layout(Painter &p, const Skin &s) override
    {
        control_->set_bounds(0.0F, 0.0F, width(), height());
        control_->validate_layout(p, s);
    }
    /// The control's taps only: while it is hidden (key 1 under the attack
    /// window) its place is whatever lies under it.
    [[nodiscard]] sq::gui::Actor *
    hit(float x, float y, bool require_touchable) noexcept override
    {
        sq::gui::Actor *found = Widget::hit(x, y, require_touchable);
        return found == this ? nullptr : found;
    }

private:
    sq::gui::Widget *&slot_;
    Size size_;
    Control *control_ = nullptr;
};

/// The HUD parts that are play.json's own nodes (docs/plans/hud-layout.md):
/// the play view draws and takes taps for a part only while no node has it.
struct HudNodes
{
    sq::gui::Widget *status = nullptr;
    sq::gui::Widget *clock = nullptr;
    sq::gui::Widget *minimap = nullptr;
    sq::gui::Widget *social_tab = nullptr;
    sq::gui::Widget *character_tab = nullptr;
    sq::gui::Widget *cards = nullptr;
    /// The pad and the five swipe keys (key 1 to 3, Settings, the Action
    /// pane): HudControl nodes, the play view's controls in them.
    sq::gui::Widget *pad = nullptr;
    std::array<sq::gui::Widget *, 5> keys{};
    /// `hud.over`, the top layer: the play view's look pane and attack
    /// window move into it, so they open over the HUD nodes.
    sq::gui::Widget *over = nullptr;
    /// `hud.log`: the play view's newest log lines, in the node's text.
    sq::gui::Widget *log = nullptr;

    /// The node that has `p`, or none.
    [[nodiscard]] sq::gui::Widget *
    of(Part p) const
    {
        switch (p)
        {
        case Part::status:
            return status;
        case Part::compass:
            return clock;
        case Part::minimap:
            return minimap;
        case Part::social_tab:
            return social_tab;
        case Part::character_tab:
            return character_tab;
        case Part::pad:
            return pad;
        case Part::log:
            return log;
        case Part::key1:
            return keys[0];
        case Part::key2:
            return keys[1];
        case Part::key3:
            return keys[2];
        case Part::settings_key:
            return keys[3];
        case Part::action_key:
            return keys[4];
        default:
            return nullptr;
        }
    }
    /// Every node, for what they all do (hidden under a drawer, mirrored).
    [[nodiscard]] std::array<sq::gui::Widget *, 13>
    all() const
    {
        return {status, clock, minimap, social_tab, character_tab, cards, pad, keys[0], keys[1], keys[2], keys[3], keys[4], log};
    }
};
HudNodes hud_nodes;

/// Where `node` is in `view`'s own units (both in play.json's stack).
[[nodiscard]] Rectangle
rect_in(const sq::gui::Actor &node, const sq::gui::Actor &view)
{
    const auto at = [](const sq::gui::Actor &a)
    {
        float x = 0.0F;
        float y = 0.0F;
        for (const sq::gui::Actor *c = &a; c != nullptr; c = c->parent())
        {
            x += c->x();
            y += c->y();
        }
        return std::pair{x, y};
    };
    const auto [nx, ny] = at(node);
    const auto [vx, vy] = at(view);
    return Rectangle{nx - vx, ny - vy, node.width(), node.height()};
}

/// The wielded item's card and the armour card (Jesse,
/// 2026-12-24: "Wielded items (like weapons) should put a
/// little window like the inspect window on the screen" and
/// "a small card like the wielded items but for armor and it
/// should all of them"): squared Cards stacked under the
/// status, under the look pane when it opens ("Its ok if the
/// insoect window covers it"). A tap on the armour card opens
/// the armour pane.
class HudCards final : public sq::gui::Widget
{
public:
    using Picture = std::function<sq::gui::DrawablePtr(std::string_view)>;

    HudCards(sq::Stage &stage, Picture picture, std::function<void()> wielded_tap)
        : stage_(stage)
        , picture_(std::move(picture))
        , wielded_tap_(std::move(wielded_tap))
    {
    }

    /// The cards from the info's "wielded" and "armour" rows,
    /// made again when they change.
    void
    show(const std::vector<std::vector<std::string>> &wielded,
         const std::vector<std::vector<std::string>> &armour)
    {
        if (wielded == wielded_ && armour == armour_)
        {
            return;
        }
        wielded_ = wielded;
        armour_ = armour;
        while (child_count() > 0)
        {
            static_cast<void>(remove_actor(*child_at(child_count() - 1)));
        }
        cards_.clear();
        for (const auto &f : wielded)
        {
            if (f.empty())
            {
                continue;
            }
            // A tap: the Hands view, each hand's grip and its
            // buttons (sheets.md, section 4).
            auto card = std::make_unique<sq::gui::Card>(f[0], [this] { wielded_tap_(); });
            card->set_lines(std::vector<std::string>(f.begin() + std::min<std::ptrdiff_t>(2, static_cast<std::ptrdiff_t>(f.size())), f.end()));
            if (f.size() > 1)
            {
                if (sq::gui::DrawablePtr pic = picture_(f[1]))
                {
                    card->set_picture(std::move(pic), 48.0F);
                }
            }
            cards_.push_back(card.get());
            add_actor(std::move(card));
        }
        if (!armour.empty())
        {
            // Every piece worn: its SDC, DR and ER.
            std::vector<std::string> lines;
            for (const auto &f : armour)
            {
                if (f.size() < 6)
                {
                    continue;
                }
                std::string l = f[0];
                for (std::size_t i = 3; i < 6; ++i)
                {
                    if (!f[i].empty())
                    {
                        l += "; " + f[i];
                    }
                }
                lines.push_back(std::move(l));
            }
            auto card = std::make_unique<sq::gui::Card>(
                "Armour",
                [this] { static_cast<void>(open_layout(stage_, "armour")); });
            card->set_lines(std::move(lines));
            cards_.push_back(card.get());
            add_actor(std::move(card));
        }
        invalidate_layout();
    }

    /// The cards at the HUD's card width (a scroll pane's content).
    [[nodiscard]] Size
    preferred_size(Painter &painter, const Skin &skin) const override
    {
        return {card_width, wanted_height(painter, skin, card_width)};
    }

    static constexpr float card_width = 340.0F;

    /// Its cards' heights stacked at `w`.
    [[nodiscard]] float
    wanted_height(Painter &painter, const Skin &skin, float w) const
    {
        float h = 0.0F;
        for (const sq::gui::Card *c : cards_)
        {
            h += c->height_for_width(painter, skin, w) + 6.0F;
        }
        return h;
    }

    void
    layout(Painter &painter, const Skin &skin) override
    {
        float y = 0.0F;
        for (sq::gui::Card *c : cards_)
        {
            const float h = c->height_for_width(painter, skin, width());
            c->set_bounds(0.0F, y, width(), h);
            c->validate_layout(painter, skin);
            y += h + 6.0F;
        }
    }

    [[nodiscard]] const std::vector<sq::gui::Card *> &
    cards() const
    {
        return cards_;
    }

private:
    sq::Stage &stage_;
    Picture picture_;
    std::function<void()> wielded_tap_;
    std::vector<sq::gui::Card *> cards_;
    std::vector<std::vector<std::string>> wielded_;
    std::vector<std::vector<std::string>> armour_;
};

class ArmourView;
/// The armour view on the stage now (tests read it).
ArmourView *live_armour = nullptr;

/// The armour pane's content: a card a piece worn, outermost
/// first as the info lists them; a tap on a card shows its
/// details (every DR and ER, what it covers, coverage,
/// encumbrance, its description), as CDDA's armour screen
/// does, and a second tap folds it again.
class ArmourView final : public sq::gui::Widget
{
public:
    ~ArmourView() override
    {
        if (live_armour == this)
        {
            live_armour = nullptr;
        }
    }

    explicit ArmourView(sq::Stage &stage)
        : stage_(stage)
    {
        auto scroll = std::make_unique<sq::gui::ScrollPane>();
        auto list = std::make_unique<sq::gui::LinearLayout>();
        list_ = list.get();
        scroll->set_content(std::move(list));
        scroll_ = &static_cast<sq::gui::ScrollPane &>(add_actor(std::move(scroll)));
    }

    [[nodiscard]] Size
    preferred_size(Painter & /*p*/, const Skin & /*s*/) const override
    {
        return {560.0F, 400.0F};
    }

    void
    act(double delta) override
    {
        Widget::act(delta);
        if (const auto shot = stage_.telegraph().snapshot(info_snapshot))
        {
            if (shot->sequence != info_.sequence)
            {
                info_.sequence = shot->sequence;
                parse_info_into(
                    info_.value,
                    std::string_view(reinterpret_cast<const char *>(shot->bytes.data()), shot->bytes.size()));
                fill();
            }
        }
    }

    void
    layout(Painter &painter, const Skin &skin) override
    {
        scroll_->set_bounds(0.0F, 0.0F, width(), height());
        scroll_->validate_layout(painter, skin);
    }

    /// Each card's title and lines (tests read them).
    [[nodiscard]] std::vector<std::string>
    texts() const
    {
        std::vector<std::string> out;
        for (const sq::gui::Card *c : cards_)
        {
            std::string t = c->title();
            for (const std::string &l : c->lines())
            {
                t += "\n" + l;
            }
            out.push_back(std::move(t));
        }
        return out;
    }

    /// Tap card `i`, as a finger would (tests).
    void
    tap(std::size_t i)
    {
        toggle(i);
    }

private:
    void
    fill()
    {
        const auto &rows = info_.value.rows("armour");
        if (rows == shown_ && !cards_.empty())
        {
            return;
        }
        shown_ = rows;
        open_.resize(rows.size(), false);
        while (list_->child_count() > 0)
        {
            static_cast<void>(list_->remove_actor(*list_->child_at(list_->child_count() - 1)));
        }
        cards_.clear();
        if (rows.empty())
        {
            auto card = std::make_unique<sq::gui::Card>("No armour worn.");
            cards_.push_back(card.get());
            list_->add(std::move(card));
            invalidate_layout();
            return;
        }
        for (std::size_t i = 0; i < rows.size(); ++i)
        {
            auto card = std::make_unique<sq::gui::Card>(
                rows[i].empty() ? std::string() : rows[i][0],
                [this, i] { toggle(i); });
            cards_.push_back(card.get());
            list_->add(std::move(card));
            set_lines(i);
        }
        invalidate_layout();
    }

    void
    set_lines(std::size_t i)
    {
        if (i >= cards_.size() || i >= shown_.size())
        {
            return;
        }
        const auto &f = shown_[i];
        std::vector<std::string> lines;
        // Folded: the layer, SDC, DR and ER above zero;
        // open: the layer, SDC, every DR and ER, then the rest.
        const std::array<std::size_t, 4> folded{2, 3, 4, 5};
        const std::array<std::size_t, 8> open{2, 3, 6, 7, 8, 9, 10, 11};
        const auto take = [&](std::size_t k)
        {
            if (k < f.size() && !f[k].empty())
            {
                lines.push_back(f[k]);
            }
        };
        if (i < open_.size() && open_[i])
        {
            for (const std::size_t k : open)
            {
                take(k);
            }
        }
        else
        {
            for (const std::size_t k : folded)
            {
                take(k);
            }
            lines.push_back("Tap for details");
        }
        cards_[i]->set_lines(std::move(lines));
        invalidate_layout();
    }

    void
    toggle(std::size_t i)
    {
        if (i < open_.size())
        {
            open_[i] = !open_[i];
            set_lines(i);
        }
    }

    sq::Stage &stage_;
    Follow<Info> info_;
    sq::gui::ScrollPane *scroll_ = nullptr;
    sq::gui::LinearLayout *list_ = nullptr;
    std::vector<sq::gui::Card *> cards_;
    std::vector<std::vector<std::string>> shown_;
    std::vector<bool> open_;
};

/// The attack window (Jesse, 2026-12-24): over the interact
/// key, spilling left into the open space, never over the pad
/// ("We dont want to cover the wait button as that is a
/// tactical choice"). One button an attack, from the model's
/// "#attacks" rows: a tap throws it at the target square at
/// once ("Tap the attack"). Close goes back to the move pad.
class AttackWindow final : public sq::gui::Widget
{
public:
    explicit AttackWindow(sq::Stage &stage)
        : stage_(stage)
    {
        auto scroll = std::make_unique<sq::gui::ScrollPane>();
        auto list = std::make_unique<sq::gui::LinearLayout>();
        list_ = list.get();
        scroll->set_content(std::move(list));
        scroll_ = &static_cast<sq::gui::ScrollPane &>(add_actor(std::move(scroll)));
        hint_ = &static_cast<sq::gui::Label &>(add_actor(std::make_unique<sq::gui::Label>("")));
        hint_->set_overflow(sq::gui::TextOverflow::wrap);
        // Arrange: order and hide the lines (Jesse, 2026-12-24:
        // "Attacks and stances can be rearranged and hidden").
        arrange_ = &static_cast<sq::gui::Button &>(add_actor(std::make_unique<sq::gui::Button>(
            "Arrange",
            [this]
            {
                arranging_ = !arranging_;
                arrange_->set_text(arranging_ ? "Done" : "Arrange");
                rebuild();
            })));
        // Close: back to the move pad (Jesse's play, 2026-12-24:
        // "there is no way to close the attack context menu";
        // it read "Move").
        move_ = &static_cast<sq::gui::Button &>(add_actor(std::make_unique<sq::gui::Button>(
            "Close",
            [this] { static_cast<void>(stage_.telegraph().do_(keys::aim_off)); })));
    }

    /// The lines from the info: label, action points, 1 when
    /// it can be thrown, why not, 1 when hidden, its key; made
    /// again when they change.
    void
    show(const std::vector<std::vector<std::string>> &rows, std::string_view kind)
    {
        if (rows == shown_ && kind == kind_)
        {
            return;
        }
        shown_ = rows;
        kind_ = std::string(kind);
        hint_->set_text(kind == "inspect" ? "Look: the pad moves the square"
                        : kind == "peek"  ? "Peek: press a way on the pad"
                        : arranging_      ? "Order and hide the lines"
                                          : "Aim with the pad, tap an attack");
        arrange_->set_visible(kind == "attack");
        rebuild();
    }

    /// How tall its buttons want to be at `width`.
    [[nodiscard]] float
    wanted_height(Painter &painter, const Skin &skin, float w) const
    {
        const float row = std::max(move_->preferred_size(painter, skin).height, 48.0F);
        float h = row + 8.0F + hint_->height_for_width(painter, skin, w - 8.0F) + 4.0F;
        h += list_->height_for_width(painter, skin, w - 8.0F);
        return h + 16.0F;
    }

    void
    layout(Painter &painter, const Skin &skin) override
    {
        const float row = std::max(move_->preferred_size(painter, skin).height, 48.0F);
        const float head = hint_->height_for_width(painter, skin, width() - 8.0F);
        hint_->set_bounds(4.0F, 4.0F, width() - 8.0F, head);
        scroll_->set_bounds(4.0F, head + 8.0F, width() - 8.0F, std::max(0.0F, height() - row - head - 16.0F));
        const float half = (width() - 12.0F) * 0.5F;
        if (arrange_->visible())
        {
            arrange_->set_bounds(4.0F, height() - row - 4.0F, half, row);
            move_->set_bounds(8.0F + half, height() - row - 4.0F, half, row);
        }
        else
        {
            move_->set_bounds(4.0F, height() - row - 4.0F, width() - 8.0F, row);
        }
        for (sq::gui::Widget *w : {static_cast<sq::gui::Widget *>(hint_), static_cast<sq::gui::Widget *>(scroll_),
                                   static_cast<sq::gui::Widget *>(arrange_), static_cast<sq::gui::Widget *>(move_)})
        {
            w->validate_layout(painter, skin);
        }
    }

    void
    paint(Painter &p, const Skin &s, float x, float y) const override
    {
        p.fill_rectangle(Rectangle{x, y, width(), height()}, s.surface);
        p.stroke_rectangle(Rectangle{x, y, width(), height()}, s.border, 2.0F);
    }

    /// Arranging now (tests).
    [[nodiscard]] bool
    arranging() const
    {
        return arranging_;
    }

    /// Tap Arrange (or Done), as a finger would (tests).
    void
    toggle_arrange()
    {
        arranging_ = !arranging_;
        arrange_->set_text(arranging_ ? "Done" : "Arrange");
        rebuild();
    }

private:
    /// The list made again: a button a shown line (a tap
    /// throws it), or, arranging, every line with Up, Down and
    /// Hide or Show.
    void
    rebuild()
    {
        while (list_->child_count() > 0)
        {
            static_cast<void>(list_->remove_actor(*list_->child_at(list_->child_count() - 1)));
        }
        buttons_.clear();
        hint_->set_text(kind_ == "inspect" ? "Look: the pad moves the square"
                        : kind_ == "peek"  ? "Peek: press a way on the pad"
                        : arranging_       ? "Order and hide the lines"
                                           : "Aim with the pad, tap an attack");
        const auto send = [this](std::string_view what, const std::string &key)
        {
            const std::string line = std::string(what) + "\t" + key;
            static_cast<void>(stage_.telegraph().do_(keys::attack_arrange, std::string_view(line)));
        };
        for (std::size_t i = 0; i < shown_.size(); ++i)
        {
            const auto &f = shown_[i];
            if (f.empty())
            {
                continue;
            }
            const bool hidden = f.size() > 4 && f[4] == "1";
            const std::string key = f.size() > 5 ? f[5] : f[0];
            if (arranging_)
            {
                auto row = std::make_unique<sq::gui::LinearLayout>(sq::gui::Direction::horizontal);
                auto name = std::make_unique<sq::gui::Label>(hidden ? f[0] + " (hidden)" : f[0]);
                name->set_overflow(sq::gui::TextOverflow::wrap);
                row->add(std::move(name), 1.0F);
                row->add(std::make_unique<sq::gui::Button>("Up", [send, key] { send("up", key); }));
                row->add(std::make_unique<sq::gui::Button>("Down", [send, key] { send("down", key); }));
                row->add(std::make_unique<sq::gui::Button>(
                    hidden ? "Show" : "Hide",
                    [send, key, hidden] { send(hidden ? "show" : "hide", key); }));
                list_->add(std::move(row));
                continue;
            }
            if (hidden)
            {
                continue;
            }
            std::string text = f[0];
            if (f.size() > 1 && f[1] != "0")
            {
                text += "  " + f[1] + " AP";
            }
            if (f.size() > 3 && !f[3].empty())
            {
                text += " (" + f[3] + ")";
            }
            auto b = std::make_unique<sq::gui::Button>(
                std::move(text),
                [this, i] {
                    static_cast<void>(stage_.telegraph().do_(keys::attack_pick, static_cast<std::int64_t>(i)));
                });
            // Too long for the window: drawn smaller, and a long
            // press shows all of it (Jesse's play, 2026-12-24:
            // "the text should resize and become smaller or it
            // should allow me to long press to see the full text").
            b->set_shrink_text(true);
            b->set_tooltip(b->text());
            // A blocked attack shows plain; a tap still says why
            // (hud.md, section 6).
            if (f.size() > 2 && f[2] != "1")
            {
                b->set_style("plain");
            }
            buttons_.push_back(b.get());
            list_->add(std::move(b));
        }
        invalidate_layout();
    }

public:
/// Each button's text (tests read them).
    [[nodiscard]] std::vector<std::string>
    texts() const
    {
        std::vector<std::string> out;
        for (const sq::gui::Button *b : buttons_)
        {
            out.push_back(b->text());
        }
        return out;
    }

private:
    sq::Stage &stage_;
    sq::gui::ScrollPane *scroll_ = nullptr;
    sq::gui::LinearLayout *list_ = nullptr;
    sq::gui::Button *move_ = nullptr;
    sq::gui::Button *arrange_ = nullptr;
    sq::gui::Label *hint_ = nullptr;
    std::vector<sq::gui::Button *> buttons_;
    std::vector<std::vector<std::string>> shown_;
    std::string kind_;
    bool arranging_ = false;
};

/// The map and the HUD over it: one widget, so one-handed
/// gestures are read in one place.
class PlayView final : public sq::gui::Widget
{
public:
    explicit PlayView(sq::Stage &stage)
        : stage_(stage)
    {
        TelegraphUi &t = stage.telegraph();
        for (const sq::messaging::Name n :
             {keys::playing.name(),
              keys::message.name(),
              keys::message_seq.name(),
              keys::screen.name(),
              keys::screen_seq.name(),
              keys::console.name(),
              keys::console_seq.name()})
        {
            static_cast<void>(t.bind({n, 0}));
        }
        toast_.seen
            = t.value(keys::message_seq).value_or(0);
        screen_seen_
            = t.value(keys::screen_seq).value_or(0);
        stage.pinch_zoom(false);
        live_play = this;
        if (art().tileset() == nullptr)
        {
            art().load(stage.files());
        }
        make_controls();
        if (hud_nodes.over != nullptr)
        {
            use_over(hud_nodes.over);
        }
    }

    ~PlayView() override
    {
        stage_.pinch_zoom(true);
        if (live_play == this)
        {
            live_play = nullptr;
        }
        // The pane and the window go with this view, out of hud.over.
        if (over_ != nullptr)
        {
            for (sq::gui::Widget *w : std::array<sq::gui::Widget *, 2>{inspect_, attack_})
            {
                if (w != nullptr && w->parent() == over_)
                {
                    static_cast<void>(over_->remove_actor(*w));
                }
            }
        }
    }

    PlayView(const PlayView &) = delete;
    PlayView &
    operator=(const PlayView &) = delete;

    [[nodiscard]] Size
    preferred_size(Painter & /*p*/, const Skin & /*s*/)
        const override
    {
        return {1280.0F, 720.0F};
    }

    void
    layout(Painter &painter, const Skin &skin) override
    {
        Widget::layout(painter, skin);
        place();
        fit_log(painter, skin);
        place_attack(painter, skin);
        place_cards(painter, skin);
        send_window();
    }

    void
    act(double delta) override;

    void
    paint(Painter &p, const Skin &s, float x, float y)
        const override;

    bool
    pointer_event(const PointerEvent &e) override;

    bool
    pinch(const sq::gui::PinchEvent &e) override;

    [[nodiscard]] bool
    keeps_fingers(float x, float y) const override
    {
        // Two thumbs: the pad and a key at once.
        const Part p = part_at(x, y);
        return p != Part::map && p != Part::none;
    }

    // For tests: what it shows.
    [[nodiscard]] const View &
    view() const
    {
        return view_.value;
    }
    [[nodiscard]] const Info &
    info() const
    {
        return info_.value;
    }
    [[nodiscard]] Rectangle
    rect_of(Part p) const;
    [[nodiscard]] float
    cell_size() const
    {
        return cell_;
    }
    [[nodiscard]] Drawer
    drawer() const
    {
        return drawer_;
    }
    [[nodiscard]] const std::string &
    log_text() const
    {
        return log_->text();
    }
    [[nodiscard]] const std::string &
    key_tap(std::size_t k) const
    {
        return keys_[k]->label(-1);
    }
    [[nodiscard]] const DrawerView &
    drawer_view() const
    {
        return *drawer_view_;
    }
    [[nodiscard]] DrawerView &
    drawer_view()
    {
        return *drawer_view_;
    }
    /// Open screen `s` as the model would (tests).
    void
    open_screen_for_test(std::string_view s)
    {
        open_screen(s);
    }
    /// Open screen `s`: the HUD's own nodes' taps.
    void
    open_named(std::string_view s)
    {
        open_screen(s);
    }
    [[nodiscard]] const InspectView &
    inspect_view() const
    {
        return *inspect_;
    }
    [[nodiscard]] const AttackWindow &
    attack_window() const
    {
        return *attack_;
    }
    [[nodiscard]] const HudCards &
    hud_cards() const
    {
        return *cards_;
    }
    /// Where a window cell is drawn (its top left),
    /// locally.
    [[nodiscard]] std::pair<float, float>
    cell_at(std::int32_t wx, std::int32_t wy) const;

private:
    struct Touch
    {
        std::int64_t id = -1;
        Part part = Part::none;
        float x0 = 0.0F;
        float y0 = 0.0F;
        float x = 0.0F;
        float y = 0.0F;
        Clock::time_point at{};
        bool moved = false;
        bool held = false;
    };

    void
    place();
    void
    make_controls();
    void
    make_rest();
    void
    configure_pad(sq::gui::Joystick &pad);
    void
    configure_key(sq::gui::SwipeKey &key, std::size_t k);
    void
    configure_log(sq::gui::SelectableText &log);
    void
    place_controls();
    void
    fit_log(Painter &painter, const Skin &skin);
    void
    place_attack(Painter &painter, const Skin &skin);
    void
    place_cards(Painter &painter, const Skin &skin);
    void
    label_controls();
    static void
    on_step(void *self, int direction, bool repeat) noexcept;
    static void
    on_pad_tap(void *self) noexcept;
    static void
    on_pad_hold(void *self) noexcept;

public:
    /// Settings' Quit to title, shown while opened from play:
    /// off the Settings screen, then to the title.
    static void
    quit_from_settings(void *context) noexcept;

private:
    static void
    on_key(void *hook, int direction) noexcept;
    static void
    on_log_tap(
        void *self,
        sq::gui::SelectableText &text,
        std::size_t offset) noexcept;
    void
    send_window();
    [[nodiscard]] Part
    part_at(float x, float y) const;
    void
    released(Touch &t);
    void
    open_screen(std::string_view s);
    void
    tap_map(float x, float y);
    void
    draw_map(Painter &p, float ox, float oy) const;
    void
    draw_cell_thing(
        Painter &p,
        std::string_view kind,
        std::uint32_t number,
        const Rectangle &r,
        Color tint,
        std::uint8_t mask,
        std::uint32_t hash) const;
    void
    draw_hud(Painter &p, float ox, float oy) const;
    void
    draw_window_map(Painter &p, Rectangle r) const;

public:
    /// The minimap in `r` (hud.minimap draws it with this).
    void
    draw_minimap(Painter &p, Rectangle r) const;
    /// A thing's tile picture (the HUD cards' node).
    [[nodiscard]] sq::gui::DrawablePtr
    picture_for(std::string_view kind_id) const
    {
        return picture_of(kind_id);
    }
    /// The HUD cards shown: the view's own, or play.json's `hud.cards`.
    void
    use_cards(HudCards *cards);
    /// The pad and keys: play.json's nodes' where it has them, else its own.
    void
    sync_controls();
    /// The layer the look pane and the attack window live in: play.json's
    /// `hud.over`, over every HUD node, or (none) this view.
    void
    use_over(sq::gui::Widget *over);

private:
    [[nodiscard]] sq::gui::DrawablePtr
    picture_of(std::string_view kind_id) const;
    [[nodiscard]] std::string
    label(std::int32_t key, std::int32_t slot) const;
    [[nodiscard]] std::pair<std::int32_t, std::int32_t>
    self_at() const;

    sq::Stage &stage_;
    Follow<View> view_;
    Follow<Info> info_;
    Follow<Names> names_;
    Toast toast_;
    std::int64_t screen_seen_ = 0;
    /// Frame intervals for the measurements, each 600 frames
    /// (player-ui-on-squared.md, step 4), in microseconds.
#if defined(SQGAME_CONSOLE)
    /// the last "#time" line written to the dev log
    std::uint64_t times_logged_ = 0;
    std::int64_t frames_timed_ = 0;
    std::int64_t frames_us_ = 0;
    std::int64_t worst_frame_us_ = 0;
    std::int64_t slow_frames_ = 0;
#endif
    bool seen_playing_ = false;
    std::array<Touch, 4> touches_{};
    // The controls and the log's last lines are squared's
    // widgets, children of this one
    // (player-ui-on-squared.md): the pad a Joystick in pad
    // mode, the five keys SwipeKeys, the log a
    // SelectableText (wraps, never cut, hold to copy).
    struct KeyHook
    {
        PlayView *view = nullptr;
        std::int32_t key = 0;
    };
    sq::gui::Joystick *pad_ = nullptr;
    sq::gui::Joystick *own_pad_ = nullptr;
    sq::gui::Widget *over_ = nullptr;  ///< hud.over while the pane and window live there
    sq::gui::SelectableText *own_log_ = nullptr;
    bool log_tapped_ = false;  ///< opens the log on the next frame (on_log_tap)  ///< its own, hidden while play.json has hud.log  ///< its own, hidden while play.json has hud.pad
    std::array<sq::gui::SwipeKey *, 5> keys_{};
    std::array<sq::gui::SwipeKey *, 5> own_keys_{};  ///< its own, hidden while play.json has them
    std::array<KeyHook, 5> key_hooks_{};
    sq::gui::SelectableText *log_ = nullptr;
    /// the log's last three lines, before fit_log
    std::vector<std::string> log_rows_;
    std::string log_text_;
    bool log_fitted_ = false;
    Rectangle log_box_{};
    DrawerView *drawer_view_ = nullptr;
    InspectView *inspect_ = nullptr;
    AttackWindow *attack_ = nullptr;
    HudCards *cards_ = nullptr;
    HudCards *own_cards_ = nullptr;  ///< its own, hidden while play.json has hud.cards
    /// the view a held pad's last step was sent from
    std::uint64_t step_view_ = 0;
    bool pad_running_ = false;
    // The layout.
    std::array<Rectangle, 17> rects_{};
    float cell_ = 48.0F;
    std::int32_t zoom_ = 2;
    float pan_x_ = 0.0F;
    float pan_y_ = 0.0F;
    std::int32_t sent_w_ = 0;
    std::int32_t sent_h_ = 0;
    // Overlays.
    Drawer drawer_ = Drawer::closed;
    std::int32_t tab_ = 0;
    // Tweens: a moved being slides 100 ms (bubble-view.md
    // 6).
    // Kept in vectors whose storage stays from turn to turn,
    // so a turn's view allocates nothing (Jesse's phone log,
    // 2026-12-25: about 20 KB a turn, when turns pass each
    // frame).
    struct Slide
    {
        WorldId id = 0;
        std::int32_t dx = 0;
        std::int32_t dy = 0;
        Clock::time_point at{};
    };
    std::vector<Slide> slides_;
    /// where each being stood in the last view
    std::vector<std::pair<WorldId, std::pair<std::int32_t, std::int32_t>>> stood_;
    /// the view being read, swapped with view_'s when read
    View next_view_;
    /// A cell's tileset target ("terrain:<full id>"),
    /// built here at each draw so the storage is kept.
    mutable std::string target_;

    [[nodiscard]] const Slide *
    slide_of(WorldId id) const
    {
        for (const Slide &sl : slides_)
        {
            if (sl.id == id)
            {
                return &sl;
            }
        }
        return nullptr;
    }
};

constexpr std::array<float, 5>
    zoom_cells{24.0F, 32.0F, 48.0F, 64.0F, 96.0F};

std::unique_ptr<sq::gui::Widget>
make_play(sq::Stage &stage)
{
    return std::make_unique<PlayView>(stage);
}

void
controls_gone()
{
    if (live_play != nullptr)
    {
        live_play->sync_controls();
    }
}

/// A HUD part of play.json, over the map: its panel, its Labels, and a tap
/// that opens `screen` (docs/plans/hud-layout.md, step 2). Its values come
/// from the play view each frame; a Label's text is set only when it changes.
class HudPart : public sq::gui::Widget
{
public:
    HudPart(sq::gui::Widget *&slot, std::string_view screen, std::size_t lines, std::size_t columns)
        : slot_(slot)
        , screen_(screen)
    {
        auto table = std::make_unique<sq::gui::Table>();
        table_ = table.get();
        labels_.reserve(lines);
        for (std::size_t i = 0; i < lines; ++i)
        {
            if (i > 0 && i % columns == 0)
            {
                table_->row();
            }
            auto label = std::make_unique<sq::gui::Label>();
            labels_.push_back(label.get());
            table_->add(std::move(label)).pad(sq::gui::Insets{.left = 6.0F, .top = 2.0F, .right = 6.0F, .bottom = 2.0F});
        }
        texts_.resize(lines);
        add_actor(std::move(table));
        slot_ = this;
    }
    ~HudPart() override
    {
        if (slot_ == this)
        {
            slot_ = nullptr;
        }
    }
    HudPart(const HudPart &) = delete;
    HudPart &
    operator=(const HudPart &) = delete;

    [[nodiscard]] Size
    preferred_size(Painter &p, const Skin &s) const override
    {
        const Size t = table_->preferred_size(p, s);
        const Size least = least_size();
        return {std::max(least.width, t.width + 16.0F + extra_width()),
                std::max(least.height, t.height + 12.0F)};
    }

    void
    layout(Painter &p, const Skin &s) override
    {
        table_->set_bounds(8.0F, 6.0F, std::max(0.0F, width() - 16.0F - extra_width()), std::max(0.0F, height() - 12.0F));
        table_->validate_layout(p, s);
    }

    void
    paint(Painter &p, const Skin & /*s*/, float x, float y) const override
    {
        panel(p, Rectangle{x, y, width(), height()}, alpha());
        paint_extra(p, x, y);
    }

    bool
    pointer_event(const PointerEvent &e) override
    {
        if (e.action == PointerAction::up && live_play != nullptr)
        {
            live_play->open_named(screen_);
        }
        return true;
    }

    void
    act(double delta) override
    {
        Widget::act(delta);
        if (live_play != nullptr)
        {
            update(*live_play);
        }
    }

protected:
    /// Line `i`'s text, and whether it warns (red), each set only when it
    /// changed; a line with no text is hidden.
    void
    show(std::size_t i, std::string_view text, bool danger)
    {
        if (texts_[i] != text)
        {
            texts_[i].assign(text);
            labels_[i]->set_text(text);
            labels_[i]->set_visible(!text.empty());
            invalidate_layout();
        }
        const std::uint32_t bit = 1U << i;
        if (danger != ((dangers_ & bit) != 0U))
        {
            dangers_ ^= bit;
            labels_[i]->set_style(danger ? "danger" : "default");
        }
    }
    virtual void
    update(const PlayView &play)
        = 0;
    [[nodiscard]] virtual float
    extra_width() const
    {
        return 0.0F;
    }
    /// At least this big, whatever its text (a tab's thumb-sized strip).
    [[nodiscard]] virtual Size
    least_size() const
    {
        return {};
    }
    [[nodiscard]] virtual std::uint8_t
    alpha() const
    {
        return 170;
    }
    virtual void
    paint_extra(Painter & /*p*/, float /*x*/, float /*y*/) const
    {
    }

private:
    sq::gui::Widget *&slot_;
    std::string_view screen_;
    sq::gui::Table *table_ = nullptr;
    std::vector<sq::gui::Label *> labels_;
    std::vector<std::string> texts_;
    std::uint32_t dangers_ = 0;
};

/// The status, play.json's `hud.status`: the pools as numbers, current of
/// full, in two columns (Jesse, 2026-12-24: "HP, stamina, etc should be in
/// numbers. Takes less room."), a pool at a third or less in red ("Red for
/// danger"), and the light gem, brighter in light. A tap opens the
/// conditions (sheets.md, section 8).
class HudStatus final : public HudPart
{
public:
    HudStatus()
        : HudPart(hud_nodes.status, "conditions", 5, 2)
    {
    }

private:
    void
    update(const PlayView &play) override
    {
        const View &v = play.view();
        const std::array<std::pair<std::string_view, std::array<std::int32_t, 2>>, 5> pools{{
            {"HP", v.hud.hp},
            {"PDC", v.hud.pdc},
            {"Stamina", v.hud.stamina},
            {"Focus", v.hud.focus},
            {"Energy", v.hud.energy},
        }};
        std::array<char, 40> line{};
        for (std::size_t i = 0; i < pools.size(); ++i)
        {
            const auto &[name, pool] = pools[i];
            if (pool[1] <= 0)
            {
                show(i, {}, false);
                continue;
            }
            const auto end = std::format_to_n(line.data(), line.size() - 1, "{} {}/{}", name, pool[0], pool[1]).out;
            show(i, std::string_view(line.data(), static_cast<std::size_t>(end - line.data())), pool[0] * 3 <= pool[1]);
        }
        light_ = v.hud.light;
    }
    [[nodiscard]] float
    extra_width() const override
    {
        return 40.0F;
    }
    void
    paint_extra(Painter &p, float x, float y) const override
    {
        const auto g = static_cast<std::uint8_t>(std::clamp<std::int32_t>(40 + light_, 40, 255));
        p.fill_rectangle(Rectangle{x + width() - 40.0F, y + 10.0F, 28.0F, 28.0F},
                         Color::from_rgba8(g, g, static_cast<std::uint8_t>(g / 2), 255));
    }

    std::int32_t light_ = 0;
};

/// The clock, play.json's `hud.clock`: the date, and the action points left
/// this turn under it (Jesse, 2026-12-24: "Ap should be displayed, maybe
/// under the clock"), debt in red. A tap opens the calendar (Jesse,
/// 2026-12-24).
class HudClock final : public HudPart
{
public:
    HudClock()
        : HudPart(hud_nodes.clock, "calendar", 2, 1)
    {
    }

private:
    void
    update(const PlayView &play) override
    {
        const auto &date = play.info().rows("date");
        show(0, date.empty() || date[0].empty() ? std::string_view("-") : std::string_view(date[0][0]), false);
        const auto &h = play.view().hud;
        std::array<char, 48> ap{};
        const auto end = h.debt > 0 ? std::format_to_n(ap.data(), ap.size() - 1, "AP -{} of {}", h.debt, h.budget).out
                                    : std::format_to_n(ap.data(), ap.size() - 1, "AP {} of {}", h.points, h.budget).out;
        show(1, std::string_view(ap.data(), static_cast<std::size_t>(end - ap.data())), h.debt > 0);
    }
};

/// A drawer tab, play.json's `hud.social_tab` or `hud.character_tab`: "S"
/// or "C" on a strip at the screen's edge; a tap opens its drawer.
class HudTab final : public HudPart
{
public:
    HudTab(sq::gui::Widget *&slot, std::string_view screen, std::string_view letter)
        : HudPart(slot, screen, 1, 1)
        , letter_(letter)
    {
    }

private:
    void
    update(const PlayView & /*play*/) override
    {
        show(0, letter_, false);
    }
    [[nodiscard]] Size
    least_size() const override
    {
        return {40.0F, 160.0F};
    }
    [[nodiscard]] std::uint8_t
    alpha() const override
    {
        return 140;
    }

    std::string_view letter_;
};

/// The minimap, play.json's `hud.minimap`: what the window holds, a dot a
/// cell (between the Settings and Action pane keys, Jesse, 2026-12-23); a
/// tap opens the map.
class HudMinimap final : public HudPart
{
public:
    HudMinimap()
        : HudPart(hud_nodes.minimap, "map", 0, 1)
    {
    }

private:
    void
    update(const PlayView & /*play*/) override
    {
    }
    [[nodiscard]] Size
    least_size() const override
    {
        return {160.0F, 120.0F};
    }
    [[nodiscard]] std::uint8_t
    alpha() const override
    {
        return 200;
    }
    void
    paint_extra(Painter &p, float x, float y) const override
    {
        if (live_play != nullptr)
        {
            live_play->draw_minimap(p, Rectangle{x, y, width(), height()});
        }
    }
};

/// The wielded and armour cards, play.json's `hud.cards`: the play view's
/// HudCards, in the layout's place (under the status).
/// `hud.log`, the log's newest lines (docs/plans/hud-layout.md step 5): a
/// squared SelectableText that the play view fills and sizes as it did its
/// own; at least 300 by 120, taller when the newest line alone needs it.
class HudLog final : public sq::gui::Widget
{
public:
    HudLog()
    {
        text_ = &static_cast<sq::gui::SelectableText &>(add_actor(std::make_unique<sq::gui::SelectableText>()));
        hud_nodes.log = this;
    }
    ~HudLog() override
    {
        if (hud_nodes.log == this)
        {
            hud_nodes.log = nullptr;
            controls_gone();
        }
    }
    HudLog(const HudLog &) = delete;
    HudLog &
    operator=(const HudLog &) = delete;

    static constexpr float least_height = 120.0F;

    [[nodiscard]] sq::gui::SelectableText &
    text()
    {
        return *text_;
    }
    [[nodiscard]] Size
    preferred_size(Painter & /*p*/, const Skin & /*s*/) const override
    {
        return {300.0F, std::max(least_height, text_->height())};
    }
    void
    layout(Painter &p, const Skin &s) override
    {
        // The play view sizes the text (fit_log); laid out here too, as a
        // tap on it is read in its layout.
        text_->validate_layout(p, s);
    }
    [[nodiscard]] sq::gui::Actor *
    hit(float x, float y, bool require_touchable) noexcept override
    {
        sq::gui::Actor *found = Widget::hit(x, y, require_touchable);
        return found == this ? nullptr : found;
    }

private:
    sq::gui::SelectableText *text_ = nullptr;
};

/// `hud.over`, play.json's top layer (docs/plans/hud-layout.md step 4):
/// the play view's look pane and attack window move into it, so they open
/// over the HUD nodes as they did over the view's own parts. Its own space
/// takes no touch.
class HudOver final : public sq::gui::Widget
{
public:
    HudOver()
    {
        hud_nodes.over = this;
        if (live_play != nullptr)
        {
            live_play->use_over(this);
        }
    }
    ~HudOver() override
    {
        if (hud_nodes.over == this)
        {
            hud_nodes.over = nullptr;
            if (live_play != nullptr)
            {
                live_play->use_over(nullptr);
            }
        }
    }
    HudOver(const HudOver &) = delete;
    HudOver &
    operator=(const HudOver &) = delete;

    [[nodiscard]] Size
    preferred_size(Painter & /*p*/, const Skin & /*s*/) const override
    {
        return {0.0F, 0.0F};
    }
    void
    layout(Painter & /*p*/, const Skin & /*s*/) override
    {
        // The play view places what lives here.
    }
    [[nodiscard]] sq::gui::Actor *
    hit(float x, float y, bool require_touchable) noexcept override
    {
        sq::gui::Actor *found = Widget::hit(x, y, require_touchable);
        return found == this ? nullptr : found;
    }
};

class HudCardsNode final : public sq::gui::Widget
{
public:
    explicit HudCardsNode(sq::Stage &stage)
    {
        auto cards = std::make_unique<HudCards>(
            stage,
            [](std::string_view kind_id)
            { return live_play != nullptr ? live_play->picture_for(kind_id) : sq::gui::DrawablePtr{}; },
            []
            {
                if (live_play != nullptr)
                {
                    live_play->open_named("hands");
                }
            });
        cards_ = cards.get();
        // Scrolls when the cards are taller than the room down to the keys,
        // so none of their lines is cut off.
        auto scroll = std::make_unique<sq::gui::ScrollPane>();
        scroll->set_content(std::move(cards));
        scroll_ = &static_cast<sq::gui::ScrollPane &>(add_actor(std::move(scroll)));
        hud_nodes.cards = this;
        if (live_play != nullptr)
        {
            live_play->use_cards(cards_);
        }
    }
    ~HudCardsNode() override
    {
        if (hud_nodes.cards == this)
        {
            hud_nodes.cards = nullptr;
            if (live_play != nullptr)
            {
                live_play->use_cards(nullptr);
            }
        }
    }
    HudCardsNode(const HudCardsNode &) = delete;
    HudCardsNode &
    operator=(const HudCardsNode &) = delete;

    [[nodiscard]] Size
    preferred_size(Painter &p, const Skin &s) const override
    {
        return {HudCards::card_width, cards_->wanted_height(p, s, HudCards::card_width)};
    }
    void
    layout(Painter &p, const Skin &s) override
    {
        // As tall as the cards want, at most the node: play.json grows the
        // node down to the keys, so the cards never run into them.
        scroll_->set_bounds(0.0F, 0.0F, width(), std::min(height(), cards_->wanted_height(p, s, width())));
        scroll_->validate_layout(p, s);
    }
    /// The node's room below the cards is the map's.
    [[nodiscard]] sq::gui::Actor *
    hit(float x, float y, bool require_touchable) noexcept override
    {
        sq::gui::Actor *found = Widget::hit(x, y, require_touchable);
        return found == this ? nullptr : found;
    }

private:
    // HudCards::show invalidates the layout up to here when the cards change.
    HudCards *cards_ = nullptr;
    sq::gui::ScrollPane *scroll_ = nullptr;
};

std::unique_ptr<sq::gui::Widget>
make_watch_title(sq::Stage &stage)
{
    // Settings opened from the title has no Quit to title (the play
    // screen's widgets are gone while Settings shows, so the title clears
    // it, not the play view). Here, as the title (title.json) is built.
    if (kept().settings)
    {
        kept().settings->set_actions({});
    }
    return std::make_unique<Watcher>(stage, true);
}

std::unique_ptr<sq::gui::Widget>
make_watch(sq::Stage &stage)
{
    return std::make_unique<Watcher>(stage, false);
}

std::unique_ptr<sq::gui::Widget>
make_campaigns(sq::Stage &stage)
{
    return std::make_unique<MenuList>(
        stage,
        MenuList::Kind::campaigns);
}

std::unique_ptr<sq::gui::Widget>
make_saves(sq::Stage &stage)
{
    return std::make_unique<MenuList>(
        stage,
        MenuList::Kind::saves);
}

std::unique_ptr<sq::gui::Widget>
make_cartridges(sq::Stage &stage)
{
    return std::make_unique<MenuList>(
        stage,
        MenuList::Kind::cartridges);
}

std::unique_ptr<sq::gui::Widget>
make_import(sq::Stage &stage)
{
    return std::make_unique<ImportButton>(stage);
}

std::unique_ptr<sq::gui::Widget>
make_continue(sq::Stage &stage)
{
    return std::make_unique<ContinueButton>(stage);
}

// --- PlayView
// ----------------------------------------------

Rectangle
PlayView::rect_of(Part p) const
{
    // A part that is play.json's own node is where the layout put it.
    if (const sq::gui::Widget *node = hud_nodes.of(p))
    {
        return rect_in(*node, *this);
    }
    Rectangle r = rects_[static_cast<std::size_t>(p)];
    // The target banner sits under the clock, wherever play.json puts it.
    if (p == Part::banner && hud_nodes.clock != nullptr && hud_nodes.clock->visible())
    {
        const Rectangle clock = rect_in(*hud_nodes.clock, *this);
        r.y = std::max(r.y, clock.y + clock.height + 8.0F);
    }
    // The look pane opens under the status, wherever play.json puts it.
    if (p == Part::pane && hud_nodes.status != nullptr && hud_nodes.status->visible())
    {
        const Rectangle status = rect_in(*hud_nodes.status, *this);
        const float top = status.y + status.height + 8.0F;
        if (top > r.y)
        {
            r.height = std::max(120.0F, r.height - (top - r.y));
            r.y = top;
        }
    }
    return r;
}

void
PlayView::place()
{
    const float w = width();
    const float h = height();
    const float m = 12.0F;
    const bool flip = left_handed();
    auto at
        = [&](Part p, float x, float y, float rw, float rh)
    {
        // The left-handed layout mirrors left to right
        // (hud.md, section 1).
        const float fx = flip ? w - x - rw : x;
        rects_[static_cast<std::size_t>(p)]
            = Rectangle{fx, y, rw, rh};
    };
    at(Part::map, 0.0F, 0.0F, w, h);
    at(Part::log, m, m, 300.0F, 120.0F);
    // The clock: the date and the action points under it.
    at(Part::compass, (w - 240.0F) * 0.5F, m, 240.0F, 64.0F);
    at(Part::status, w - 300.0F - m, m, 300.0F, 120.0F);
    at(Part::social_tab,
       0.0F,
       (h - 160.0F) * 0.5F,
       40.0F,
       160.0F);
    at(Part::character_tab,
       w - 40.0F,
       (h - 160.0F) * 0.5F,
       40.0F,
       160.0F);
    at(Part::pad, m, h - 220.0F - m, 220.0F, 220.0F);
    // The minimap between the Settings and Action pane
    // keys (Jesse, 2026-12-23).
    const float mid = w * 0.5F;
    at(Part::minimap,
       mid - 80.0F,
       h - 120.0F - m,
       160.0F,
       120.0F);
    at(Part::settings_key,
       mid - 80.0F - 8.0F - 96.0F,
       h - 96.0F - m,
       96.0F,
       96.0F);
    at(Part::action_key,
       mid + 80.0F + 8.0F,
       h - 96.0F - m,
       96.0F,
       96.0F);
    // Three swipe keys in a triangle, bottom right.
    const float k = 128.0F;
    const float right = w - m - 40.0F;
    at(Part::key1,
       right - 2.0F * k - 8.0F,
       h - k - m,
       k,
       k);
    at(Part::key3, right - k, h - k - m, k, k);
    at(Part::key2,
       right - 1.5F * k - 4.0F,
       h - 2.0F * k - m - 8.0F,
       k,
       k);
    // The inspect pane: away from the cell (set when
    // shown); its size here.
    at(Part::pane,
       w - 340.0F - m,
       140.0F,
       340.0F,
       std::max(200.0F, h - 140.0F - 260.0F));
    at(Part::drawer, 0.0F, 0.0F, w, h);
    at(Part::banner,
       (w - 520.0F) * 0.5F,
       70.0F,
       520.0F,
       56.0F);
    place_controls();
}

void
PlayView::make_controls()
{
    auto pad = std::make_unique<sq::gui::Joystick>();
    configure_pad(*pad);
    pad_ = &static_cast<sq::gui::Joystick &>(
        add_actor(std::move(pad)));
    own_pad_ = pad_;
    for (std::size_t k = 0; k < keys_.size(); ++k)
    {
        key_hooks_[k] = {this, static_cast<std::int32_t>(k)};
        auto key = std::make_unique<sq::gui::SwipeKey>();
        configure_key(*key, k);
        keys_[k] = &static_cast<sq::gui::SwipeKey &>(
            add_actor(std::move(key)));
        own_keys_[k] = keys_[k];
    }
    make_rest();
}

void
PlayView::configure_pad(sq::gui::Joystick &pad_widget)
{
    sq::gui::Joystick *pad = &pad_widget;
    pad->set_directions(8);
    // A wide still middle (Jesse's play, 2026-12-24: "The pad
    // is far too sensitive... increase the dead zone by a
    // lot"): close to the centre key, so a thumb resting there
    // waits instead of stepping; squared holds a direction
    // past its edge, so it no longer flips between two.
    pad->set_dead_zone(pad_dead_zone);
    // CDDA's 300 ms first repeat, then a step whenever the
    // model is ready again (on_step), at most every 90 ms.
    pad->set_repeat(pad_repeat_ms / 1000.0, 0.09);
    pad->set_on_step(&PlayView::on_step, this);
    pad->set_on_tap(&PlayView::on_pad_tap, this);
    pad->set_on_long_press(&PlayView::on_pad_hold, this);
    static constexpr std::array<std::string_view, 8> arrows{
        "N", "NE", "E", "SE", "S", "SW", "W", "NW"};
    for (std::size_t d = 0; d < arrows.size(); ++d)
    {
        pad->set_label(
            static_cast<int>(d),
            std::string(arrows[d]));
    }
    pad->set_label(-1, info_.value.has("keys") && view_.value.hud.running != 0 ? "run" : "walk");
}

void
PlayView::configure_key(sq::gui::SwipeKey &key, std::size_t k)
{
    key.set_on_chosen(&PlayView::on_key, &key_hooks_[k]);
}

void
PlayView::configure_log(sq::gui::SelectableText &log)
{
    log.set_clipboard(stage_.clipboard());
    log.set_on_tap(&PlayView::on_log_tap, this);
}

void
PlayView::sync_controls()
{
    // play.json's own pad and keys, when it has them: this view's controls
    // in their nodes, set up as its own were (theirs hidden); its own again
    // when a node goes.
    bool changed = false;
    sq::gui::Joystick *want_pad = hud_nodes.pad != nullptr
                                      ? &static_cast<HudControl<sq::gui::Joystick> *>(hud_nodes.pad)->control()
                                      : own_pad_;
    if (want_pad != pad_)
    {
        pad_ = want_pad;
        if (pad_ != own_pad_)
        {
            configure_pad(*pad_);
        }
        changed = true;
    }
    own_pad_->set_visible(pad_ == own_pad_ && drawer_ == Drawer::closed);
    for (std::size_t k = 0; k < keys_.size(); ++k)
    {
        sq::gui::SwipeKey *want = hud_nodes.keys[k] != nullptr
                                      ? &static_cast<HudControl<sq::gui::SwipeKey> *>(hud_nodes.keys[k])->control()
                                      : own_keys_[k];
        if (want != keys_[k])
        {
            keys_[k] = want;
            if (want != own_keys_[k])
            {
                configure_key(*want, k);
            }
            changed = true;
        }
        own_keys_[k]->set_visible(keys_[k] == own_keys_[k] && drawer_ == Drawer::closed);
    }
    sq::gui::SelectableText *want_log = hud_nodes.log != nullptr
                                            ? &static_cast<HudLog *>(hud_nodes.log)->text()
                                            : own_log_;
    if (want_log != log_)
    {
        log_ = want_log;
        if (log_ != own_log_)
        {
            configure_log(*log_);
        }
        log_fitted_ = false;  // its lines go to the one shown now
        changed = true;
    }
    own_log_->set_visible(log_ == own_log_ && drawer_ == Drawer::closed);
    if (changed)
    {
        label_controls();
        place_controls();
        invalidate_layout();
    }
}

void
PlayView::make_rest()
{
    auto log = std::make_unique<sq::gui::SelectableText>();
    configure_log(*log);
    log_ = &static_cast<sq::gui::SelectableText &>(
        add_actor(std::move(log)));
    own_log_ = log_;
    auto drawer = std::make_unique<DrawerView>(
        stage_.clipboard(),
        this,
        [](void *self) noexcept
        {
            auto &v = *static_cast<PlayView *>(self);
            v.drawer_view_->closing();
            v.drawer_ = Drawer::closed;
            v.place_controls();
        },
        [](void *self, std::int32_t key, std::int32_t slot) noexcept
        {
            auto &v = *static_cast<PlayView *>(self);
            v.drawer_ = Drawer::closed;
            v.place_controls();
            static_cast<void>(v.stage_.telegraph().do_(
                keys::key,
                std::int64_t{key} * 16 + (slot == 0 ? 15 : slot - 1)));
        },
        [](void *self, std::int32_t tab) noexcept
        { static_cast<PlayView *>(self)->tab_ = tab; },
        [](void *self, std::string_view line) noexcept
        {
            static_cast<void>(
                static_cast<PlayView *>(self)->stage_.telegraph().do_(keys::sheet, line));
        },
        [this](Painter &p, Rectangle r) { draw_window_map(p, r); });
    // The wielded and armour cards, under the look pane.
    cards_ = &static_cast<HudCards &>(add_actor(std::make_unique<HudCards>(
        stage_,
        [this](std::string_view kind_id) { return picture_of(kind_id); },
        [this] { open_screen("hands"); })));
    own_cards_ = cards_;
    drawer_view_ = &static_cast<DrawerView &>(add_actor(std::move(drawer)));
    drawer_view_->set_visible(false);
    inspect_ = &static_cast<InspectView &>(add_actor(std::make_unique<InspectView>(
        this,
        [](void *self) noexcept
        {
            static_cast<void>(
                static_cast<PlayView *>(self)->stage_.telegraph().do_(keys::cancel));
        },
        [this](std::string_view kind_id) { return picture_of(kind_id); },
        [](void *self, std::int64_t code) noexcept
        {
            static_cast<void>(
                static_cast<PlayView *>(self)->stage_.telegraph().do_(keys::inspect_do, code));
        })));
    inspect_->set_visible(false);
    attack_ = &static_cast<AttackWindow &>(add_actor(std::make_unique<AttackWindow>(stage_)));
    attack_->set_visible(false);
    label_controls();
}

void
PlayView::place_controls()
{
    if (pad_ == nullptr)
    {
        return;
    }
    const auto put = [this](sq::gui::Widget &w, Part p)
    {
        const Rectangle r = rect_of(p);
        w.set_bounds(r.x, r.y, r.width, r.height);
    };
    if (pad_ == own_pad_)
    {
        put(*pad_, Part::pad);
    }
    static constexpr std::array<Part, 5> key_parts{
        Part::key1,
        Part::key2,
        Part::key3,
        Part::settings_key,
        Part::action_key};
    for (std::size_t k = 0; k < keys_.size(); ++k)
    {
        if (keys_[k] == own_keys_[k])
        {
            put(*keys_[k], key_parts[k]);
        }
    }
    drawer_view_->set_bounds(0.0F, 0.0F, width(), height());
    drawer_view_->set_visible(drawer_ != Drawer::closed);
    put(*inspect_, Part::pane);
    inspect_->set_visible(drawer_ == Drawer::closed && info_.value.has("inspect"));
    // An open drawer covers the HUD: its controls with it, and
    // play.json's own HUD nodes, which lie over this view.
    const bool shown = drawer_ == Drawer::closed;
    for (sq::gui::Widget *node : hud_nodes.all())
    {
        if (node != nullptr)
        {
            node->set_visible(shown);
        }
    }
    // The look pane opens over the cards, as it did over the view's own.
    if (hud_nodes.cards != nullptr && inspect_->visible())
    {
        hud_nodes.cards->set_visible(false);
    }
    pad_->set_visible(shown);
    for (sq::gui::SwipeKey *k : keys_)
    {
        k->set_visible(shown);
    }
    log_->set_visible(shown);
    cards_->set_visible(shown);
    // The attack window covers the interact key (key 1) while
    // aiming; laid out in layout(), which knows its height.
    const bool aiming = shown && info_.value.has("aim");
    attack_->set_visible(aiming);
    if (aiming)
    {
        keys_[0]->set_visible(false);
    }
}

void
PlayView::label_controls()
{
    // The keys' nine labels: the bindings of the mode
    // (info "keys": key, slot, label; slot 0 the tap, then
    // N to NW). Settings and the Action pane tap to their
    // screens.
    for (std::size_t k = 0; k < keys_.size(); ++k)
    {
        const auto key = static_cast<std::int32_t>(k);
        std::string tap = k == 3   ? "Settings"
                          : k == 4 ? "Actions"
                                   : label(key, 0);
        if (tap.empty())
        {
            tap = std::to_string(k + 1);
        }
        if (keys_[k]->label(-1) != tap)
        {
            keys_[k]->set_label(-1, std::move(tap));
        }
        for (int d = 0; d < 8; ++d)
        {
            std::string l = label(key, d + 1);
            if (keys_[k]->label(d) != l)
            {
                keys_[k]->set_label(d, std::move(l));
            }
        }
    }
    // The log: its last three lines, whole; layout() keeps
    // as many of the newest as fit, never a cut one.
    // Compared and copied in place, so a turn's log costs no
    // new strings once they have held as much.
    const auto &rows = info_.value.rows("log");
    std::size_t n = 0;
    bool same = true;
    for (std::size_t i = rows.size() > 3 ? rows.size() - 3 : 0;
         i < rows.size();
         ++i)
    {
        if (rows[i].empty())
        {
            continue;
        }
        if (n == log_rows_.size())
        {
            log_rows_.emplace_back();
            same = false;
        }
        if (log_rows_[n] != rows[i][0])
        {
            log_rows_[n].assign(rows[i][0]);
            same = false;
        }
        ++n;
    }
    if (n != log_rows_.size())
    {
        log_rows_.resize(n);
        same = false;
    }
    if (!same)
    {
        log_fitted_ = false;
        invalidate_layout();
    }
}

void
PlayView::place_cards(Painter &painter, const Skin &skin)
{
    if (cards_ != own_cards_)
    {
        return;  // play.json's hud.cards: where the layout puts it
    }
    // Under the status, where the look pane opens over them;
    // never down into the keys.
    const Rectangle pane = rect_of(Part::pane);
    const float h = std::min(cards_->wanted_height(painter, skin, pane.width),
                             std::max(0.0F, rect_of(Part::key2).y - pane.y - 8.0F));
    cards_->set_bounds(pane.x, pane.y, pane.width, h);
    cards_->validate_layout(painter, skin);
}

void
PlayView::use_over(sq::gui::Widget *over)
{
    // The pane and the window keep this view's coordinates: every layer of
    // play.json's stack has the whole screen, as this view does.
    sq::gui::Widget *from = over_ != nullptr ? over_ : this;
    sq::gui::Widget *to = over != nullptr ? over : this;
    if (from == to)
    {
        return;
    }
    for (sq::gui::Widget *w : std::array<sq::gui::Widget *, 2>{inspect_, attack_})
    {
        if (w != nullptr && w->parent() == from)
        {
            std::unique_ptr<sq::gui::Actor> moved = from->remove_actor(*w);
            static_cast<void>(to->add_actor(std::move(moved)));
        }
    }
    over_ = over;
    place_controls();
    invalidate_layout();
}

void
PlayView::use_cards(HudCards *cards)
{
    own_cards_->set_visible(cards == nullptr && drawer_ == Drawer::closed);
    cards_ = cards != nullptr ? cards : own_cards_;
    cards_->show(info_.value.rows("wielded"), info_.value.rows("armour"));
    invalidate_layout();
}

void
PlayView::place_attack(Painter &painter, const Skin &skin)
{
    // Its bottom on the interact key's, its right edge short
    // of the key above (key 2 stays in view), as wide as the
    // open space to the left, as tall as its buttons need (a
    // scroll past half the screen).
    const Rectangle k = rect_of(Part::key1);
    const float right = k.x + k.width * 0.5F;
    const float w = std::min(380.0F, right - 16.0F);
    const float h = std::clamp(attack_->wanted_height(painter, skin, w), k.height, height() * 0.6F);
    attack_->set_bounds(right - w, k.y + k.height - h, w, h);
    attack_->validate_layout(painter, skin);
}

void
PlayView::fit_log(Painter &painter, const Skin &skin)
{
    // The newest lines that fit the panel whole (the full log
    // is a tap away); the newest one always, the panel as
    // tall as it needs. In hud.log the node's least height (it grows to
    // the text, so its own height would never let it shrink again).
    Rectangle box = rect_of(Part::log);
    if (log_ != own_log_)
    {
        box.height = HudLog::least_height;
    }
    if (log_fitted_ && box.width == log_box_.width && box.height == log_box_.height
        && box.x == log_box_.x && box.y == log_box_.y)
    {
        return;
    }
    log_fitted_ = true;
    log_box_ = box;
    std::string &text = log_text_;
    float tall = 0.0F;
    for (std::size_t n = log_rows_.size(); n > 0; --n)
    {
        text.clear();
        for (std::size_t i = log_rows_.size() - n; i < log_rows_.size(); ++i)
        {
            if (!text.empty())
            {
                text += '\n';
            }
            text += log_rows_[i];
        }
        if (log_->text() != text)
        {
            log_->set_text(text);
        }
        tall = log_->height_for_width(painter, skin, box.width);
        if (tall <= box.height || n == 1)
        {
            break;
        }
    }
    if (log_rows_.empty() && !log_->text().empty())
    {
        log_->set_text("");
    }
    if (log_ == own_log_)
    {
        log_->set_bounds(box.x, box.y, box.width, std::max(box.height, tall));
    }
    else
    {
        // In hud.log: the node grows to the text when the newest line
        // alone is taller than it.
        // act() grows the node to it (not here: a layout asked for inside
        // another layout is not done).
        log_->set_bounds(0.0F, 0.0F, box.width, std::max(box.height, tall));
    }
    log_->validate_layout(painter, skin);
}

void
PlayView::on_step(void *self, int direction, bool repeat) noexcept
{
    auto &v = *static_cast<PlayView *>(self);
    if (repeat
        && (v.view_.sequence == v.step_view_
            || (v.view_.value.flags
                & static_cast<std::uint16_t>(ViewFlag::activity))
                   != 0))
    {
        // Held: a step each time the model is ready again.
        return;
    }
    v.step_view_ = v.view_.sequence;
    static_cast<void>(v.stage_.telegraph().do_(
        keys::pad,
        std::int64_t{direction}));
}

void
PlayView::on_pad_tap(void *self) noexcept
{
    // The centre: wait a turn.
    static_cast<void>(
        static_cast<PlayView *>(self)->stage_.telegraph().do_(
            keys::pad,
            std::int64_t{-1}));
}

void
PlayView::on_pad_hold(void *self) noexcept
{
    // Held at the centre: rest until something happens
    // (hud.md, section 4).
    static_cast<void>(
        static_cast<PlayView *>(self)->stage_.telegraph().do_(
            keys::pad,
            std::int64_t{-2}));
}

void
PlayView::quit_from_settings(void * /*context*/) noexcept
{
    Kept &k = kept();
    if (k.settings)
    {
        k.settings->set_actions({});
    }
    if (k.stage != nullptr)
    {
        static_cast<void>(k.stage->back());
        static_cast<void>(k.stage->telegraph().do_(keys::to_title));
    }
}

void
PlayView::on_key(void *hook, int direction) noexcept
{
    const auto &h = *static_cast<KeyHook *>(hook);
    PlayView &v = *h.view;
    if (direction < 0 && h.key == 3)
    {
        v.open_screen("settings");
        return;
    }
    if (direction < 0 && h.key == 4)
    {
        v.open_screen("action_pane");
        return;
    }
    static_cast<void>(v.stage_.telegraph().do_(
        keys::key,
        std::int64_t{h.key} * 16
            + (direction < 0 ? 15 : (direction & 7))));
}

void
PlayView::on_log_tap(
    void *self,
    sq::gui::SelectableText & /*text*/,
    std::size_t /*offset*/) noexcept
{
    // Next frame, not now: a tap on the text is read in its layout, and
    // the drawer opened inside another widget's layout would not be laid
    // out until something else asked.
    static_cast<PlayView *>(self)->log_tapped_ = true;
}

void
PlayView::send_window()
{
    if (width() <= 0.0F || height() <= 0.0F)
    {
        return;
    }
    // The screen's cells plus a margin of 4 each side
    // (bubble-view.md, section 4).
    const auto cols = std::min<std::int32_t>(
        255,
        static_cast<std::int32_t>(
            std::ceil(width() / cell_))
            + 9);
    const auto rows = std::min<std::int32_t>(
        255,
        static_cast<std::int32_t>(
            std::ceil(height() / cell_))
            + 9);
    // Odd, so the player character has a centre.
    const std::int32_t w = cols | 1;
    const std::int32_t h = rows | 1;
    if (w == sent_w_ && h == sent_h_)
    {
        return;
    }
    sent_w_ = w;
    sent_h_ = h;
    static_cast<void>(stage_.telegraph().do_(
        keys::window,
        std::int64_t{w} * 65536 + h));
}

std::pair<std::int32_t, std::int32_t>
PlayView::self_at() const
{
    for (const ViewEntity &e : view_.value.entities)
    {
        if (e.relation == Relation::self && e.level == 0)
        {
            return {e.x, e.y};
        }
    }
    return {view_.value.width / 2, view_.value.height / 2};
}

std::pair<float, float>
PlayView::cell_at(std::int32_t wx, std::int32_t wy) const
{
    const auto [px, py] = self_at();
    return {
        width() * 0.5F - cell_ * 0.5F
            + static_cast<float>(wx - px) * cell_ + pan_x_,
        height() * 0.5F - cell_ * 0.5F
            + static_cast<float>(wy - py) * cell_ + pan_y_};
}

Part
PlayView::part_at(float x, float y) const
{
    if (drawer_ != Drawer::closed)
    {
        return Part::drawer;
    }
    if (info_.value.has("choosing")
        && inside(rect_of(Part::banner), x, y))
    {
        return Part::banner;
    }
    if (info_.value.has("inspect")
        && inside(rect_of(Part::pane), x, y))
    {
        return Part::pane;
    }
    // The pad, the keys and the log are children: their
    // touches are theirs.
    for (const Part p :
         {Part::minimap,
          Part::status,
          Part::compass,
          Part::social_tab,
          Part::character_tab})
    {
        // A node's touches are its own (it lies over the map).
        if (hud_nodes.of(p) != nullptr)
        {
            continue;
        }
        if (inside(rect_of(p), x, y))
        {
            return p;
        }
    }
    return Part::map;
}

void
PlayView::act(double delta)
{
    Widget::act(delta);
    sync_controls();
    if (log_tapped_)
    {
        log_tapped_ = false;
        open_screen("log");
    }
    // hud.log as tall as its text (the newest line alone may need more).
    if (hud_nodes.log != nullptr && log_ != own_log_ && log_->height() != hud_nodes.log->height())
    {
        hud_nodes.log->invalidate_layout();
        log_fitted_ = false;
    }
    // The left-handed HUD mirrors left to right (hud.md, section 1): the
    // tables play.json lays over the map, as place() mirrors its own parts.
    for (sq::gui::Widget *node : hud_nodes.all())
    {
        sq::gui::Table *top = nullptr;
        for (sq::gui::Actor *a = node; a != nullptr; a = a->parent())
        {
            if (auto *t = sq::gui::actor_cast<sq::gui::Table>(a))
            {
                top = t;
            }
            if (a->parent() == nullptr || sq::gui::actor_cast<sq::gui::Stack>(a->parent()) != nullptr)
            {
                break;
            }
        }
        if (top != nullptr)
        {
            top->set_mirrored(left_handed());
        }
    }
#if defined(SQGAME_CONSOLE)
    // The time between frames while play is shown: a frame
    // over 33 ms is a dropped one at 30 a second. An idle
    // screen asks for no frames, so a long gap is a rest, not
    // a slow frame: only gaps under a second count.
    if (delta > 0.0 && delta < 1.0)
    {
        const auto us = static_cast<std::int64_t>(delta * 1e6);
        ++frames_timed_;
        frames_us_ += us;
        worst_frame_us_ = std::max(worst_frame_us_, us);
        slow_frames_ += us > 33333 ? 1 : 0;
        if (frames_timed_ >= 600)
        {
            // Into the frame's own storage: a frame
            // allocates nothing, the one that says so too.
            std::array<char, 128> said{};
            const auto end = std::format_to_n(
                said.data(), static_cast<std::ptrdiff_t>(said.size()),
                "time: {} frames: mean {} us, worst {} us, {} over 33 ms",
                frames_timed_,
                frames_us_ / frames_timed_,
                worst_frame_us_,
                slow_frames_).out;
            sq::dev::log_line({said.data(), static_cast<std::size_t>(end - said.data())});
            frames_timed_ = 0;
            frames_us_ = 0;
            worst_frame_us_ = 0;
            slow_frames_ = 0;
        }
    }
#endif
    TelegraphUi &t = stage_.telegraph();
    bool changed = false;
    if (const auto shot = t.snapshot(view_snapshot))
    {
        if (shot->sequence != view_.sequence)
        {
            view_.sequence = shot->sequence;
            if (read_view_into(next_view_, shot->bytes).has_value())
            {
                const auto now = Clock::now();
                // Slides for the beings that moved where
                // the player character sees them.
                stood_.clear();
                for (const ViewEntity &e :
                     view_.value.entities)
                {
                    stood_.push_back({e.id, {e.x + view_.value.corner.x, e.y + view_.value.corner.y}});
                }
                const bool animate
                    = settings::animations.get_choice(
                          kept().preferences
                              ? &*kept().preferences
                              : nullptr)
                      != "off";
                slides_.clear();
                if (next_view_.turn != view_.value.turn)
                {
                    pan_x_ = 0.0F;
                    pan_y_ = 0.0F;
                }
                std::swap(view_.value, next_view_);
                if (const bool running
                    = view_.value.hud.running != 0;
                    running != pad_running_)
                {
                    pad_running_ = running;
                    pad_->set_label(-1, running ? "run" : "walk");
                }
                if (animate)
                {
                    for (const ViewEntity &e :
                         view_.value.entities)
                    {
                        const auto it = std::ranges::find_if(
                            stood_,
                            [&e](const auto &b) { return b.first == e.id; });
                        if (it != stood_.end())
                        {
                            const std::int32_t dx
                                = it->second.first
                                  - (e.x
                                     + view_.value.corner
                                           .x);
                            const std::int32_t dy
                                = it->second.second
                                  - (e.y
                                     + view_.value.corner
                                           .y);
                            if ((dx != 0 || dy != 0)
                                && std::abs(dx) <= 2
                                && std::abs(dy) <= 2
                                && e.relation
                                       != Relation::self)
                            {
                                slides_.push_back({e.id, dx, dy, now});
                            }
                        }
                    }
                }
            }
            changed = true;
        }
    }
    if (const auto shot = t.snapshot(info_snapshot))
    {
        if (shot->sequence != info_.sequence)
        {
            info_.sequence = shot->sequence;
            parse_info_into(
                info_.value,
                std::string_view(
                    reinterpret_cast<const char *>(
                        shot->bytes.data()),
                    shot->bytes.size()));
            label_controls();
            {
                const auto &aim = info_.value.rows("aim");
                cards_->show(info_.value.rows("wielded"), info_.value.rows("armour"));
            attack_->show(info_.value.rows("attacks"),
                              !aim.empty() && aim[0].size() > 3 ? std::string_view(aim[0][3]) : std::string_view("attack"));
            }
            if (attack_->visible() != info_.value.has("aim"))
            {
                place_controls();
                invalidate_layout();
            }
#if defined(SQGAME_CONSOLE)
            for (const auto &row : info_.value.rows("time"))
            {
                std::uint64_t n = 0;
                if (row.size() == 2
                    && std::from_chars(
                           row[0].data(),
                           row[0].data() + row[0].size(),
                           n)
                               .ec
                           == std::errc{}
                    && n > times_logged_)
                {
                    times_logged_ = n;
                    sq::dev::log_line(row[1]);
                }
            }
#endif
            inspect_->show(info_.value.rows("inspect"));
            // Always: an item card asked for from the HUD opens
            // with the drawer shut.
            drawer_view_->refresh(info_.value);
            changed = true;
        }
    }
    if (const auto shot = t.snapshot(names_snapshot))
    {
        if (shot->sequence != names_.sequence)
        {
            names_.sequence = shot->sequence;
            names_.value.read(
                std::string_view(
                    reinterpret_cast<const char *>(
                        shot->bytes.data()),
                    shot->bytes.size()));
            changed = true;
        }
    }
    changed = toast_.follow(t) || changed;
    if (const auto seq = t.value(keys::screen_seq);
        seq && *seq != screen_seen_)
    {
        screen_seen_ = *seq;
        if (const auto s = t.value(keys::screen))
        {
            open_screen(*s);
        }
        changed = true;
    }
#if defined(SQGAME_CONSOLE)
    {
        Kept &k = kept();
        if (const auto seq = t.value(keys::console_seq);
            seq && *seq != k.console_seq)
        {
            k.console_seq = *seq;
            k.console_sent.reset();
            if (k.console != nullptr)
            {
                if (const auto out = t.value(keys::console))
                {
                    for (const auto &line :
                         split(*out, '\n'))
                    {
                        if (!line.empty())
                        {
                            k.console->print(line);
                        }
                    }
                }
            }
        }
    }
#endif
    // The game ended (quit to title): back to the menu.
    const bool playing
        = t.value(keys::playing).value_or(false);
    if (playing)
    {
        seen_playing_ = true;
    }
    else if (seen_playing_)
    {
        seen_playing_ = false;
        go(stage_, Go::back);
        repaint();
        request_frame();
        return;
    }
    // The drawer may have opened or closed: the controls
    // hide under it.
    place_controls();
    const auto now = Clock::now();
    if (!slides_.empty())
    {
        changed = true;
        if (now - slides_.front().at
            > std::chrono::milliseconds(100))
        {
            slides_.clear();
        }
    }
    if (changed)
    {
        request_frame();
    }
    if (toast_.showing())
    {
        request_frame_in(0.5);
    }
    // Look for the model's news now and then: it wakes the
    // UI when it publishes, so this is only a floor.
    request_frame_in(0.25);
}

void
PlayView::open_screen(std::string_view s)
{
    // Opening a sheet stops a walk (player-app.md, section
    // 5).
    if ((view_.value.flags
         & static_cast<std::uint16_t>(ViewFlag::activity))
        != 0)
    {
        static_cast<void>(
            stage_.telegraph().do_(keys::cancel));
    }
    // The character drawer's tabs (sheets.md, section 1):
    // Inventory 0, Body 1, Conditions 2, Stats 3, Skills 4,
    // Traits 5; the Inventory tab's views Tree 0, List 1,
    // Hands 2, Ground 3.
    std::int32_t view = -1;
    const bool sheets = s == "inventory" || s == "character" || s == "hands" || s == "ground"
                        || s == "body" || s == "conditions" || s == "stats" || s == "skills"
                        || s == "traits";
    if (sheets)
    {
        drawer_ = Drawer::character;
        tab_ = s == "body"         ? 1
               : s == "conditions" ? 2
               : s == "stats"      ? 3
               : s == "skills"     ? 4
               : s == "traits"     ? 5
                                   : 0;
        view = s == "inventory" ? 0 : s == "hands" ? 2 : s == "ground" ? 3 : -1;
    }
    else if (s == "log" || s == "social")
    {
        drawer_ = Drawer::social;
        tab_ = 0;
    }
    else if (s == "map")
    {
        drawer_ = Drawer::social;
        tab_ = 1;
    }
    else if (s == "action_pane")
    {
        drawer_ = Drawer::actions;
        tab_ = 0;
    }
    if (drawer_ != Drawer::closed && drawer_view_ != nullptr
        && (sheets || s == "log" || s == "social" || s == "map" || s == "action_pane"))
    {
        drawer_view_->open(drawer_, tab_, info_.value, view);
        place_controls();
    }
    else if (s == "settings")
    {
        if (kept().settings)
        {
            // From play: Quit to title first, under Back (Jesse's
            // play, 2026-12-24: "There need to be a quit to title
            // button in the in game settings").
            static const std::array in_play{sq::SettingEntry::action(
                "Quit to title",
                &PlayView::quit_from_settings,
                nullptr)};
            kept().settings->set_actions(in_play);
            static_cast<void>(stage_.push<sq::SettingsScreen>());
        }
    }
    else if (s == "pause")
    {
        static_cast<void>(open_layout(stage_, "pause"));
    }
    else if (s == "death")
    {
        static_cast<void>(open_layout(stage_, "death"));
    }
    else if (s == "calendar")
    {
        static_cast<void>(open_layout(stage_, "calendar"));
    }
    else if (s == "console")
    {
#if defined(SQGAME_CONSOLE)
        // Its own screen, on squared's tui and CellView, so
        // its text zooms (player-ui-on-squared.md).
        static_cast<void>(stage_.push<ConsoleScreen>());
#endif
    }
}

bool
PlayView::pointer_event(const PointerEvent &e)
{
    Touch *t = nullptr;
    for (Touch &x : touches_)
    {
        if (x.id == e.pointer_id)
        {
            t = &x;
        }
    }
    switch (e.action)
    {
        case PointerAction::down:
        {
            for (Touch &x : touches_)
            {
                if (x.id < 0)
                {
                    t = &x;
                    break;
                }
            }
            if (t == nullptr)
            {
                return true;
            }
            *t = Touch{};
            t->id = e.pointer_id;
            t->part = part_at(e.x, e.y);
            t->x0 = t->x = e.x;
            t->y0 = t->y = e.y;
            t->at = Clock::now();
            request_frame();
            return true;
        }
        case PointerAction::move:
            if (t == nullptr)
            {
                return true;
            }
            t->x = e.x;
            t->y = e.y;
            if (std::abs(t->x - t->x0) > 6.0F
                || std::abs(t->y - t->y0) > 6.0F)
            {
                t->moved = true;
            }
            if (t->part == Part::map
                && (std::abs(t->x - t->x0) > cell_ * 0.5F
                    || std::abs(t->y - t->y0)
                           > cell_ * 0.5F))
            {
                // Drag: the view moves (hud.md, section 5).
                pan_x_ += e.x - t->x0;
                pan_y_ += e.y - t->y0;
                t->x0 = e.x;
                t->y0 = e.y;
                t->held = true;
            }
            request_frame();
            return true;
        case PointerAction::up:
            if (t != nullptr)
            {
                released(*t);
                t->id = -1;
            }
            request_frame();
            return true;
        case PointerAction::cancel:
            if (t != nullptr)
            {
                t->id = -1;
            }
            return true;
    }
    return true;
}

void
PlayView::released(Touch &t)
{
    TelegraphUi &tg = stage_.telegraph();
    switch (t.part)
    {
        case Part::map:
            if (!t.held && !t.moved)
            {
                tap_map(t.x, t.y);
            }
            return;
        case Part::status:
            // The status panel's pools and conditions, in full
            // (sheets.md, section 8).
            open_screen("conditions");
            return;
        case Part::character_tab:
            open_screen("character");
            return;
        case Part::compass:
            // The clock opens the calendar (Jesse, 2026-12-24).
            open_screen("calendar");
            return;
        case Part::minimap:
            open_screen("map");
            return;
        case Part::social_tab:
            open_screen("social");
            return;
        case Part::banner:
            static_cast<void>(tg.do_(keys::cancel));
            return;
        default:
            return;
    }
}

void
PlayView::tap_map(float x, float y)
{
    const auto [px, py] = self_at();
    const float fx
        = (x - width() * 0.5F + cell_ * 0.5F - pan_x_)
          / cell_;
    const float fy
        = (y - height() * 0.5F + cell_ * 0.5F - pan_y_)
          / cell_;
    const std::int32_t wx
        = px + static_cast<std::int32_t>(std::floor(fx));
    const std::int32_t wy
        = py + static_cast<std::int32_t>(std::floor(fy));
    if (wx < 0 || wy < 0 || wx >= view_.value.width
        || wy >= view_.value.height)
    {
        return;
    }
    static_cast<void>(stage_.telegraph().do_(
        keys::tap,
        std::int64_t{wx} * 65536 + wy));
}

bool
PlayView::pinch(const sq::gui::PinchEvent &e)
{
    // Zoom in whole steps of the cell size (hud.md, 5),
    // from 24 to 96, 48 at first (decision 59).
    static std::int32_t start = 2;
    if (e.phase == sq::gui::PinchPhase::begin)
    {
        start = zoom_;
        return true;
    }
    std::int32_t z = start;
    if (e.scale > 1.25F)
    {
        z += e.scale > 2.0F ? 2 : 1;
    }
    else if (e.scale < 0.8F)
    {
        z -= e.scale < 0.5F ? 2 : 1;
    }
    z = std::clamp<std::int32_t>(z, 0, 4);
    if (z != zoom_)
    {
        zoom_ = z;
        cell_ = zoom_cells[static_cast<std::size_t>(z)];
        send_window();
        request_frame();
    }
    return true;
}

std::string
PlayView::label(std::int32_t key, std::int32_t slot) const
{
    for (const auto &f : info_.value.rows("keys"))
    {
        if (f.size() >= 3 && to_int(f[0]) == key
            && to_int(f[1]) == slot)
        {
            return f[2];
        }
    }
    return {};
}

void
PlayView::draw_cell_thing(
    Painter &p,
    std::string_view kind,
    std::uint32_t number,
    const Rectangle &r,
    Color tint,
    std::uint8_t mask,
    std::uint32_t hash) const
{
    const NameRow *n = names_.value.get(kind, number);
    if (n == nullptr)
    {
        return;
    }
    if (const Tileset *ts = art().tileset())
    {
        // Built in kept storage: this runs for every cell
        // drawn (Jesse's phone log, 2026-12-27).
        std::string &target = target_;
        target.assign(kind);
        target += ':';
        target += n->full_id;
        const Look look
            = ts->look(target, n->symbol, n->color);
        if (look.kind == Look::Kind::sprite
            && look.sprite != nullptr)
        {
            const Sprite &s = *look.sprite;
            std::optional<Image> img;
            if (!s.masks.empty() || s.joins[0])
            {
                if (auto j = joined(s, mask))
                {
                    img = j->first;
                }
            }
            if (!img && !s.variants.empty())
            {
                img = variant(s, hash);
            }
            if (!img && s.image)
            {
                img = s.image;
            }
            if (img)
            {
                if (const auto *tex = art().page(img->page))
                {
                    const sq::graphics::TextureRegion
                        region(
                            *tex,
                            img->x,
                            img->y,
                            img->w,
                            img->h);
                    const float sx
                        = r.width
                          / static_cast<float>(ts->cell);
                    p.draw_region(
                        region,
                        Rectangle{
                            r.x
                                + static_cast<float>(
                                      s.offset[0])
                                      * sx,
                            r.y
                                + static_cast<float>(
                                      s.offset[1])
                                      * sx,
                            static_cast<float>(img->w) * sx,
                            static_cast<float>(img->h)
                                * sx},
                        tint);
                    return;
                }
            }
        }
        if (look.kind == Look::Kind::glyph)
        {
            centred(
                p,
                look.glyph,
                r,
                Color{
                    color_named(look.color).red * tint.red,
                    color_named(look.color).green
                        * tint.green,
                    color_named(look.color).blue
                        * tint.blue,
                    1.0F});
            return;
        }
    }
    const Color c = color_named(n->color);
    centred(
        p,
        n->symbol.empty() ? "?" : n->symbol,
        r,
        Color{
            c.red * tint.red,
            c.green * tint.green,
            c.blue * tint.blue,
            1.0F});
}

void
PlayView::draw_map(Painter &p, float ox, float oy) const
{
    const View &v = view_.value;
    p.fill_rectangle(
        Rectangle{ox, oy, width(), height()},
        grey(0));
    if (v.width == 0)
    {
        centred(
            p,
            "Starting...",
            Rectangle{ox, oy, width(), height()},
            grey(200));
        return;
    }
    for (std::int32_t y = 0; y < v.height; ++y)
    {
        for (std::int32_t x = 0; x < v.width; ++x)
        {
            const auto [cx, cy] = cell_at(x, y);
            if (cx + cell_ < 0.0F || cy + cell_ < 0.0F
                || cx > width() || cy > height())
            {
                continue;
            }
            // The level below shows through an unseen cell
            // the player character sees down into, darker
            // by depth (bubble-view.md, section 3).
            std::int32_t level = 0;
            const ViewCell *c = &v.cell(x, y, 0);
            while (c->seen() == Visibility::unseen
                   && level < v.levels_below)
            {
                ++level;
                c = &v.cell(x, y, level);
            }
            if (c->seen() == Visibility::unseen)
            {
                continue;
            }
            std::int32_t light
                = c->seen() == Visibility::visible
                      ? std::max<std::int32_t>(c->light, 70)
                      : 90;
            light = light * (8 - level) / 8;
            Color tint = grey(
                static_cast<std::uint8_t>(
                    std::min(255, light)));
            if (c->seen() == Visibility::remembered)
            {
                tint = Color{
                    tint.red * 0.7F,
                    tint.green * 0.75F,
                    tint.blue,
                    1.0F};
            }
            const Rectangle r{
                ox + cx,
                oy + cy,
                cell_,
                cell_};
            const std::uint32_t hash = cell_hash(
                v.corner.x + x,
                v.corner.y + y,
                v.corner.z - level);
            draw_cell_thing(
                p,
                "terrain",
                c->terrain,
                r,
                tint,
                static_cast<std::uint8_t>(c->masks & 15),
                hash);
            if (c->furniture != 0)
            {
                draw_cell_thing(
                    p,
                    "furniture",
                    c->furniture,
                    r,
                    tint,
                    static_cast<std::uint8_t>(
                        c->masks >> 4),
                    hash);
            }
        }
    }
    for (const ViewItem &i : v.items)
    {
        if (i.level != 0)
        {
            continue;
        }
        const auto [cx, cy] = cell_at(i.x, i.y);
        draw_cell_thing(
            p,
            "item",
            i.kind,
            Rectangle{ox + cx, oy + cy, cell_, cell_},
            Color::white(),
            0,
            0);
    }
    const auto now = Clock::now();
    for (const ViewEntity &e : v.entities)
    {
        if (e.level != 0)
        {
            continue;
        }
        auto [cx, cy] = cell_at(e.x, e.y);
        if (const Slide *sl = slide_of(e.id))
        {
            const float f
                = 1.0F
                  - std::min(
                      1.0F,
                      static_cast<float>(
                          std::chrono::duration_cast<
                              std::chrono::milliseconds>(
                              now - sl->at)
                              .count())
                          / 100.0F);
            cx += static_cast<float>(sl->dx) * cell_ * f;
            cy += static_cast<float>(sl->dy) * cell_ * f;
        }
        const Rectangle r{ox + cx, oy + cy, cell_, cell_};
        if (e.relation == Relation::hostile)
        {
            p.stroke_rectangle(
                r,
                Color::from_rgba8(220, 60, 60, 200),
                1.0F);
        }
        draw_cell_thing(
            p,
            e.drawn == Drawn::item ? "item" : "species",
            e.kind,
            r,
            e.pose == Pose::dead ? grey(120)
                                 : Color::white(),
            0,
            0);
        if (e.relation == Relation::self)
        {
            p.stroke_rectangle(
                r,
                Color::from_rgba8(240, 230, 120, 160),
                1.0F);
        }
    }
    // The route to the inspected cell, an X at its end.
    const auto &route = info_.value.rows("route");
    for (std::size_t i = 0; i < route.size(); ++i)
    {
        if (route[i].size() < 2)
        {
            continue;
        }
        const auto [cx, cy] = cell_at(
            to_int(route[i][0]),
            to_int(route[i][1]));
        const Rectangle r{ox + cx, oy + cy, cell_, cell_};
        if (i + 1 == route.size())
        {
            centred(
                p,
                "X",
                r,
                Color::from_rgba8(255, 220, 90, 255));
        }
        else
        {
            p.fill_rectangle(
                Rectangle{
                    r.x + cell_ * 0.4F,
                    r.y + cell_ * 0.4F,
                    cell_ * 0.2F,
                    cell_ * 0.2F},
                Color::from_rgba8(255, 220, 90, 200));
        }
    }
    const auto &insp = info_.value.rows("inspect");
    if (!insp.empty() && insp[0].size() >= 2)
    {
        const auto [cx, cy] = cell_at(
            to_int(insp[0][0]),
            to_int(insp[0][1]));
        p.stroke_rectangle(
            Rectangle{ox + cx, oy + cy, cell_, cell_},
            Color::from_rgba8(120, 200, 255, 255),
            2.0F);
    }
    // The target square while aiming (the pad moves it).
    const auto &aim = info_.value.rows("aim");
    if (!aim.empty() && aim[0].size() >= 3 && to_int(aim[0][2]) == 0)
    {
        const auto [ax, ay] = cell_at(to_int(aim[0][0]), to_int(aim[0][1]));
        p.stroke_rectangle(Rectangle{ox + ax, oy + ay, cell_, cell_}, Color::from_rgba8(255, 70, 60, 255), 3.0F);
        p.stroke_rectangle(Rectangle{ox + ax + 4.0F, oy + ay + 4.0F, cell_ - 8.0F, cell_ - 8.0F},
                           Color::from_rgba8(255, 70, 60, 160), 1.5F);
    }
    // Targets being chosen: the chosen one brighter.
    const auto &ch = info_.value.rows("choosing");
    if (!ch.empty())
    {
        const auto chosen = static_cast<std::size_t>(
            ch[0].size() > 1 ? to_int(ch[0][1]) : 0);
        for (std::size_t i = 1; i < ch.size(); ++i)
        {
            // Only the player's own storey: a cell below
            // at the same x and y is another place.
            if (ch[i].size() < 4 || to_int(ch[i][2]) != 0)
            {
                continue;
            }
            const auto [cx, cy] = cell_at(
                to_int(ch[i][0]),
                to_int(ch[i][1]));
            const bool valid = ch[i][3] == "1";
            const Color c = i - 1 == chosen
                                ? Color::from_rgba8(
                                      255,
                                      255,
                                      255,
                                      255)
                            : valid ? Color::from_rgba8(
                                          120,
                                          230,
                                          120,
                                          220)
                                    : grey(110, 200);
            p.stroke_rectangle(
                Rectangle{ox + cx, oy + cy, cell_, cell_},
                c,
                i - 1 == chosen ? 3.0F : 1.5F);
        }
    }
}

void
PlayView::draw_hud(Painter &p, float ox, float oy) const
{
    const View &v = view_.value;
    auto at = [&](Part part)
    {
        Rectangle r = rect_of(part);
        r.x += ox;
        r.y += oy;
        return r;
    };
    // The status: pools as numbers, current of full (Jesse,
    // 2026-12-24: "HP, stamina, etc should be in numbers.
    // Takes less room."), in two columns; a pool at a third or
    // less in red ("Red for danger"). The armour has its own
    // card. The panel grows left as its numbers need.
    if (hud_nodes.status == nullptr)
    {
        Rectangle r = at(Part::status);
        struct Pool
        {
            std::string_view name;
            std::array<std::int32_t, 2> pool;
        };
        const std::array<Pool, 5> pools{{
            {"HP", v.hud.hp},
            {"PDC", v.hud.pdc},
            {"Stamina", v.hud.stamina},
            {"Focus", v.hud.focus},
            {"Energy", v.hud.energy},
        }};
        std::array<std::string_view, 5> texts{};
        std::array<std::array<char, 40>, 5> store{};
        float col = 0.0F;
        std::size_t shown = 0;
        for (std::size_t i = 0; i < pools.size(); ++i)
        {
            if (pools[i].pool[1] <= 0)
            {
                continue;
            }
            const auto e = std::format_to_n(
                store[i].data(), static_cast<std::ptrdiff_t>(store[i].size() - 1),
                "{} {}/{}", pools[i].name, pools[i].pool[0], pools[i].pool[1]).out;
            texts[i] = std::string_view(store[i].data(), static_cast<std::size_t>(e - store[i].data()));
            col = std::max(col, p.measure_text(texts[i]).width);
            ++shown;
        }

        const float line_h = p.measure_text("Ag").height * 1.4F;
        const float gem = 44.0F;
        const float need_w = col * 2.0F + 36.0F + gem;
        const auto rows_needed = static_cast<float>((shown + 1) / 2);
        if (need_w > r.width)
        {
            r.x -= need_w - r.width;
            r.width = need_w;
        }
        r.height = std::max(r.height, rows_needed * line_h + 16.0F);
        panel(p, r);
        std::size_t k = 0;
        for (std::size_t i = 0; i < pools.size(); ++i)
        {
            if (texts[i].empty())
            {
                continue;
            }
            const bool low = pools[i].pool[0] * 3 <= pools[i].pool[1];
            p.draw_text(
                texts[i],
                r.x + 8.0F + static_cast<float>(k % 2) * (col + 20.0F),
                r.y + 8.0F + static_cast<float>(k / 2) * line_h,
                low ? Color::from_rgba8(230, 80, 80, 255) : grey(220));
            ++k;
        }
        // The light gem (hud.md): brighter in light.
        const auto g = static_cast<std::uint8_t>(
            std::clamp<std::int32_t>(
                40 + v.hud.light,
                40,
                255));
        p.fill_rectangle(
            Rectangle{
                r.x + r.width - 40.0F,
                r.y + 10.0F,
                28.0F,
                28.0F},
            Color::from_rgba8(
                g,
                g,
                static_cast<std::uint8_t>(g / 2),
                255));
    }
    // The clock: the date, and the action points left this
    // turn under it (Jesse, 2026-12-24: "Ap should be
    // displayed, maybe under the clock"); debt in red.
    if (hud_nodes.clock == nullptr)
    {
        Rectangle r = at(Part::compass);
        const auto &date = info_.value.rows("date");
        const std::string_view when = date.empty() || date[0].empty() ? std::string_view("-") : std::string_view(date[0][0]);
        char ap[48];
        const auto end = v.hud.debt > 0
                             ? std::format_to_n(ap, sizeof ap - 1, "AP -{} of {}", v.hud.debt, v.hud.budget).out
                             : std::format_to_n(ap, sizeof ap - 1, "AP {} of {}", v.hud.points, v.hud.budget).out;
        const std::string_view ap_text(ap, static_cast<std::size_t>(end - ap));
        // As wide as its text needs, centred where it stands.
        const float need = std::max(p.measure_text(when).width, p.measure_text(ap_text).width) + 24.0F;
        if (need > r.width)
        {
            r.x -= (need - r.width) * 0.5F;
            r.width = need;
        }
        panel(p, r);
        const Rectangle top{r.x, r.y, r.width, r.height * 0.5F};
        const Rectangle under{r.x, r.y + r.height * 0.5F, r.width, r.height * 0.5F};
        centred(p, when, top, grey(220));
        centred(p, ap_text, under, v.hud.debt > 0 ? Color::from_rgba8(230, 80, 80, 255) : grey(200));
    }
    // The drawer tabs.
    for (const Part t :
         {Part::social_tab, Part::character_tab})
    {
        if (hud_nodes.of(t) != nullptr)
        {
            continue;
        }
        const Rectangle r = at(t);
        panel(p, r, 140);
        centred(
            p,
            t == Part::social_tab ? "S" : "C",
            r,
            grey(200));
    }
    // The minimap: the window, a dot a cell.
    if (hud_nodes.minimap == nullptr)
    {
        draw_minimap(p, at(Part::minimap));
    }
    // Choosing a target: what, and how to finish.
    const auto &ch = info_.value.rows("choosing");
    if (!ch.empty() && !ch[0].empty())
    {
        const Rectangle r = at(Part::banner);
        std::string what;
        const auto chosen = static_cast<std::size_t>(
            ch[0].size() > 1 ? to_int(ch[0][1]) : 0);
        if (chosen + 1 < ch.size()
            && ch[chosen + 1].size() > 4)
        {
            what = ch[chosen + 1][4];
        }
        static_cast<void>(wrapped_panel(
            p,
            ch[0][0] + ": " + what + ". Tap the key again; here to cancel.",
            r,
            Color::from_rgba8(255, 230, 140, 255)));
    }
    if ((v.flags
         & static_cast<std::uint16_t>(ViewFlag::activity))
        != 0)
    {
        const Rectangle r{
            ox + (width() - 300.0F) * 0.5F,
            oy + height() * 0.25F,
            300.0F,
            40.0F};
        panel(p, r, 200);
        centred(p, "Walking: tap to stop", r, grey(230));
    }
    if (toast_.showing())
    {
        const float w = std::min(560.0F, width() - 32.0F);
        const Rectangle r{
            ox + (width() - w) * 0.5F,
            oy + 140.0F,
            w,
            44.0F};
        static_cast<void>(wrapped_panel(
            p,
            toast_.text,
            r,
            Color::from_rgba8(255, 220, 140, 255)));
    }
    if ((v.flags
         & static_cast<std::uint16_t>(ViewFlag::dead))
        != 0)
    {
        const Rectangle r{
            ox + (width() - 420.0F) * 0.5F,
            oy + height() * 0.4F,
            420.0F,
            80.0F};
        panel(p, r, 240);
        centred(
            p,
            "You are dead. Settings key: Pause, Quit.",
            r,
            Color::from_rgba8(255, 120, 120, 255));
    }
}

sq::gui::DrawablePtr
PlayView::picture_of(std::string_view kind_id) const
{
    const auto colon = kind_id.find(':');
    if (colon == std::string_view::npos)
    {
        return nullptr;
    }
    const std::string kind(kind_id.substr(0, colon));
    const std::string_view id = kind_id.substr(colon + 1);
    const auto it = names_.value.by_kind.find(kind);
    if (it == names_.value.by_kind.end())
    {
        return nullptr;
    }
    for (std::uint32_t n = 0; n < it->second.size(); ++n)
    {
        if (it->second[n].full_id == id)
        {
            return std::make_shared<ThingPicture>(
                [this, kind, n](Painter &p, Rectangle r)
                { draw_cell_thing(p, kind, n, r, Color::white(), 0, 0); });
        }
    }
    return nullptr;
}

/// The minimap in `r`: the window, a dot a cell, the player's brighter
/// (play.json's `hud.minimap`, or drawn here without it).
void
PlayView::draw_minimap(Painter &p, Rectangle r) const
{
    const View &v = view_.value;
    panel(p, r, 200);
    if (v.width > 0)
    {
        const float s = std::min(
            r.width / static_cast<float>(v.width),
            r.height / static_cast<float>(v.height));
        const float mx
            = r.x
              + (r.width
                 - s * static_cast<float>(v.width))
                    * 0.5F;
        const float my
            = r.y
              + (r.height
                 - s * static_cast<float>(v.height))
                    * 0.5F;
        for (std::int32_t y = 0; y < v.height; ++y)
        {
            for (std::int32_t x = 0; x < v.width; ++x)
            {
                const ViewCell &c = v.cell(x, y, 0);
                if (c.seen() == Visibility::unseen)
                {
                    continue;
                }
                const NameRow *n = names_.value.get(
                    c.furniture != 0 ? "furniture"
                                     : "terrain",
                    c.furniture != 0 ? c.furniture
                                     : c.terrain);
                Color col = n ? color_named(n->color)
                              : grey(120);
                if (c.seen() == Visibility::remembered)
                {
                    col = scaled(col, 6, 10);
                }
                p.fill_rectangle(
                    Rectangle{
                        mx + static_cast<float>(x) * s,
                        my + static_cast<float>(y) * s,
                        s,
                        s},
                    col);
            }
        }
        const auto [px, py] = self_at();
        p.fill_rectangle(
            Rectangle{
                mx + static_cast<float>(px) * s - 1.0F,
                my + static_cast<float>(py) * s - 1.0F,
                s + 2.0F,
                s + 2.0F},
            Color::from_rgba8(255, 240, 120, 255));
    }
}

void
PlayView::draw_window_map(Painter &p, Rectangle r) const
{
    // The window, larger: the full map from memory comes
    // later (bubble-view.md section 5; decision 37).
    const View &v = view_.value;
    if (v.width == 0 || r.width <= 0.0F || r.height <= 0.0F)
    {
        return;
    }
    const float s = std::min(
        r.width / static_cast<float>(v.width),
        r.height / static_cast<float>(v.height));
    for (std::int32_t yy = 0; yy < v.height; ++yy)
    {
        for (std::int32_t xx = 0; xx < v.width; ++xx)
        {
            const ViewCell &c = v.cell(xx, yy, 0);
            if (c.seen() == Visibility::unseen)
            {
                continue;
            }
            const NameRow *n = names_.value.get(
                c.furniture != 0 ? "furniture" : "terrain",
                c.furniture != 0 ? c.furniture : c.terrain);
            Color col = n ? color_named(n->color) : grey(120);
            if (c.seen() == Visibility::remembered)
            {
                col = scaled(col, 6, 10);
            }
            p.fill_rectangle(
                Rectangle{
                    r.x + static_cast<float>(xx) * s,
                    r.y + static_cast<float>(yy) * s,
                    s,
                    s},
                col);
        }
    }
    const auto [px, py] = self_at();
    p.fill_rectangle(
        Rectangle{
            r.x + static_cast<float>(px) * s,
            r.y + static_cast<float>(py) * s,
            s,
            s},
        Color::from_rgba8(255, 240, 120, 255));
}

void
PlayView::paint(
    Painter &p,
    const Skin & /*s*/,
    float x,
    float y) const
{
    p.push_clip(Rectangle{x, y, width(), height()});
    draw_map(p, x, y);
    if (drawer_ == Drawer::closed)
    {
        draw_hud(p, x, y);
    }
    p.pop_clip();
}

void
export_crash_logs(void *context) noexcept
{
    auto *stage = static_cast<sq::Stage *>(context);
    if (stage == nullptr)
    {
        return;
    }
    sq::FileDialogOptions o;
    o.mode = sq::FileDialogMode::folder;
    o.title = "Export crash logs to";
    o.chosen = [](void *c, std::string_view path) noexcept
    {
        if (!path.empty() && c != nullptr)
        {
            static_cast<void>(
                static_cast<sq::Stage *>(c)
                    ->telegraph()
                    .do_(keys::export_crash, path));
        }
    };
    o.context = stage;
    static_cast<void>(
        sq::FileDialog::show(*stage, std::move(o)));
}

} // namespace

const std::vector<std::vector<std::string>> &
Info::rows(std::string_view name) const
{
    const auto it = sections.find(name);
    return it == sections.end() ? no_rows : it->second;
}

Info
parse_info(std::string_view text)
{
    Info out;
    parse_info_into(out, text);
    return out;
}

void
parse_info_into(Info &out, std::string_view text)
{
    out.filling.clear();
    std::pair<std::vector<std::vector<std::string>> *, std::size_t> *at = nullptr;
    std::size_t start = 0;
    while (start <= text.size())
    {
        const std::size_t end = std::min(text.find('\n', start), text.size());
        const std::string_view line = text.substr(start, end - start);
        start = end + 1;
        if (line.starts_with('#'))
        {
            const std::string_view name = line.substr(1);
            auto it = out.sections.find(name);
            if (it == out.sections.end())
            {
                it = out.sections.emplace(std::string(name), std::vector<std::vector<std::string>>{})
                         .first;
            }
            auto *rows = &it->second;
            at = nullptr;
            for (auto &f : out.filling)
            {
                at = f.first == rows ? &f : at;
            }
            if (at == nullptr)
            {
                at = &out.filling.emplace_back(rows, std::size_t{0});
            }
            continue;
        }
        if (at == nullptr || line.empty())
        {
            continue;
        }
        auto &rows = *at->first;
        if (at->second == rows.size())
        {
            rows.emplace_back();
        }
        std::vector<std::string> &fields = rows[at->second++];
        const auto count = static_cast<std::size_t>(std::count(line.begin(), line.end(), '\t')) + 1;
        if (fields.size() != count)
        {
            fields.resize(count);
        }
        std::size_t from = 0;
        for (std::string &field : fields)
        {
            const std::size_t to = std::min(line.find('\t', from), line.size());
            field.assign(line.substr(from, to - from));
            from = to + 1;
        }
    }
    // A section not sent this time is gone (has() says so);
    // the others keep only this parse's rows.
    std::erase_if(out.sections, [&out](auto &section)
    {
        for (const auto &f : out.filling)
        {
            if (f.first == &section.second)
            {
                section.second.resize(f.second);
                return false;
            }
        }
        return true;
    });
}

#if defined(SQGAME_CONSOLE)
void
ConsoleScreen::build(sq::gui::LayoutWriter &root)
{
    root.add_custom("console_view").grow();
    root.row();
    root.add<sq::gui::Button>("Close").fill_x().tap(
        sq::gui::Navigate::back);
}
#endif

namespace
{

void
navigate(void * /*context*/) noexcept
{
    Pending p = pending();
    pending() = Pending{};
    if (p.stage == nullptr)
    {
        return;
    }
    switch (p.go)
    {
        case Go::none:
            return;
        case Go::push_play:
            static_cast<void>(push_layout(*p.stage, "play"));
            break;
        case Go::replace_play:
            static_cast<void>(replace_layout(*p.stage, "play"));
            break;
        case Go::back:
            // The pause menu first, then the screen.
            while (p.stage->panes() > 0)
            {
                static_cast<void>(p.stage->close());
            }
            static_cast<void>(p.stage->back());
            return;
    }
    if (p.pause)
    {
        static_cast<void>(open_layout(*p.stage, "pause"));
    }
}

} // namespace

void
sheet_screen(std::string_view screen)
{
    if (live_play != nullptr)
    {
        live_play->open_screen_for_test(screen);
    }
}

bool
sheet_open_row(std::string_view text)
{
    if (live_play == nullptr)
    {
        return false;
    }
    InventoryPage *inv = live_play->drawer_view().inventory();
    if (inv == nullptr)
    {
        return false;
    }
    for (const InventoryTree::Node &n : inv->model().nodes())
    {
        if (n.text.starts_with(text))
        {
            inv->model().open(n.id);
            return true;
        }
    }
    return false;
}

bool
sheet_press(std::string_view label)
{
    if (live_play == nullptr)
    {
        return false;
    }
    DrawerView &d = live_play->drawer_view();
    if (d.press_sheet(label))
    {
        return true;
    }
    return d.sheet() == nullptr && d.inventory() != nullptr && d.inventory()->press(label);
}

bool
sheet_type(std::string_view text)
{
    if (live_play == nullptr)
    {
        return false;
    }
    sq::gui::Sheet *sh = live_play->drawer_view().sheet();
    if (sh == nullptr || sh->field() == nullptr)
    {
        return false;
    }
    sh->field()->set_text(text);
    return true;
}

PlaySeen
seen_play()
{
    PlaySeen out;
    PlayView *v = live_play;
    if (v == nullptr)
    {
        return out;
    }
    out.shown = true;
    for (const sq::gui::Actor *a = v; a != nullptr;
         a = a->parent())
    {
        out.x += a->x();
        out.y += a->y();
    }
    out.width = v->width();
    out.height = v->height();
    out.cell = v->cell_size();
    static constexpr std::
        array<std::pair<std::string_view, Part>, 16>
            named{{
                {"map", Part::map},
                {"key1", Part::key1},
                {"key2", Part::key2},
                {"key3", Part::key3},
                {"settings_key", Part::settings_key},
                {"action_key", Part::action_key},
                {"pad", Part::pad},
                {"log", Part::log},
                {"status", Part::status},
                {"compass", Part::compass},
                {"minimap", Part::minimap},
                {"social_tab", Part::social_tab},
                {"character_tab", Part::character_tab},
                {"pane", Part::pane},
                {"drawer", Part::drawer},
                {"banner", Part::banner},
            }};
    for (const auto &[name, part] : named)
    {
        Rectangle r = v->rect_of(part);
        r.x += out.x;
        r.y += out.y;
        out.parts.emplace(std::string(name), r);
    }
    out.view = v->view();
    out.info = v->info();
    out.drawer = static_cast<std::int32_t>(v->drawer());
    out.log_text = v->log_text();
    if (live_death != nullptr)
    {
        out.death_text = live_death->text();
    }
    if (live_calendar != nullptr)
    {
        out.calendar_text = live_calendar->text();
    }
    if (v->inspect_view().visible())
    {
        for (const sq::gui::Card *c : v->inspect_view().cards())
        {
            out.inspect_cards.push_back(c->title());
            out.inspect_actions.push_back(c->actions());
            out.inspect_pictures += c->picture() ? 1 : 0;
        }
    }
    if (v->attack_window().visible())
    {
        out.attack_texts = v->attack_window().texts();
    }
    for (const sq::gui::Card *c : v->hud_cards().cards())
    {
        std::string t = c->title();
        for (const std::string &l : c->lines())
        {
            t += "\n" + l;
        }
        out.hud_cards.push_back(std::move(t));
        sq::gui::Rectangle r{c->x(), c->y(), c->width(), c->height()};
        for (const sq::gui::Actor *a = c->parent(); a != nullptr; a = a->parent())
        {
            r.x += a->x();
            r.y += a->y();
        }
        out.hud_card_rects.push_back(r);
    }
    {
        const sq::gui::Actor *view = hud_nodes.cards != nullptr ? hud_nodes.cards : &v->hud_cards();
        sq::gui::Rectangle r{0.0F, 0.0F, view->width(), view->height()};
        for (const sq::gui::Actor *a = view; a != nullptr; a = a->parent())
        {
            r.x += a->x();
            r.y += a->y();
        }
        out.hud_cards_view = r;
        bool shown = true;
        for (const sq::gui::Actor *a = view; a != nullptr; a = a->parent())
        {
            shown = shown && a->visible();
        }
        out.hud_cards_shown = shown;
    }
    if (v->attack_window().visible())
    {
        const Rectangle k = v->rect_of(Part::key1);
        // The window's right edge is the key's middle: its left half.
        float x = k.x + k.width * 0.25F;
        float y = k.y + k.height * 0.5F;
        sq::gui::Actor *root = v;
        for (const sq::gui::Actor *a = v; a != nullptr; a = a->parent())
        {
            x += a->x();
            y += a->y();
        }
        while (root->parent() != nullptr)
        {
            root = root->parent();
        }
        x -= root->x();
        y -= root->y();
        for (const sq::gui::Actor *a = root->hit(x, y, true); a != nullptr; a = a->parent())
        {
            out.attack_over_key1 = out.attack_over_key1 || a == &v->attack_window();
        }
    }
    if (live_armour != nullptr)
    {
        out.armour_texts = live_armour->texts();
    }
    {
        const DrawerView &d = v->drawer_view();
        if (const InventoryPage *inv = d.inventory())
        {
            out.inventory_header = inv->header_text();
            out.inventory_view = static_cast<std::int32_t>(inv->view());
            const sq::gui::Tree &t = inv->tree();
            for (std::uint32_t r = 0; r < t.row_count(); ++r)
            {
                out.inventory_rows.push_back(
                    std::string(t.depth_at(r), ' ') + std::string(t.text_at(r)) + " | " + std::string(t.detail_at(r)));
            }
            out.inventory_texts = inv->texts();
        }
        if (const BodyPage *b = d.body())
        {
            out.body_cards = b->texts();
        }
        for (const auto &[title, text] : d.pages())
        {
            out.drawer_pages.emplace(title, text->text());
        }
        if (const sq::gui::Sheet *sh = d.sheet())
        {
            out.sheet_title = std::string(sh->title());
            out.sheet_buttons = d.sheet_buttons();
        }
        const sq::gui::Button &c = d.close_button();
        out.drawer_close = Rectangle{out.x + c.x(), out.y + c.y(), c.width(), c.height()};
        if (const sq::gui::TabbedPane *t = d.tabs())
        {
            if (t->tab_count() > 0)
            {
                const Rectangle r = t->tab_bounds(0);
                out.drawer_tab = Rectangle{out.x + t->x() + r.x, out.y + t->y() + r.y, r.width, r.height};
            }
            for (std::size_t i = 0; i < t->tab_count(); ++i)
            {
                out.drawer_tabs.emplace_back(t->title(i));
            }
        }
    }
    for (std::size_t k = 0; k < out.key_taps.size(); ++k)
    {
        out.key_taps[k] = v->key_tap(k);
    }
    const float ox = out.x;
    const float oy = out.y;
    out.cell_at
        = [v, ox, oy](std::int32_t wx, std::int32_t wy)
    {
        const auto [x, y] = v->cell_at(wx, wy);
        return std::pair<float, float>{ox + x, oy + y};
    };
    return out;
}

Paths
paths_of(sq::Stage &stage)
{
    Paths p;
    if (sq::files::FileSystem *f = stage.files())
    {
        p.root = f->resolve_platform_path(
            sq::files::FileType::Local,
            "");
    }
    if (p.root.empty())
    {
        p.root = std::filesystem::temp_directory_path()
                 / "sqgame";
    }
    return p;
}

void
set_test_play(std::string start_file)
{
    kept().test_play = std::move(start_file);
}

bool
console_busy() noexcept
{
    const Kept &k = kept();
    return k.console_sent.has_value()
           && std::chrono::steady_clock::now() - *k.console_sent
                  < std::chrono::seconds{10};
}

bool
install(sq::App &app)
{
    sq::Stage &stage = app.stage;
    Kept &k = kept();
    k.stage = &stage;
    k.app = &app;
    static_cast<void>(stage.custom("death_view", make_death));
    static_cast<void>(stage.custom(
        "armour_view",
        [](sq::Stage &st) -> std::unique_ptr<sq::gui::Widget>
        {
            auto view = std::make_unique<ArmourView>(st);
            live_armour = view.get();
            return view;
        }));
    static_cast<void>(stage.custom("calendar_view", make_calendar));
    static_cast<void>(stage.custom("play", make_play));
    static_cast<void>(stage.custom(
        "hud.status",
        [](sq::Stage &) -> std::unique_ptr<sq::gui::Widget> { return std::make_unique<HudStatus>(); }));
    static_cast<void>(stage.custom(
        "hud.clock",
        [](sq::Stage &) -> std::unique_ptr<sq::gui::Widget> { return std::make_unique<HudClock>(); }));
    static_cast<void>(stage.custom(
        "hud.minimap",
        [](sq::Stage &) -> std::unique_ptr<sq::gui::Widget> { return std::make_unique<HudMinimap>(); }));
    static_cast<void>(stage.custom(
        "hud.social_tab",
        [](sq::Stage &) -> std::unique_ptr<sq::gui::Widget>
        { return std::make_unique<HudTab>(hud_nodes.social_tab, "social", "S"); }));
    static_cast<void>(stage.custom(
        "hud.character_tab",
        [](sq::Stage &) -> std::unique_ptr<sq::gui::Widget>
        { return std::make_unique<HudTab>(hud_nodes.character_tab, "character", "C"); }));
    static_cast<void>(stage.custom(
        "hud.pad",
        [](sq::Stage &) -> std::unique_ptr<sq::gui::Widget>
        { return std::make_unique<HudControl<sq::gui::Joystick>>(hud_nodes.pad, Size{220.0F, 220.0F}); }));
    static constexpr std::array<std::pair<std::string_view, float>, 5> hud_keys{{
        {"hud.key1", 128.0F},
        {"hud.key2", 128.0F},
        {"hud.key3", 128.0F},
        {"hud.settings_key", 96.0F},
        {"hud.action_key", 96.0F},
    }};
    static_cast<void>(stage.custom(
        hud_keys[0].first,
        [](sq::Stage &) -> std::unique_ptr<sq::gui::Widget>
        { return std::make_unique<HudControl<sq::gui::SwipeKey>>(hud_nodes.keys[0], Size{128.0F, 128.0F}); }));
    static_cast<void>(stage.custom(
        hud_keys[1].first,
        [](sq::Stage &) -> std::unique_ptr<sq::gui::Widget>
        { return std::make_unique<HudControl<sq::gui::SwipeKey>>(hud_nodes.keys[1], Size{128.0F, 128.0F}); }));
    static_cast<void>(stage.custom(
        hud_keys[2].first,
        [](sq::Stage &) -> std::unique_ptr<sq::gui::Widget>
        { return std::make_unique<HudControl<sq::gui::SwipeKey>>(hud_nodes.keys[2], Size{128.0F, 128.0F}); }));
    static_cast<void>(stage.custom(
        hud_keys[3].first,
        [](sq::Stage &) -> std::unique_ptr<sq::gui::Widget>
        { return std::make_unique<HudControl<sq::gui::SwipeKey>>(hud_nodes.keys[3], Size{96.0F, 96.0F}); }));
    static_cast<void>(stage.custom(
        hud_keys[4].first,
        [](sq::Stage &) -> std::unique_ptr<sq::gui::Widget>
        { return std::make_unique<HudControl<sq::gui::SwipeKey>>(hud_nodes.keys[4], Size{96.0F, 96.0F}); }));
    static_cast<void>(stage.custom(
        "hud.log",
        [](sq::Stage &) -> std::unique_ptr<sq::gui::Widget> { return std::make_unique<HudLog>(); }));
    static_cast<void>(stage.custom(
        "hud.over",
        [](sq::Stage &) -> std::unique_ptr<sq::gui::Widget> { return std::make_unique<HudOver>(); }));
    static_cast<void>(stage.custom(
        "hud.cards",
        [](sq::Stage &st) -> std::unique_ptr<sq::gui::Widget> { return std::make_unique<HudCardsNode>(st); }));
#if defined(SQGAME_CONSOLE)
    static_cast<void>(stage.add<ConsoleScreen>());
    static_cast<void>(stage.custom("console_view", make_console));
#endif
    static_cast<void>(stage.custom("watch", make_watch));
    static_cast<void>(
        stage.custom("watch_title", make_watch_title));
    static_cast<void>(
        stage.custom("campaigns", make_campaigns));
    static_cast<void>(stage.custom("saves", make_saves));
    static_cast<void>(
        stage.custom("cartridges", make_cartridges));
    static_cast<void>(
        stage.custom("import_button", make_import));
    static_cast<void>(
        stage.custom("continue_button", make_continue));
    // Settings: squared's sections and the game's.
    if (!k.preferences && stage.files() != nullptr)
    {
        if (auto opened
            = sq::preferences::Preferences::open(
                *stage.files(),
                "dev.squared.sqgame");
            opened.has_value())
        {
            k.preferences.emplace(std::move(*opened));
        }
    }
    // A later launch in the same process (Android ended the last one and
    // kept the process): the preferences read through this launch's files,
    // not the last one's, which went with it (sqIDE crashed so, Dec 25).
    if (k.preferences && k.settings && stage.files() != nullptr)
    {
        k.preferences->use_files(*stage.files());
    }
    // Made again at each launch: Android can start the app
    // again in the same process, where this library's statics
    // live on but the Stage is new, and only a Settings made
    // with it registers its view there (Jesse's log, 2026-12-26:
    // "settings: no custom type of that name").
    if (k.preferences)
    {
        k.settings.reset();
        static const std::array game_entries{
            settings::left_handed,
            settings::animations,
            sq::SettingEntry::action(
                "Export crash logs...",
                export_crash_logs,
                &stage),
        };
        k.settings = std::make_unique<sq::Settings>(
            stage,
            *k.preferences);
        static_cast<void>(
            k.settings->add({.title = "Game",
                             .entries = game_entries,
                             .plugin = {},
                             .id = "game",
                             .icon = {}}));
        // The game's own settings first (Jesse's play,
        // 2026-12-24: "when one goes to settings in the game it
        // should go first to the apps settings").
        k.settings->set_app_first(true);
        // Bunker until the player picks another look in
        // Settings (decision 60): squared's look made from
        // the HUD's own colours, which Jesse liked.
        static_cast<void>(
            k.settings->set_default_look("look.bunker"));
        k.settings->apply();
        // The screen itself is the app's to add (squared's
        // Settings registers only its view): `push settings`.
        static_cast<void>(stage.add<sq::SettingsScreen>());
    }
#if defined(ANDROID) && !defined(SQUARED_CONSOLE)
    // The release build keeps a crash log too
    // (player-app.md, section 1); the debug build's Console
    // keeps its own.
    {
        const Paths crash_paths = paths_of(stage);
        std::error_code ec;
        std::filesystem::create_directories(
            crash_paths.crash(),
            ec);
        static std::string crash_file;
        crash_file
            = (crash_paths.crash() / "crash.txt").string();
        static_cast<void>(sq::console::install_crash_file(
            crash_file.c_str(),
            nullptr));
    }
#endif
    const bool started
        = app.run<GameModel>(paths_of(stage));
    static_cast<void>(push_layout(stage, "title"));
    // Test play: straight into the game the start file
    // names; the title shows only while it loads, or with
    // why it could not start.
    if (!k.test_play.empty())
    {
        static_cast<void>(stage.telegraph().do_(
            keys::test_play,
            std::string_view(k.test_play)));
    }
    return started;
}

#if defined(SQGAME_CONSOLE)

namespace
{

void
forward(
    sq::console::Console &c,
    const sq::console::Args &args,
    void * /*context*/)
{
    std::string line;
    for (std::size_t i = 0; i < args.size(); ++i)
    {
        if (i > 0)
        {
            line += ' ';
        }
        line += args.text(i);
    }
    if (Kept &k = kept(); k.stage != nullptr)
    {
        k.console_sent = std::chrono::steady_clock::now();
        static_cast<void>(k.stage->telegraph().do_(
            keys::command,
            std::string_view(line)));
    }
    else
    {
        // Typed (or sent by sqIDE's link) before the game's
        // window and model are up: said, never silently
        // dropped (Jesse's log, Dec 30: `time` before
        // "window created" had no answer).
        c.print(
            "the game is not up yet: type it again in a "
            "moment",
            sq::console::Level::warning);
    }
}

/// `commands`, answered on the console's own thread from
/// the registry: each line of the JSON a console line,
/// which sqIDE joins back up (editor-link.md section 4).
void
list_commands(
    sq::console::Console &c,
    const sq::console::Args & /*args*/,
    void * /*context*/)
{
    static const std::string text
        = debug_commands().declares();
    std::size_t at = 0;
    while (at < text.size())
    {
        const std::size_t end = text.find('\n', at);
        const std::size_t stop
            = end == std::string::npos ? text.size() : end;
        if (stop > at)
        {
            c.print(
                std::string_view(text).substr(
                    at,
                    stop - at));
        }
        at = stop + 1;
    }
}

} // namespace

std::string
console_text()
{
    return live_console != nullptr ? live_console->shown() : std::string();
}

std::uint16_t
console_columns()
{
    return live_console != nullptr ? live_console->columns() : 0;
}

void
connect_console(sq::console::Console &console)
{
    kept().console = &console;
    // Each of sqgame's commands, sent to the model whole.
    static const Registry registry = debug_commands();
    static std::vector<std::string> names;
    static std::vector<std::string> helps;
    names.clear();
    helps.clear();
    for (const Command &c : registry.all())
    {
        names.push_back(c.name);
        helps.push_back(Registry::form(c) + ": " + c.help);
    }
    for (std::size_t i = 0; i < names.size(); ++i)
    {
        // `commands`: the list is the registry's, here as
        // well as in the model, so it is printed here. Sent
        // to the model, its answer (some 20 KB) was too
        // large for the telegraph's state and came back
        // empty (Jesse, Dec 30: sqIDE asked on connect and
        // heard nothing).
        static_cast<void>(console.add(
            names[i].c_str(),
            helps[i].c_str(),
            names[i] == "commands" ? list_commands
                                   : forward));
    }
}

#endif

} // namespace sqgame::player
