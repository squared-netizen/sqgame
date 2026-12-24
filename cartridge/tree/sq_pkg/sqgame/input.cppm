// sqgame.input: one-handed input (hud.md, sections 3, 4,
// 6 and 7): swipe keys, the touch pad, binding sets and
// modes.
//
// Every key on the HUD is one swipe key type ("One button
// type to rule them all"): a tap or a swipe in one of
// eight directions, nine actions a key. Directions are
// worked out in integers: the swipe's slope is compared
// with tan 22.5 and tan 67.5 as fractions of 1000.

export module sqgame.input;

import std;
import sqgame.lists;
import sqgame.records;
import sqgame.schema;

export namespace sqgame
{

/// A swipe's direction: N 0, then clockwise to NW 7.
using Direction = std::int32_t;

/// Direction names as binding sets write them.
inline constexpr std::array<std::string_view, 8>
    direction_names{
        "n",
        "ne",
        "e",
        "se",
        "s",
        "sw",
        "w",
        "nw"};

/// What a touch on a swipe key came to.
struct Gesture
{
    /// a tap (no direction)
    bool tap = true;
    Direction direction = 0;
    /// the swipe lies clockwise of its direction's centre
    bool clockwise = false;

    friend constexpr bool
    operator==(const Gesture &, const Gesture &) = default;
};

/// The direction of a movement on the screen (y grows
/// down), in eight sectors of 45 degrees; and which side of
/// the sector's centre it lies on. None for no movement.
[[nodiscard]] std::optional<Gesture>
direction_of(std::int64_t dx, std::int64_t dy) noexcept;

/// A swipe is a touch that moved at least 28% of the
/// key's width (CleverKeys' default); less is a tap.
inline constexpr std::int32_t swipe_per_cent = 28;

/// A touch from down to up on a key `width` across.
[[nodiscard]] Gesture
recognise(
    std::int64_t width,
    std::int64_t dx,
    std::int64_t dy) noexcept;

/// The touch pad's dead zone: 12% of its width from the
/// centre (ours).
inline constexpr std::int32_t pad_dead_per_cent = 12;

/// A press on the pad at (x, y) from its centre: a step's
/// direction, or none inside the dead zone (a wait).
[[nodiscard]] std::optional<Direction>
pad_direction(
    std::int64_t width,
    std::int64_t x,
    std::int64_t y) noexcept;

/// A hold: a press of 400 ms without moving past a swipe
/// (Android's long press) shows the key's nine labels.
inline constexpr std::int32_t hold_ms = 400;

/// The pad's first repeat when held (CDDA's 300 ms).
inline constexpr std::int32_t pad_repeat_ms = 300;

/// The pad's still middle, a share of the knob's travel
/// (squared's 0.1 at first). Jesse's play, 2026-12-24: "The
/// pad is far too sensitive. It jerks and is hard to navigate
/// with, and likewise its almost impossible to wait. increase
/// the dead zone by a lot." About the centre key's size.
inline constexpr float pad_dead_zone = 0.45F;

/// The keys: three swipe keys, Settings and the Action
/// pane.
enum class KeyName : std::uint8_t
{
    one,
    two,
    three,
    settings,
    action,
};

inline constexpr std::array<std::string_view, 5>
    key_names{"1", "2", "3", "settings", "action"};

/// One key's nine actions: the tap, then N to NW.
struct KeyBindings
{
    std::array<std::string, 9> slots;

    [[nodiscard]] const std::string &
    tap() const noexcept
    {
        return slots[0];
    }

    [[nodiscard]] const std::string &
    at(Direction d) const noexcept
    {
        return slots[static_cast<std::size_t>(1 + (d & 7))];
    }

    /// The action for a gesture: a tap's, or the swipe's
    /// direction's, or the nearest bound one within one
    /// sector either side (the side the swipe leans to
    /// first). Empty when none.
    [[nodiscard]] std::string_view
    resolve(const Gesture &g) const noexcept;

    /// How many of the nine are bound.
    [[nodiscard]] std::int32_t
    bound() const noexcept;
};

/// A mode's bindings (a `binding_set` record).
struct BindingSet
{
    std::string id;
    std::string name;
    std::int32_t order = 0;
    std::array<KeyBindings, 5> keys;
    std::map<std::string, std::string, std::less<>>
        keyboard;

    [[nodiscard]] const KeyBindings &
    key(KeyName k) const noexcept
    {
        return keys[static_cast<std::size_t>(k)];
    }

    /// Every bound action, keys and keyboard.
    [[nodiscard]] std::vector<std::string>
    actions() const;
};

/// The modes of a load, in order, and which is on. Modes
/// change bindings and panels only ("Interface only").
class Modes
{
public:
    /// Every binding_set of `content`, by `order`, then id.
    [[nodiscard]] static Modes
    of(const Content &content);

    [[nodiscard]] const std::vector<BindingSet> &
    all() const noexcept
    {
        return sets_;
    }

    [[nodiscard]] bool
    empty() const noexcept
    {
        return sets_.empty();
    }

    [[nodiscard]] const BindingSet &
    current() const
    {
        return sets_.at(at_);
    }

    [[nodiscard]] std::size_t
    index() const noexcept
    {
        return at_;
    }

    void
    next() noexcept;

    void
    previous() noexcept;

    /// Choose a mode by id; false when there is none.
    bool
    choose(std::string_view id);

    /// Rebind one slot of the current mode (Settings).
    void
    rebind(
        KeyName key,
        std::int32_t slot,
        std::string action);

private:
    std::vector<BindingSet> sets_;
    std::size_t at_ = 0;
};

/// Read a binding_set record.
[[nodiscard]] BindingSet
binding_set_of(const Record &r);

} // namespace sqgame

namespace sqgame
{

std::optional<Gesture>
direction_of(std::int64_t dx, std::int64_t dy) noexcept
{
    if (dx == 0 && dy == 0)
    {
        return std::nullopt;
    }
    const std::int64_t ax = dx < 0 ? -dx : dx;
    const std::int64_t ay = dy < 0 ? -dy : dy;
    Direction d = 0;
    if (ay * 1000 < ax * 414)
    {
        d = dx > 0 ? 2 : 6;
    }
    else if (ay * 1000 > ax * 2414)
    {
        d = dy < 0 ? 0 : 4;
    }
    else if (dx > 0)
    {
        d = dy < 0 ? 1 : 3;
    }
    else
    {
        d = dy < 0 ? 7 : 5;
    }
    // Which side of the sector's centre: the cross product
    // of its centre's vector and the swipe (y down:
    // positive is clockwise).
    static constexpr std::
        array<std::array<std::int64_t, 2>, 8>
            centre{
                {{0, -1},
                 {1, -1},
                 {1, 0},
                 {1, 1},
                 {0, 1},
                 {-1, 1},
                 {-1, 0},
                 {-1, -1}}};
    const auto &c = centre[static_cast<std::size_t>(d)];
    const std::int64_t cross = c[0] * dy - c[1] * dx;
    return Gesture{false, d, cross > 0};
}

Gesture
recognise(
    std::int64_t width,
    std::int64_t dx,
    std::int64_t dy) noexcept
{
    const std::int64_t need = width * swipe_per_cent;
    if ((dx * dx + dy * dy) * 10000 < need * need)
    {
        return Gesture{};
    }
    return direction_of(dx, dy).value_or(Gesture{});
}

std::optional<Direction>
pad_direction(
    std::int64_t width,
    std::int64_t x,
    std::int64_t y) noexcept
{
    const std::int64_t dead = width * pad_dead_per_cent;
    if ((x * x + y * y) * 10000 < dead * dead)
    {
        return std::nullopt;
    }
    const auto g = direction_of(x, y);
    if (!g)
    {
        return std::nullopt;
    }
    return g->direction;
}

std::string_view
KeyBindings::resolve(const Gesture &g) const noexcept
{
    if (g.tap)
    {
        return tap();
    }
    if (!at(g.direction).empty())
    {
        return at(g.direction);
    }
    const Direction cw = (g.direction + 1) & 7;
    const Direction ccw = (g.direction + 7) & 7;
    const Direction first = g.clockwise ? cw : ccw;
    const Direction second = g.clockwise ? ccw : cw;
    if (!at(first).empty())
    {
        return at(first);
    }
    return at(second);
}

std::int32_t
KeyBindings::bound() const noexcept
{
    std::int32_t n = 0;
    for (const std::string &s : slots)
    {
        n += s.empty() ? 0 : 1;
    }
    return n;
}

std::vector<std::string>
BindingSet::actions() const
{
    std::vector<std::string> out;
    for (const KeyBindings &k : keys)
    {
        for (const std::string &s : k.slots)
        {
            if (!s.empty())
            {
                out.push_back(s);
            }
        }
    }
    for (const auto &[key, action] : keyboard)
    {
        out.push_back(action);
    }
    return out;
}

BindingSet
binding_set_of(const Record &r)
{
    BindingSet b;
    b.id = r.full_id;
    b.name = std::string(r.text("name"));
    b.order = static_cast<std::int32_t>(r.integer("order"));
    auto text = [](const JsonValue &o,
                   std::string_view k) -> std::string
    {
        const JsonValue *v = o.find(k);
        return v != nullptr && v->string_if() != nullptr
                   ? *v->string_if()
                   : std::string{};
    };
    if (const JsonValue *keys = r.field("keys");
        keys != nullptr && keys->array_if() != nullptr)
    {
        for (const JsonValue &k : *keys->array_if())
        {
            const std::string name = text(k, "key");
            for (std::size_t i = 0; i < key_names.size();
                 ++i)
            {
                if (key_names[i] != name)
                {
                    continue;
                }
                KeyBindings &kb = b.keys[i];
                kb.slots[0] = text(k, "tap");
                for (std::size_t d = 0; d < 8; ++d)
                {
                    kb.slots[d + 1]
                        = text(k, direction_names[d]);
                }
            }
        }
    }
    if (const JsonValue *kb = r.field("keyboard");
        kb != nullptr && kb->array_if() != nullptr)
    {
        for (const JsonValue &k : *kb->array_if())
        {
            b.keyboard[text(k, "key")] = text(k, "action");
        }
    }
    return b;
}

Modes
Modes::of(const Content &content)
{
    Modes m;
    for (const Record &r : content.records("binding_set"))
    {
        m.sets_.push_back(binding_set_of(r));
    }
    std::ranges::sort(
        m.sets_,
        [](const BindingSet &a, const BindingSet &b)
        {
            return a.order != b.order ? a.order < b.order
                                      : a.id < b.id;
        });
    return m;
}

void
Modes::next() noexcept
{
    if (!sets_.empty())
    {
        at_ = (at_ + 1) % sets_.size();
    }
}

void
Modes::previous() noexcept
{
    if (!sets_.empty())
    {
        at_ = (at_ + sets_.size() - 1) % sets_.size();
    }
}

bool
Modes::choose(std::string_view id)
{
    for (std::size_t i = 0; i < sets_.size(); ++i)
    {
        if (sets_[i].id == id || sets_[i].name == id)
        {
            at_ = i;
            return true;
        }
    }
    return false;
}

void
Modes::rebind(
    KeyName key,
    std::int32_t slot,
    std::string action)
{
    if (sets_.empty() || slot < 0 || slot > 8)
    {
        return;
    }
    sets_[at_]
        .keys[static_cast<std::size_t>(key)]
        .slots[static_cast<std::size_t>(slot)]
        = std::move(action);
}

} // namespace sqgame
