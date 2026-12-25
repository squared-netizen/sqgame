// sqgame.commands: the command registry and the debug
// build's commands (commands.md).
//
// One list of commands that every system adds to. A line
// typed in the Console (on the UI thread) is sent to the
// model, parsed here and run at the next turn boundary;
// what it says goes back as lines. Arguments are whole
// numbers and names: ids of a kind from the catalog,
// cells, beings, choices.
//
// Only a debug build has any of it: without SQGAME_CONSOLE
// this module exports nothing, so a release build links
// no command (Jesse, 2026-12-23: "A release build of the
// player strips out all the debug code.").

export module sqgame.commands;

import std;

#if defined(SQGAME_CONSOLE)
import sqgame.catalog;
import sqgame.coords;
import sqgame.entities;
import sqgame.game;
import sqgame.inventory;
import sqgame.lists;
import sqgame.map;
import sqgame.memory;
import sqgame.records;
import sqgame.rules;
import sqgame.session;
import sqgame.sight;
import sqgame.verbs;

export namespace sqgame
{

/// An argument's type (commands.md, section 2).
enum class ArgType : std::uint8_t
{
    integer,
    text,
    id,
    cell,
    being,
    choice,
    /// a being or a cell (inspect)
    thing,
};

struct ArgSpec
{
    std::string name;
    ArgType type = ArgType::integer;
    /// id: the kind; choice: the choices
    std::string kind;
    std::vector<std::string> choices;
    bool optional = false;
};

/// An argument, parsed.
struct Value
{
    bool given = false;
    std::int64_t integer = 0;
    std::string text;
    std::uint32_t record = 0;
    std::optional<TileAbs> cell;
    WorldId being = 0;
};

/// What a command runs with.
struct CommandContext
{
    Session &session;
    /// the cell tapped last (`there`)
    std::optional<TileAbs> there;
    /// the being being chosen (`target`)
    WorldId target = 0;
    std::vector<std::string> lines;
    /// a command asked for a save (the model saves)
    bool save = false;

    void
    say(std::string line)
    {
        lines.push_back(std::move(line));
    }
};

using Handler = std::function<
    bool(CommandContext &, std::span<const Value>)>;

struct Command
{
    std::string name;
    /// the owning system's design note
    std::int32_t system = 0;
    std::string help;
    std::vector<ArgSpec> args;
    Handler handler;
};

class Registry
{
public:
    /// Add a command; false for a bad or taken name.
    bool
    add(Command c);

    [[nodiscard]] const Command *
    find(std::string_view name) const;

    [[nodiscard]] std::span<const Command>
    all() const noexcept
    {
        return commands_;
    }

    /// Its form: `spawn <id:species> [count:int] [cell]`.
    [[nodiscard]] static std::string
    form(const Command &c);

    /// Parse and run a line; the error (with the form and
    /// the word that failed) when it can't run.
    std::expected<void, std::string>
    run(CommandContext &ctx, std::string_view line) const;

    /// What the word being typed at the end of `line` could
    /// be: a command's name, then each argument in turn.
    [[nodiscard]] std::vector<std::string>
    complete(const Catalog &catalog, std::string_view line)
        const;

    /// The list as declarations for sqIDE's Commands search
    /// (JSON, version 1).
    [[nodiscard]] std::string
    declarations() const;

    /// The list in sq.declare's shape, as the sqgame plugin
    /// declares it (sqgame-plugin.md, section 3): each
    /// command's id with `_` read as a word break
    /// (`time.set`), its console name, its help, its
    /// arguments, and `"runs_in": "play"`. What `commands`
    /// prints, so sqIDE can check the running game against
    /// the plugin (editor-link.md, section 4).
    [[nodiscard]] std::string
    declares() const;

private:
    std::vector<Command> commands_;
};

/// Split a line into words; double quotes keep spaces.
[[nodiscard]] std::vector<std::string>
words(std::string_view line);

/// The registry with Sprint 4's debug commands.
[[nodiscard]] Registry
debug_commands();

} // namespace sqgame

namespace sqgame
{

namespace
{

std::string_view
type_name(const ArgSpec &a)
{
    switch (a.type)
    {
        case ArgType::integer:
            return "int";
        case ArgType::text:
            return "text";
        case ArgType::id:
            return "id";
        case ArgType::cell:
            return "cell";
        case ArgType::being:
            return "being";
        case ArgType::choice:
            return "choice";
        case ArgType::thing:
            return "being or cell";
    }
    return "?";
}

std::string
arg_form(const ArgSpec &a)
{
    std::string inner = a.name;
    if (a.type == ArgType::id)
    {
        inner = "id:" + a.kind;
    }
    else if (
        a.type != ArgType::cell && a.type != ArgType::being
        && a.type != ArgType::thing)
    {
        inner += ":" + std::string(type_name(a));
    }
    return a.optional ? "[" + inner + "]"
                      : "<" + inner + ">";
}

std::optional<std::int64_t>
parse_int(std::string_view w)
{
    bool neg = false;
    if (!w.empty() && (w[0] == '-' || w[0] == '+'))
    {
        neg = w[0] == '-';
        w.remove_prefix(1);
    }
    int base = 10;
    if (w.starts_with("0x") || w.starts_with("0X"))
    {
        base = 16;
        w.remove_prefix(2);
    }
    if (w.empty())
    {
        return std::nullopt;
    }
    std::int64_t v = 0;
    const auto [p, ec] = std::from_chars(
        w.data(),
        w.data() + w.size(),
        v,
        base);
    if (ec != std::errc{} || p != w.data() + w.size())
    {
        return std::nullopt;
    }
    return neg ? -v : v;
}

/// A record id of `kind` from a word: a full id, or an id
/// in any cartridge's namespace when it is the only one.
std::uint32_t
record_of(
    const Content &content,
    std::string_view kind,
    std::string_view w)
{
    if (const std::uint32_t n = content.number(kind, w))
    {
        return n;
    }
    std::uint32_t found = 0;
    for (const Record &r : content.records(kind))
    {
        if (r.id == w)
        {
            if (found != 0)
            {
                return 0;
            }
            found = r.number;
        }
    }
    return found;
}

std::string
date_of(std::int64_t turn)
{
    const std::int64_t day = turn / 86400;
    const std::int64_t s = turn % 86400;
    return std::format(
        "day {}, {:02}:{:02}:{:02}",
        day + 1,
        s / 3600,
        s / 60 % 60,
        s % 60);
}

std::int64_t
resident_kb()
{
    std::ifstream statm("/proc/self/statm");
    long pages = 0;
    long resident = 0;
    statm >> pages >> resident;
    return resident * 4;
}

Handle
being_of(
    CommandContext &ctx,
    const Value &v,
    WorldId fallback)
{
    const WorldId id = v.given ? v.being : fallback;
    return ctx.session.game().store.find(id);
}

} // namespace

std::vector<std::string>
words(std::string_view line)
{
    std::vector<std::string> out;
    std::string cur;
    bool quoted = false;
    bool any = false;
    for (const char c : line)
    {
        if (c == '"')
        {
            quoted = !quoted;
            any = true;
            continue;
        }
        if (!quoted && (c == ' ' || c == '\t'))
        {
            if (any)
            {
                out.push_back(std::exchange(cur, {}));
                any = false;
            }
            continue;
        }
        cur.push_back(c);
        any = true;
    }
    if (any)
    {
        out.push_back(cur);
    }
    return out;
}

bool
Registry::add(Command c)
{
    if (c.name.empty() || !c.handler
        || std::ranges::any_of(
            c.name,
            [](char ch)
            {
                return !(
                    std::islower(
                        static_cast<unsigned char>(ch))
                    || ch == '_');
            }))
    {
        return false;
    }
    if (find(c.name) != nullptr)
    {
        return false;
    }
    commands_.push_back(std::move(c));
    return true;
}

const Command *
Registry::find(std::string_view name) const
{
    for (const Command &c : commands_)
    {
        if (c.name == name)
        {
            return &c;
        }
    }
    return nullptr;
}

std::string
Registry::form(const Command &c)
{
    std::string out = c.name;
    for (const ArgSpec &a : c.args)
    {
        out += " " + arg_form(a);
    }
    return out;
}

std::expected<void, std::string>
Registry::run(CommandContext &ctx, std::string_view line)
    const
{
    const auto w = words(line);
    if (w.empty())
    {
        return {};
    }
    const Command *c = find(w[0]);
    if (c == nullptr)
    {
        return std::unexpected(
            std::format(
                "no command {} (help lists them)",
                w[0]));
    }
    Game &g = ctx.session.game();
    const Content &content = g.catalog.content();
    std::vector<Value> values(c->args.size());
    std::size_t at = 1;
    auto fail = [&](std::string why)
    {
        return std::unexpected(form(*c) + ": " + why);
    };
    for (std::size_t i = 0; i < c->args.size(); ++i)
    {
        const ArgSpec &a = c->args[i];
        Value &v = values[i];
        if (at >= w.size())
        {
            if (!a.optional)
            {
                return fail(
                    std::format(
                        "{} is missing",
                        arg_form(a)));
            }
            continue;
        }
        const std::string &word = w[at];
        switch (a.type)
        {
            case ArgType::integer:
            {
                const auto n = parse_int(word);
                if (!n)
                {
                    return fail(
                        std::format(
                            "\"{}\" is not a whole number",
                            word));
                }
                v.integer = *n;
                ++at;
                break;
            }
            case ArgType::text:
                v.text = word;
                ++at;
                break;
            case ArgType::id:
                v.record = record_of(content, a.kind, word);
                if (v.record == 0)
                {
                    return fail(
                        std::format(
                            "\"{}\" is not a {}",
                            word,
                            a.kind));
                }
                v.text = word;
                ++at;
                break;
            case ArgType::choice:
                if (std::ranges::find(a.choices, word)
                    == a.choices.end())
                {
                    return fail(
                        std::format(
                            "\"{}\" is not one of {}",
                            word,
                            a.choices.size()));
                }
                v.text = word;
                ++at;
                break;
            case ArgType::being:
            case ArgType::thing:
            case ArgType::cell:
            {
                const bool cellish
                    = a.type != ArgType::being;
                const bool beingish
                    = a.type != ArgType::cell;
                if (beingish && word == "me")
                {
                    v.being = ctx.session.player_id();
                    ++at;
                    break;
                }
                if (beingish && word == "target")
                {
                    if (ctx.target == 0)
                    {
                        return fail(
                            "no target is being chosen");
                    }
                    v.being = ctx.target;
                    ++at;
                    break;
                }
                if (cellish && word == "here")
                {
                    v.cell = ctx.session.where().cell;
                    ++at;
                    break;
                }
                if (cellish && word == "there")
                {
                    if (!ctx.there)
                    {
                        return fail(
                            "no cell has been tapped");
                    }
                    v.cell = ctx.there;
                    ++at;
                    break;
                }
                if (cellish && at + 2 < w.size() + 0
                    && parse_int(word)
                    && parse_int(w[at + 1])
                    && parse_int(w[at + 2]))
                {
                    v.cell = TileAbs{
                        static_cast<std::int32_t>(
                            *parse_int(word)),
                        static_cast<std::int32_t>(
                            *parse_int(w[at + 1])),
                        static_cast<std::int8_t>(
                            *parse_int(w[at + 2]))};
                    at += 3;
                    break;
                }
                if (beingish)
                {
                    const auto n = parse_int(word);
                    if (n && *n > 0
                        && g.store.alive(g.store.find(
                            static_cast<WorldId>(*n))))
                    {
                        v.being = static_cast<WorldId>(*n);
                        ++at;
                        break;
                    }
                }
                return fail(
                    std::format(
                        "\"{}\" is not a {}",
                        word,
                        type_name(a)));
            }
        }
        v.given = true;
    }
    if (at < w.size())
    {
        return fail(
            std::format(
                "\"{}\" is one word too many",
                w[at]));
    }
    if (!c->handler(ctx, values))
    {
        return std::unexpected(c->name + ": failed");
    }
    return {};
}

std::vector<std::string>
Registry::complete(
    const Catalog &catalog,
    std::string_view line) const
{
    std::vector<std::string> out;
    auto w = words(line);
    const bool fresh = line.empty() || line.back() == ' ';
    if (fresh)
    {
        w.emplace_back();
    }
    if (w.size() <= 1)
    {
        const std::string_view prefix
            = w.empty() ? std::string_view{}
                        : std::string_view(w[0]);
        for (const Command &c : commands_)
        {
            if (c.name.starts_with(prefix))
            {
                out.push_back(c.name);
            }
        }
        return out;
    }
    const Command *c = find(w[0]);
    if (c == nullptr)
    {
        return out;
    }
    // Which argument the last word is (cells take three).
    std::size_t word = 1;
    const ArgSpec *arg = nullptr;
    for (const ArgSpec &a : c->args)
    {
        if (word == w.size() - 1)
        {
            arg = &a;
            break;
        }
        const bool numeric = parse_int(w[word]).has_value();
        word
            += (a.type == ArgType::cell && numeric) ? 3 : 1;
        if (word > w.size() - 1)
        {
            break;
        }
    }
    if (arg == nullptr)
    {
        return out;
    }
    const std::string &prefix = w.back();
    auto offer = [&](std::string_view s)
    {
        if (s.starts_with(prefix))
        {
            out.emplace_back(s);
        }
    };
    switch (arg->type)
    {
        case ArgType::id:
            for (const Record &r :
                 catalog.content().records(arg->kind))
            {
                offer(r.full_id);
            }
            break;
        case ArgType::choice:
            for (const std::string &s : arg->choices)
            {
                offer(s);
            }
            break;
        case ArgType::cell:
            offer("here");
            offer("there");
            break;
        case ArgType::being:
            offer("me");
            offer("target");
            break;
        case ArgType::thing:
            offer("me");
            offer("target");
            offer("here");
            offer("there");
            break;
        default:
            break;
    }
    return out;
}

std::string
Registry::declarations() const
{
    std::string out = "{\"format\": \"sqgame-commands\", "
                      "\"version\": 1, \"commands\": [";
    bool first = true;
    auto quote = [](std::string_view s)
    {
        std::string q = "\"";
        for (const char c : s)
        {
            if (c == '"' || c == '\\')
            {
                q.push_back('\\');
            }
            q.push_back(c);
        }
        return q + "\"";
    };
    for (const Command &c : commands_)
    {
        out += first ? "\n  " : ",\n  ";
        first = false;
        out += std::format(
            "{{\"name\": {}, \"system\": {}, \"help\": {}, "
            "\"form\": {}, \"args\": [",
            quote(c.name),
            c.system,
            quote(c.help),
            quote(form(c)));
        bool f = true;
        for (const ArgSpec &a : c.args)
        {
            out += f ? "" : ", ";
            f = false;
            out += std::format(
                "{{\"name\": {}, \"type\": {}, \"kind\": "
                "{}, \"optional\": {}}}",
                quote(a.name),
                quote(type_name(a)),
                quote(a.kind),
                a.optional ? "true" : "false");
        }
        out += "]}";
    }
    return out + "\n]}\n";
}

std::string
Registry::declares() const
{
    auto quote = [](std::string_view text)
    {
        std::string q = "\"";
        for (const char c : text)
        {
            if (c == '"' || c == '\\')
            {
                q.push_back('\\');
            }
            q.push_back(c);
        }
        return q + "\"";
    };
    std::string out = "{\"command\": [";
    bool first = true;
    for (const Command &c : commands_)
    {
        std::string id = c.name;
        std::ranges::replace(id, '_', '.');
        out += first ? "\n  " : ",\n  ";
        first = false;
        out += std::format(
            "{{\"id\": {}, \"console\": {}, \"summary\": {}, "
            "\"form\": {}, \"runs_in\": \"play\", "
            "\"arguments\": [",
            quote(id),
            quote(c.name),
            quote(c.help),
            quote(form(c)));
        bool f = true;
        for (const ArgSpec &a : c.args)
        {
            out += f ? "" : ", ";
            f = false;
            out += std::format(
                "{{\"name\": {}, \"type\": {}, "
                "\"game_type\": {}, \"required\": {}}}",
                quote(a.name),
                quote(a.type == ArgType::integer ? "integer" : "string"),
                quote(a.type == ArgType::id
                          ? "id:" + a.kind
                          : std::string(type_name(a))),
                a.optional ? "false" : "true");
        }
        out += "]}";
    }
    return out + "\n]}\n";
}

Registry
debug_commands()
{
    Registry r;
    const auto arg = [](std::string name,
                        ArgType t,
                        bool optional = false,
                        std::string kind = {})
    {
        ArgSpec a;
        a.name = std::move(name);
        a.type = t;
        a.optional = optional;
        a.kind = std::move(kind);
        return a;
    };
    r.add(
        Command{
            "spawn",
            7,
            "make beings: a species, how many, where "
            "(beside you)",
            {arg("species", ArgType::id, false, "species"),
             arg("count", ArgType::integer, true),
             arg("cell", ArgType::cell, true)},
            [](CommandContext &ctx,
               std::span<const Value> v)
            {
                Game &g = ctx.session.game();
                const Location here = ctx.session.where();
                const std::int64_t n
                    = v[1].given ? std::clamp<std::int64_t>(
                                       v[1].integer,
                                       1,
                                       200)
                                 : 1;
                const TileAbs base
                    = v[2].given ? *v[2].cell
                                 : here.cell + headings[2];
                for (std::int64_t i = 0; i < n; ++i)
                {
                    const TileAbs at{
                        base.x
                            + static_cast<std::int32_t>(
                                i % 8),
                        base.y
                            + static_cast<std::int32_t>(
                                i / 8),
                        base.z};
                    const Handle h = g.spawn(
                        v[0].record,
                        on_grid(here.grid, at),
                        2);
                    ctx.say(
                        std::format(
                            "spawned {} #{} at {} {} {}",
                            v[0].text,
                            g.store.id(h),
                            at.x,
                            at.y,
                            at.z));
                }
                return true;
            }});
    r.add(
        Command{
            "give",
            8,
            "put items in a being's pockets (yours unless "
            "named)",
            {arg("item", ArgType::id, false, "item"),
             arg("count", ArgType::integer, true),
             arg("being", ArgType::being, true)},
            [](CommandContext &ctx,
               std::span<const Value> v)
            {
                Game &g = ctx.session.game();
                const Handle who = being_of(
                    ctx,
                    v[2],
                    ctx.session.player_id());
                if (!g.store.alive(who))
                {
                    ctx.say("no such being");
                    return false;
                }
                const auto n = static_cast<std::uint32_t>(
                    v[1].given ? std::clamp<std::int64_t>(
                                     v[1].integer,
                                     1,
                                     100000)
                               : 1);
                const Handle it = g.spawn_item(
                    v[0].record,
                    g.store.place(g.store.outermost(who)),
                    n);
                // Where it fits (items.md version 2: every
                // item in one place), else at their feet.
                if (const auto to = stow_spot(g, who, it))
                {
                    g.store.move(it, to->to);
                }
                ctx.say(
                    std::format(
                        "gave {} {} (#{})",
                        n,
                        v[0].text,
                        g.store.id(it)));
                return true;
            }});
    r.add(
        Command{
            "teleport",
            7,
            "move a being (you unless named) to a cell",
            {arg("cell", ArgType::cell),
             arg("being", ArgType::being, true)},
            [](CommandContext &ctx,
               std::span<const Value> v)
            {
                Game &g = ctx.session.game();
                const Handle who = being_of(
                    ctx,
                    v[1],
                    ctx.session.player_id());
                if (!g.store.alive(who))
                {
                    ctx.say("no such being");
                    return false;
                }
                const Location here = g.store.place(who);
                if (g.store.move(
                        who,
                        on_grid(here.grid, *v[0].cell))
                    != MoveError::none)
                {
                    ctx.say("can't put it there");
                    return false;
                }
                ctx.say(
                    std::format(
                        "moved #{} to {} {} {}",
                        g.store.id(who),
                        v[0].cell->x,
                        v[0].cell->y,
                        v[0].cell->z));
                return true;
            }});
    r.add(
        Command{
            "kill",
            11,
            "kill a being",
            {arg("being", ArgType::being)},
            [](CommandContext &ctx,
               std::span<const Value> v)
            {
                Game &g = ctx.session.game();
                const Handle who = being_of(ctx, v[0], 0);
                if (!g.is_living(who))
                {
                    ctx.say("no living being there");
                    return false;
                }
                g.kill(who, 0);
                ctx.say(
                    std::format("killed #{}", v[0].being));
                return true;
            }});
    r.add(
        Command{
            "heal",
            11,
            "fill a being's pools and clear its conditions",
            {arg("being", ArgType::being, true)},
            [](CommandContext &ctx,
               std::span<const Value> v)
            {
                Game &g = ctx.session.game();
                const Handle who = being_of(
                    ctx,
                    v[0],
                    ctx.session.player_id());
                Pools *p = g.store.get<Pools>(who);
                if (p == nullptr)
                {
                    ctx.say("no such being");
                    return false;
                }
                for (Pool *x :
                     {&p->hp,
                      &p->pdc,
                      &p->stamina,
                      &p->focus,
                      &p->energy})
                {
                    x->fill();
                }
                if (Conditions *c
                    = g.store.get<Conditions>(who))
                {
                    c->list.clear();
                }
                ctx.say(
                    std::format(
                        "healed #{}",
                        g.store.id(who)));
                return true;
            }});
    {
        ArgSpec which = arg("what", ArgType::choice);
        which.choices
            = {"iq",
               "will",
               "affinity",
               "strength",
               "endurance",
               "dexterity",
               "beauty",
               "speed",
               "hp",
               "pdc",
               "stamina",
               "focus",
               "energy"};
        r.add(
            Command{
                "set",
                12,
                "set an attribute (its current score) or a "
                "pool",
                {arg("being", ArgType::being),
                 which,
                 arg("value", ArgType::integer)},
                [](CommandContext &ctx,
                   std::span<const Value> v)
                {
                    Game &g = ctx.session.game();
                    const Handle who
                        = being_of(ctx, v[0], 0);
                    Sheet *sh = g.store.get<Sheet>(who);
                    Pools *p = g.store.get<Pools>(who);
                    if (sh == nullptr || p == nullptr)
                    {
                        ctx.say("no such being");
                        return false;
                    }
                    const auto n
                        = static_cast<std::int32_t>(
                            std::clamp<std::int64_t>(
                                v[2].integer,
                                -100000,
                                100000));
                    const std::string &w = v[1].text;
                    if (const auto attr = attr_of(w))
                    {
                        sh->current.set(
                            *attr,
                            std::clamp(n, 0, 100));
                    }
                    else
                    {
                        Pool *x
                            = w == "hp"        ? &p->hp
                              : w == "pdc"     ? &p->pdc
                              : w == "stamina" ? &p->stamina
                              : w == "focus"   ? &p->focus
                                               : &p->energy;
                        x->cur = std::min(n, x->max);
                    }
                    ctx.say(
                        std::format(
                            "#{} {} = {}",
                            g.store.id(who),
                            w,
                            n));
                    return true;
                }});
    }
    r.add(
        Command{
            "time",
            6,
            "the game's date and time",
            {},
            [](CommandContext &ctx, std::span<const Value>)
            {
                ctx.say(date_of(ctx.session.game().turn));
                return true;
            }});
    r.add(
        Command{
            "time_set",
            6,
            "set the clock to a turn (seconds since the "
            "first day began)",
            {arg("turn", ArgType::integer)},
            [](CommandContext &ctx,
               std::span<const Value> v)
            {
                ctx.session.game().turn
                    = std::max<std::int64_t>(
                        0,
                        v[0].integer);
                ctx.say(date_of(ctx.session.game().turn));
                return true;
            }});
    r.add(
        Command{
            "time_step",
            6,
            "let turns pass, everyone acting (you wait)",
            {arg("turns", ArgType::integer)},
            [](CommandContext &ctx,
               std::span<const Value> v)
            {
                Session &s = ctx.session;
                const std::int64_t n
                    = std::clamp<std::int64_t>(
                        v[0].integer,
                        1,
                        86400);
                Act w;
                w.verb = Verb::wait;
                for (std::int64_t i = 0; i < n && !s.dead();
                     ++i)
                {
                    s.run();
                    (void)s.act(w);
                    s.run();
                }
                ctx.say(date_of(s.game().turn));
                return true;
            }});
    r.add(
        Command{
            "reveal",
            14,
            "add the cells within a radius to your memory "
            "(none: the whole site the game began in)",
            {arg("radius", ArgType::integer, true)},
            [](CommandContext &ctx,
               std::span<const Value> v)
            {
                Session &s = ctx.session;
                if (!v[0].given)
                {
                    if (s.site().width == 0)
                    {
                        ctx.say("this game has no site to reveal; "
                                "give a radius");
                        return false;
                    }
                    ctx.say(std::format(
                        "revealed {} cells of {}",
                        s.reveal_site(),
                        s.site().id));
                    return true;
                }
                const Location here = s.where();
                const auto r = static_cast<std::int32_t>(
                    std::clamp<std::int64_t>(
                        v[0].integer,
                        1,
                        512));
                std::int64_t n = 0;
                for (std::int32_t y = -r; y <= r; ++y)
                {
                    for (std::int32_t x = -r; x <= r; ++x)
                    {
                        const TileAbs t{
                            here.cell.x + x,
                            here.cell.y + y,
                            here.cell.z};
                        s.memory().remember(
                            here.grid,
                            t,
                            as_remembered(
                                s.game(),
                                here.grid,
                                t));
                        ++n;
                    }
                }
                ctx.say(
                    std::format("revealed {} cells", n));
                return true;
            }});
    r.add(
        Command{
            "fov",
            14,
            "what a being sees now: how many cells, and "
            "the hostiles among them",
            {arg("being", ArgType::being)},
            [](CommandContext &ctx,
               std::span<const Value> v)
            {
                Game &g = ctx.session.game();
                const Handle who = being_of(ctx, v[0], 0);
                if (!g.is_living(who))
                {
                    ctx.say("no living being there");
                    return false;
                }
                const Viewer view = viewer_of(g, who);
                const std::int32_t side
                    = 2 * std::max(1, view.range) + 1;
                const Sight s = look(g, view, side, side);
                ctx.say(
                    std::format(
                        "#{} sees {} cells (range {}, "
                        "night {})",
                        g.store.id(who),
                        s.count(),
                        view.range,
                        view.night));
                return true;
            }});
    r.add(
        Command{
            "inspect",
            7,
            "every component of a being, or what a cell "
            "holds",
            {arg("thing", ArgType::thing)},
            [](CommandContext &ctx,
               std::span<const Value> v)
            {
                Game &g = ctx.session.game();
                if (v[0].cell)
                {
                    const Location here
                        = ctx.session.where();
                    const Cell c
                        = g.cell(here.grid, *v[0].cell);
                    ctx.say(
                        std::format(
                            "cell {} {} {}: terrain {} "
                            "furniture {} light {} state "
                            "{} flags {:#x}",
                            v[0].cell->x,
                            v[0].cell->y,
                            v[0].cell->z,
                            c.terrain
                                ? g.catalog
                                      .terrain(c.terrain)
                                      .id
                                : std::string("none"),
                            c.furniture
                                ? g.catalog
                                      .furniture(
                                          c.furniture)
                                      .id
                                : std::string("none"),
                            int(c.light),
                            int(c.state),
                            c.flags));
                    for (const Handle h :
                         g.store.at(here.grid, *v[0].cell))
                    {
                        ctx.say(
                            std::format(
                                "  #{}",
                                g.store.id(h)));
                    }
                    return true;
                }
                const Handle h = being_of(ctx, v[0], 0);
                if (!g.store.alive(h))
                {
                    ctx.say("no such being");
                    return false;
                }
                const auto b = g.store.bytes_of(h);
                ctx.say(
                    std::format(
                        "#{}: {} bytes of components, {} "
                        "on the heap",
                        g.store.id(h),
                        b.components,
                        b.heap));
                if (const Pools *p = g.store.get<Pools>(h))
                {
                    ctx.say(
                        std::format(
                            "  HP {}/{} PDC {}/{} stamina "
                            "{}/{} focus {}/{}",
                            p->hp.cur,
                            p->hp.max,
                            p->pdc.cur,
                            p->pdc.max,
                            p->stamina.cur,
                            p->stamina.max,
                            p->focus.cur,
                            p->focus.max));
                }
                if (const ActorState *a
                    = g.store.get<ActorState>(h))
                {
                    ctx.say(
                        std::format(
                            "  points {} of {}, faction {}",
                            a->points,
                            a->budget,
                            a->faction));
                }
                if (const Sheet *s = g.store.get<Sheet>(h))
                {
                    std::string attrs = "  ";
                    for (std::size_t i = 0; i < attr_count;
                         ++i)
                    {
                        const auto a = static_cast<Attr>(i);
                        attrs += std::format(
                            "{} {} ",
                            attr_name(a),
                            s->current[a]);
                    }
                    ctx.say(attrs);
                }
                for (const Held &x : g.store.held_by(h))
                {
                    const Item *it
                        = g.store.get<Item>(x.what);
                    ctx.say(
                        std::format(
                            "  holds #{} {}",
                            g.store.id(x.what),
                            it ? g.catalog.item(it->kind).id
                               : std::string("?")));
                }
                return true;
            }});
    r.add(
        Command{
            "mind",
            21,
            "a being's last decisions (turns tracing on)",
            {arg("being", ArgType::being)},
            [](CommandContext &ctx,
               std::span<const Value> v)
            {
                Game &g = ctx.session.game();
                const Handle h = being_of(ctx, v[0], 0);
                g.tracing = true;
                const Mind *m = g.store.get<Mind>(h);
                if (m == nullptr)
                {
                    ctx.say(
                        "tracing is on; that being has no "
                        "full mind");
                    return true;
                }
                ctx.say(
                    std::format(
                        "#{}: {} traces kept; fear {}",
                        g.store.id(h),
                        m->traces.size(),
                        m->fear));
                for (const auto &t : m->traces)
                {
                    ctx.say(
                        std::format(
                            "  turn {}: {} lines",
                            t.turn,
                            t.lines.size()));
                }
                return true;
            }});
    r.add(
        Command{
            "god",
            11,
            "you take no damage (again: you do)",
            {},
            [](CommandContext &ctx, std::span<const Value>)
            {
                Game &g = ctx.session.game();
                g.god = g.god == ctx.session.player_id()
                            ? 0
                            : ctx.session.player_id();
                ctx.say(
                    g.god != 0 ? "god mode on"
                               : "god mode off");
                return true;
            }});
    r.add(
        Command{
            "walk_through",
            7,
            "you walk through walls and closed doors (again: "
            "you don't)",
            {},
            [](CommandContext &ctx, std::span<const Value>)
            {
                Game &g = ctx.session.game();
                g.walk_through
                    = g.walk_through == ctx.session.player_id()
                          ? 0
                          : ctx.session.player_id();
                ctx.say(
                    g.walk_through != 0 ? "walking through walls"
                                        : "walls stop you again");
                return true;
            }});
    r.add(
        Command{
            "stats",
            16,
            "memory and the game's size",
            {},
            [](CommandContext &ctx, std::span<const Value>)
            {
                Game &g = ctx.session.game();
                ctx.say(
                    std::format(
                        "resident {} KiB; {} entities in "
                        "{} KiB of tables; {} cells "
                        "remembered; turn {}",
                        resident_kb(),
                        g.store.count(),
                        g.store.bytes() / 1024,
                        ctx.session.memory().count(),
                        g.turn));
                return true;
            }});
    r.add(
        Command{
            "commands",
            19,
            "every command, as JSON, for sqIDE (editor-link.md)",
            {},
            [](CommandContext &ctx, std::span<const Value>)
            {
                // The whole list, each line of it a console
                // line: sqIDE joins them back up.
                const std::string text = debug_commands().declares();
                std::size_t at = 0;
                while (at < text.size())
                {
                    const std::size_t end = text.find('\n', at);
                    const std::size_t stop
                        = end == std::string::npos ? text.size() : end;
                    if (stop > at)
                    {
                        ctx.say(text.substr(at, stop - at));
                    }
                    at = stop + 1;
                }
                return true;
            }});
    r.add(
        Command{
            "save",
            15,
            "save the game at the next boundary",
            {},
            [](CommandContext &ctx, std::span<const Value>)
            {
                ctx.save = true;
                ctx.say("saving");
                return true;
            }});
    return r;
}

} // namespace sqgame
#endif
