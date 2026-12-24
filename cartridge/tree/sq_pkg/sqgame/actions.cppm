// sqgame.actions: what the HUD's bindings name (hud.md,
// section 6), and the choosing of targets.
//
// An action is a verb from the verb table with its
// parameters, an activity of the session (rest), or a
// screen of the interface (the inventory, the map). A verb
// that needs a target offers its choices: the verb's own
// check decides which are valid, nearest first. A refused
// act costs nothing and its reason goes to the log.

export module sqgame.actions;

import std;
import sqgame.catalog;
import sqgame.combat;
import sqgame.coords;
import sqgame.entities;
import sqgame.game;
import sqgame.lists;
import sqgame.map;
import sqgame.memory;
import sqgame.session;
import sqgame.sight;
import sqgame.verbs;

export namespace sqgame
{

/// What an action does.
enum class ActionKind : std::uint8_t
{
    /// a verb's act
    verb,
    /// the session's (rest, toggle running, interact)
    game,
    /// a screen or pane of the interface
    screen,
    /// named, not in this sprint: refused with a reason
    later,
};

/// What an action's verb takes.
enum class TargetKind : std::uint8_t
{
    none,
    /// a being in sight
    being,
    /// something the actor holds
    held,
    /// something on the ground within reach
    ground,
    /// a cell next to the actor (a door)
    adjacent,
    /// a cell in sight or remembered
    cell,
    /// a direction (peek)
    direction,
    /// a stance
    stance,
    /// the session decides (interact)
    context,
};

struct ActionInfo
{
    std::string_view name;
    ActionKind kind = ActionKind::verb;
    Verb verb = Verb::wait;
    TargetKind target = TargetKind::none;
    /// one line for the help view and Settings
    std::string_view help;
};

/// Every action a binding may name, in a fixed order.
[[nodiscard]] std::span<const ActionInfo>
actions();

/// An action by name, or null.
[[nodiscard]] const ActionInfo *
action(std::string_view name);

/// One thing an action could be done to.
struct TargetChoice
{
    Act act;
    /// what it is: a being or an item (0: a cell)
    WorldId what = 0;
    TileAbs cell;
    /// steps from the actor
    std::int32_t distance = 0;
    /// the verb's check passes
    bool valid = true;
    Reason reason = Reason::none;
};

/// The choices for an action now, valid ones first and
/// nearest first. A verb with no target gives one choice.
[[nodiscard]] std::vector<TargetChoice>
choices(Session &s, const ActionInfo &a);

/// Do a choice: the act through the session, or the
/// session's own part.
Answer
perform(
    Session &s,
    const ActionInfo &a,
    const TargetChoice &c);

/// Do an action that takes no target, or its first valid
/// choice; why not, when it can't.
Answer
perform(Session &s, std::string_view name);

/// One attack a being can make now at a cell: the attack
/// window's line (Jesse, 2026-12-24: "What the options the
/// user is presented with depends on what the pc has
/// equiped, what stance they are in etc.").
struct AttackOption
{
    /// what the window shows ("Fist", "Power kick", "Fire")
    std::string label;
    /// the same line from turn to turn, for the player's
    /// order and hiding (the label without "(now)")
    std::string key;
    Act act;
    /// its action points
    std::int32_t cost = 0;
    /// the verb's check passes at that cell now
    bool valid = false;
    Reason reason = Reason::none;
    /// the player hid it from the window
    bool hidden = false;
};

/// The player character's attacks at a cell: the wielded
/// weapon's (or the first natural attack), each other natural
/// attack, each as a power attack too, and a shot when a
/// ranged weapon is wielded. Each is checked against what is
/// in the cell: a being, else a thing, else the cell itself
/// (a smash).
[[nodiscard]] std::vector<AttackOption>
attack_options(Session &s, TileAbs at);

} // namespace sqgame

namespace sqgame
{

namespace
{

constexpr std::array<ActionInfo, 37> table{{
    {"wait",
     ActionKind::verb,
     Verb::wait,
     TargetKind::none,
     "end the turn"},
    {"attack",
     ActionKind::verb,
     Verb::attack,
     TargetKind::being,
     "attack a being in reach, or smash a thing or a cell"},
    {"power_attack",
     ActionKind::verb,
     Verb::attack,
     TargetKind::being,
     "a power attack: triple stamina, double damage"},
    {"fire",
     ActionKind::verb,
     Verb::fire,
     TargetKind::being,
     "fire the weapon in hand"},
    {"aim",
     ActionKind::verb,
     Verb::aim,
     TargetKind::being,
     "aim at a being"},
    {"throw",
     ActionKind::later,
     Verb::throw_,
     TargetKind::cell,
     "throw something"},
    {"reload",
     ActionKind::verb,
     Verb::reload,
     TargetKind::held,
     "reload a weapon or magazine"},
    {"unload",
     ActionKind::verb,
     Verb::unload,
     TargetKind::held,
     "unload a weapon or magazine"},
    {"wield",
     ActionKind::verb,
     Verb::wield,
     TargetKind::held,
     "take something in hand"},
    {"unwield",
     ActionKind::verb,
     Verb::unwield,
     TargetKind::none,
     "put away what is in hand"},
    {"wear",
     ActionKind::verb,
     Verb::wear,
     TargetKind::held,
     "put something on"},
    {"take_off",
     ActionKind::verb,
     Verb::take_off,
     TargetKind::held,
     "take something off"},
    {"pick_up",
     ActionKind::verb,
     Verb::pick_up,
     TargetKind::ground,
     "pick something up"},
    {"drop",
     ActionKind::verb,
     Verb::drop,
     TargetKind::held,
     "drop something"},
    {"open",
     ActionKind::verb,
     Verb::open,
     TargetKind::adjacent,
     "open a door"},
    {"close",
     ActionKind::verb,
     Verb::close,
     TargetKind::adjacent,
     "close a door"},
    {"stance",
     ActionKind::verb,
     Verb::stance,
     TargetKind::stance,
     "choose how to react"},
    {"inspect",
     ActionKind::verb,
     Verb::inspect,
     TargetKind::cell,
     "say what something is (x)"},
    {"look",
     ActionKind::verb,
     Verb::peek,
     TargetKind::direction,
     "look past a corner (X)"},
    {"first_aid",
     ActionKind::verb,
     Verb::first_aid,
     TargetKind::being,
     "treat wounds"},
    {"interact",
     ActionKind::game,
     Verb::wait,
     TargetKind::context,
     "open, close or pick up what is beside you"},
    {"rest",
     ActionKind::game,
     Verb::wait,
     TargetKind::none,
     "rest until something happens"},
    {"toggle_run",
     ActionKind::game,
     Verb::move,
     TargetKind::none,
     "walk or run"},
    {"use",
     ActionKind::later,
     Verb::wait,
     TargetKind::held,
     "use something (a later sprint)"},
    {"activate",
     ActionKind::later,
     Verb::wait,
     TargetKind::held,
     "switch something on (a later sprint)"},
    {"inventory",
     ActionKind::screen,
     Verb::wait,
     TargetKind::none,
     "the inventory"},
    {"save",
     ActionKind::screen,
     Verb::wait,
     TargetKind::none,
     "save the game"},
    {"console",
     ActionKind::screen,
     Verb::wait,
     TargetKind::none,
     "the debug console (debug builds)"},
    {"map",
     ActionKind::screen,
     Verb::wait,
     TargetKind::none,
     "the full map"},
    {"log",
     ActionKind::screen,
     Verb::wait,
     TargetKind::none,
     "the full log"},
    {"character",
     ActionKind::screen,
     Verb::wait,
     TargetKind::none,
     "the character sheet"},
    {"social",
     ActionKind::screen,
     Verb::wait,
     TargetKind::none,
     "the social sheet"},
    {"mode_next",
     ActionKind::screen,
     Verb::wait,
     TargetKind::none,
     "the next mode"},
    {"mode_previous",
     ActionKind::screen,
     Verb::wait,
     TargetKind::none,
     "the mode before"},
    {"settings",
     ActionKind::screen,
     Verb::wait,
     TargetKind::none,
     "Settings"},
    {"action_pane",
     ActionKind::screen,
     Verb::wait,
     TargetKind::none,
     "the Action pane"},
    {"pause",
     ActionKind::screen,
     Verb::wait,
     TargetKind::none,
     "the pause menu"},
}};

Act
base(Session &s, Verb v)
{
    Act a;
    a.verb = v;
    a.actor = s.player_id();
    return a;
}

void
add(Session &s,
    std::vector<TargetChoice> &out,
    Act a,
    WorldId what,
    TileAbs cell)
{
    Game &g = s.game();
    TargetChoice c;
    c.act = a;
    c.what = what;
    c.cell = cell;
    c.distance = Game::steps(s.where().cell, cell);
    const ActCheck k = can(g, a);
    c.valid = k.ok();
    c.reason = k.reason;
    if (k.reason == Reason::not_enough_points)
    {
        // Valid if a whole turn's points would do: the
        // session runs it first in the next turn.
        ActorState *st
            = g.store.get<ActorState>(s.player());
        const std::int32_t left = st->points;
        st->points = g.budget(s.player());
        c.valid = can(g, a).ok();
        st->points = left;
    }
    out.push_back(c);
}

bool
is_door(const Game &g, std::uint32_t grid, TileAbs t)
{
    const Cell c = g.cell(grid, t);
    const auto &tr = g.terrain_of(c);
    return tr.opens_to != 0 || tr.closes_to != 0;
}

/// Attack's choices (Jesse, 2026-12-23): the opponents in
/// reach first, hostile ones before the rest; never a being
/// out of reach; then anything else in reach to smash:
/// things on the ground, and each cell around (its
/// furniture, else its terrain), on the actor's storey.
void
attack_choices(
    Session &s,
    std::vector<TargetChoice> &out,
    bool power)
{
    Game &g = s.game();
    const Handle pc = s.player();
    const Location here = s.where();
    const MeleeSpec *m = melee_of(g, pc, g.wielded(pc), power);
    auto attack = [&]
    {
        Act act = base(s, Verb::attack);
        if (power)
        {
            act.maneuver.kind = ManeuverKind::power;
        }
        return act;
    };
    const std::int32_t reach = m != nullptr ? m->reach : 1;
    const Sight &seen = s.views.sight();
    std::vector<TargetChoice> foes;
    std::vector<TargetChoice> others;
    for (const Handle h : g.store.with<ActorState>())
    {
        const Location &p = g.store.place(h);
        if (h == pc || !g.is_living(h)
            || p.kind != PlaceKind::grid
            || p.grid != here.grid
            || p.cell.z != here.cell.z || !seen.sees(p.cell)
            || g.distance(pc, h) > reach)
        {
            continue;
        }
        Act act = attack();
        act.target = g.store.id(h);
        act.point = p.cell;
        add(s,
            g.hostile(pc, h) ? foes : others,
            act,
            act.target,
            p.cell);
    }
    auto nearest = [](const TargetChoice &x,
                      const TargetChoice &y)
    { return x.distance < y.distance; };
    std::ranges::stable_sort(foes, nearest);
    std::ranges::stable_sort(others, nearest);
    std::vector<TargetChoice> things;
    for (std::int32_t dy = -reach; dy <= reach; ++dy)
    {
        for (std::int32_t dx = -reach; dx <= reach; ++dx)
        {
            const TileAbs t{
                here.cell.x + dx,
                here.cell.y + dy,
                here.cell.z};
            if (t == here.cell)
            {
                continue;
            }
            for (const Handle h : g.store.at(here.grid, t))
            {
                if (g.store.get<Item>(h) == nullptr
                    || g.is_living(h)
                    || g.store.place(h).kind
                           != PlaceKind::grid)
                {
                    continue;
                }
                Act act = attack();
                act.target = g.store.id(h);
                act.point = t;
                add(s, things, act, act.target, t);
            }
            Act act = attack();
            act.point = t;
            add(s, things, act, 0, t);
        }
    }
    std::ranges::stable_sort(things, nearest);
    out.insert(out.end(), foes.begin(), foes.end());
    out.insert(out.end(), others.begin(), others.end());
    out.insert(out.end(), things.begin(), things.end());
}

} // namespace

std::vector<AttackOption>
attack_options(Session &s, TileAbs at)
{
    std::vector<AttackOption> out;
    Game &g = s.game();
    const Handle pc = s.player();
    const Location here = s.where();
    // What is struck: a living being, else an item, else the
    // cell (its furniture or terrain).
    WorldId being = 0;
    WorldId thing = 0;
    for (const Handle h : g.store.at(here.grid, at))
    {
        if (h == pc || g.store.place(h).kind != PlaceKind::grid)
        {
            continue;
        }
        if (g.is_living(h))
        {
            being = g.store.id(h);
        }
        else if (thing == 0 && g.store.get<Item>(h) != nullptr)
        {
            thing = g.store.id(h);
        }
    }
    const auto capital = [](std::string n)
    {
        if (!n.empty() && n[0] >= 'a' && n[0] <= 'z')
        {
            n[0] = static_cast<char>(n[0] - 'a' + 'A');
        }
        return n;
    };
    const auto check = [&](AttackOption o)
    {
        if (o.key.empty())
        {
            o.key = o.label;
        }
        const ActCheck k = can(g, o.act);
        o.cost = k.cost;
        o.valid = k.ok();
        o.reason = k.reason;
        if (k.reason == Reason::not_enough_points)
        {
            // As choices() does: valid if a whole turn's
            // points would do; it runs at the next turn.
            ActorState *st = g.store.get<ActorState>(pc);
            const std::int32_t left = st->points;
            st->points = g.budget(pc);
            const ActCheck whole = can(g, o.act);
            o.valid = whole.ok();
            o.cost = whole.cost;
            st->points = left;
        }
        out.push_back(std::move(o));
    };
    const auto melee = [&](std::string label, std::int32_t natural, bool power)
    {
        AttackOption o;
        o.label = power ? "Power " + label : capital(std::move(label));
        o.act = base(s, Verb::attack);
        o.act.target = being != 0 ? being : thing;
        o.act.point = at;
        o.act.maneuver.natural = natural;
        if (power)
        {
            o.act.maneuver.kind = ManeuverKind::power;
        }
        check(std::move(o));
    };
    const Handle w = g.wielded(pc);
    const ItemType *wt = w ? g.item_of(w) : nullptr;
    const Species *sp = g.species_of(pc);
    // The weapon's blow, or the first natural attack's.
    std::string main = "strike";
    if (wt != nullptr && wt->melee)
    {
        main = wt->name;
    }
    else if (sp != nullptr && !sp->natural_attacks.empty())
    {
        main = sp->natural_attacks.front().name;
    }
    const bool armed = wt != nullptr && wt->melee.has_value();
    melee(main, armed ? -1 : 0, false);
    // The other natural attacks (a kick), whatever is held.
    if (sp != nullptr)
    {
        for (std::size_t i = armed ? 0 : 1; i < sp->natural_attacks.size(); ++i)
        {
            melee(sp->natural_attacks[i].name, static_cast<std::int32_t>(i), false);
        }
    }
    // Each as a power attack: three times the stamina for
    // double the damage (Jesse, 2026-12-23).
    melee(main, armed ? -1 : 0, true);
    if (sp != nullptr)
    {
        for (std::size_t i = armed ? 0 : 1; i < sp->natural_attacks.size(); ++i)
        {
            melee(sp->natural_attacks[i].name, static_cast<std::int32_t>(i), true);
        }
    }
    // A shot, with a ranged weapon wielded.
    if (wt != nullptr && wt->ranged)
    {
        AttackOption o;
        o.label = "Fire";
        o.act = base(s, Verb::fire);
        o.act.target = being;
        o.act.point = at;
        o.act.param = 1;
        check(std::move(o));
    }
    // The stances (Jesse, 2026-12-24: "Attacks and stances can
    // be rearranged and hidden"): how the player character
    // reacts when attacked; the one now marked.
    const ActorState *st = g.store.get<ActorState>(pc);
    for (const Reaction r : {Reaction::dodge, Reaction::roll, Reaction::counter, Reaction::none})
    {
        AttackOption o;
        o.key = "Stance: " + std::string(name_of(r));
        o.label = o.key + (st != nullptr && st->stance == r ? " (now)" : "");
        o.act = base(s, Verb::stance);
        o.act.param = static_cast<std::int32_t>(r);
        check(std::move(o));
    }
    // The player's order and hiding (saved with the game):
    // the ordered ones first, in that order, the rest after.
    const auto place = [&](const AttackOption &o)
    {
        const auto it = std::ranges::find(s.attack_view.order, o.key);
        return it == s.attack_view.order.end() ? s.attack_view.order.size()
                                               : static_cast<std::size_t>(it - s.attack_view.order.begin());
    };
    std::ranges::stable_sort(out, [&](const AttackOption &x, const AttackOption &y) { return place(x) < place(y); });
    for (AttackOption &o : out)
    {
        o.hidden = std::ranges::find(s.attack_view.hidden, o.key) != s.attack_view.hidden.end();
    }
    return out;
}

std::span<const ActionInfo>
actions()
{
    return table;
}

const ActionInfo *
action(std::string_view name)
{
    for (const ActionInfo &a : table)
    {
        if (a.name == name)
        {
            return &a;
        }
    }
    return nullptr;
}

std::vector<TargetChoice>
choices(Session &s, const ActionInfo &a)
{
    std::vector<TargetChoice> out;
    Game &g = s.game();
    const Handle pc = s.player();
    const Location here = s.where();
    if (!g.store.alive(pc) || here.kind != PlaceKind::grid)
    {
        return out;
    }
    switch (a.target)
    {
        case TargetKind::none:
            add(s, out, base(s, a.verb), 0, here.cell);
            break;
        case TargetKind::being:
        {
            if (a.verb == Verb::attack)
            {
                attack_choices(
                    s,
                    out,
                    a.name == "power_attack");
                return out;
            }
            const Sight &seen = s.views.sight();
            for (const Handle h :
                 g.store.with<ActorState>())
            {
                const Location &p = g.store.place(h);
                if (!g.is_living(h)
                    || p.kind != PlaceKind::grid
                    || p.grid != here.grid)
                {
                    continue;
                }
                if (h != pc && !seen.sees(p.cell))
                {
                    continue;
                }
                if (h == pc && a.verb != Verb::first_aid)
                {
                    continue;
                }
                Act act = base(s, a.verb);
                act.target = g.store.id(h);
                act.point = p.cell;
                add(s, out, act, act.target, p.cell);
            }
            break;
        }
        case TargetKind::held:
        {
            std::vector<Handle> stack{pc};
            std::set<std::uint32_t> seen_slots;
            while (!stack.empty())
            {
                const Handle holder = stack.back();
                stack.pop_back();
                for (const Held &x :
                     g.store.held_by(holder))
                {
                    if (!seen_slots.insert(x.what.slot)
                             .second)
                    {
                        continue;
                    }
                    Act act = base(s, a.verb);
                    act.target = g.store.id(x.what);
                    add(s, out, act, act.target, here.cell);
                    stack.push_back(x.what);
                }
            }
            break;
        }
        case TargetKind::ground:
        {
            for (std::int32_t dy = -1; dy <= 1; ++dy)
            {
                for (std::int32_t dx = -1; dx <= 1; ++dx)
                {
                    const TileAbs t{
                        here.cell.x + dx,
                        here.cell.y + dy,
                        here.cell.z};
                    for (const Handle h :
                         g.store.at(here.grid, t))
                    {
                        if (g.store.get<Item>(h) == nullptr
                            || g.is_living(h)
                            || g.store.place(h).kind
                                   != PlaceKind::grid)
                        {
                            continue;
                        }
                        Act act = base(s, a.verb);
                        act.target = g.store.id(h);
                        act.point = t;
                        add(s, out, act, act.target, t);
                    }
                }
            }
            break;
        }
        case TargetKind::adjacent:
        {
            for (const Delta d : headings)
            {
                const TileAbs t = here.cell + d;
                if (!is_door(g, here.grid, t))
                {
                    continue;
                }
                Act act = base(s, a.verb);
                act.point = t;
                add(s, out, act, 0, t);
            }
            break;
        }
        case TargetKind::cell:
        {
            // The cell tapped last, else the actor's own.
            Act act = base(s, a.verb);
            act.point = here.cell;
            add(s, out, act, 0, here.cell);
            break;
        }
        case TargetKind::direction:
            for (std::int32_t h = 0; h < 8; ++h)
            {
                Act act = base(s, a.verb);
                act.param = h;
                add(s,
                    out,
                    act,
                    0,
                    here.cell
                        + headings[static_cast<std::size_t>(
                            h)]);
            }
            break;
        case TargetKind::stance:
            for (std::int32_t r = 0; r <= 4; ++r)
            {
                Act act = base(s, a.verb);
                act.param = r;
                add(s, out, act, 0, here.cell);
            }
            break;
        case TargetKind::context:
        {
            // Doors beside: open a closed one, close an
            // open one with nobody in it; then things on
            // the ground here and beside: pick up.
            for (const Delta d : headings)
            {
                const TileAbs t = here.cell + d;
                const Cell c = g.cell(here.grid, t);
                const auto &tr = g.terrain_of(c);
                if (tr.opens_to != 0 || tr.closes_to != 0)
                {
                    Act act = base(
                        s,
                        tr.opens_to != 0 ? Verb::open
                                         : Verb::close);
                    act.point = t;
                    add(s, out, act, 0, t);
                }
            }
            const auto ground
                = choices(s, *action("pick_up"));
            out.insert(
                out.end(),
                ground.begin(),
                ground.end());
            break;
        }
    }
    std::ranges::stable_sort(
        out,
        [](const TargetChoice &x, const TargetChoice &y)
        {
            return x.valid != y.valid
                       ? x.valid
                       : x.distance < y.distance;
        });
    return out;
}

Answer
perform(
    Session &s,
    const ActionInfo &a,
    const TargetChoice &c)
{
    Answer out;
    switch (a.kind)
    {
        case ActionKind::verb:
        {
            Act act = c.act;
            return s.act(act);
        }
        case ActionKind::game:
            if (a.name == "rest")
            {
                if (!s.waiting())
                {
                    out.reason = Reason::top_of_turn_only;
                    return out;
                }
                s.rest();
                out.done = true;
                return out;
            }
            if (a.name == "toggle_run")
            {
                if (ActorState *st
                    = s.game().store.get<ActorState>(
                        s.player()))
                {
                    st->running = !st->running;
                    out.done = true;
                }
                return out;
            }
            if (a.name == "interact")
            {
                return s.act(c.act);
            }
            return out;
        case ActionKind::screen:
            out.done = true;
            return out;
        case ActionKind::later:
            out.reason = Reason::no_target;
            return out;
    }
    return out;
}

Answer
perform(Session &s, std::string_view name)
{
    Answer out;
    const ActionInfo *a = action(name);
    if (a == nullptr)
    {
        out.reason = Reason::no_target;
        return out;
    }
    if (a->kind == ActionKind::game
        && a->target == TargetKind::none)
    {
        return perform(s, *a, TargetChoice{});
    }
    const auto cs = choices(s, *a);
    if (cs.empty())
    {
        out.reason = Reason::no_target;
        return out;
    }
    if (!cs.front().valid)
    {
        out.reason = cs.front().reason;
        return out;
    }
    // Attack by name goes at a being only: a smash is
    // always chosen (Jesse, 2026-12-23).
    if (a->verb == Verb::attack
        && (cs.front().what == 0
            || !s.game().is_living(
                s.game().store.find(cs.front().what))))
    {
        out.reason = Reason::no_target;
        return out;
    }
    return perform(s, *a, cs.front());
}

} // namespace sqgame
