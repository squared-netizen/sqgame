// The command registry (commands.md, section 7): every
// command runs headless and checks its effect, and refuses
// a bad argument with its form and the word that failed;
// completion offers each kind's ids; the declarations for
// sqIDE list the same commands as help.
#include "check.hpp"

import std;
import sq.data;
import sq.drive;
import sqgame;

#include "fixtures.hpp"
// After fixtures.hpp, which it uses.
#include "colony.hpp"

namespace
{

using namespace sqgame;
using namespace fixtures;

const Colony *col = nullptr;

std::unique_ptr<Session>
fresh()
{
    auto s = Session::start(*col->catalog);
    if (!s.has_value())
    {
        std::println(std::cerr, "start: {}", s.error());
        std::exit(2);
    }
    (*s)->set_window(41, 25);
    (*s)->run();
    (void)(*s)->view();
    return std::move(*s);
}

struct Run
{
    bool ok = false;
    std::string error;
    std::vector<std::string> lines;
    bool save = false;
};

Run
run(const Registry &r,
    Session &s,
    std::string_view line,
    WorldId target = 0)
{
    CommandContext ctx{s, std::nullopt, 0, {}, false};
    ctx.target = target;
    ctx.there = s.where().cell + Delta{1, 1, 0};
    const auto res = r.run(ctx, line);
    Run out;
    out.ok = res.has_value();
    out.error
        = res.has_value() ? std::string{} : res.error();
    out.lines = ctx.lines;
    out.save = ctx.save;
    return out;
}

void
every_command()
{
    const Registry r = debug_commands();
    auto s = fresh();
    Game &g = s->game();
    const std::size_t beings
        = g.store.with<ActorState>().size();
    // spawn
    auto x = run(r, *s, "spawn hound 2");
    CHECK(x.ok);
    CHECK_EQ(g.store.with<ActorState>().size(), beings + 2);
    x = run(r, *s, "spawn gobln");
    CHECK(!x.ok);
    CHECK_EQ(
        x.error,
        std::string(
            "spawn <id:species> [count:int] [cell]: "
            "\"gobln\" is not a species"));
    CHECK(!run(r, *s, "spawn").ok);
    CHECK(!run(r, *s, "spawn hound many").ok);
    // give
    // It goes where it fits: a pocket (items.md version 2).
    const std::size_t things
        = possessions(g, s->player()).size();
    CHECK(run(r, *s, "give knife.combat").ok);
    CHECK_EQ(
        possessions(g, s->player()).size() + 0,
        things + 1);
    CHECK(!run(r, *s, "give nothing.such").ok);
    // teleport
    const TileAbs to = s->where().cell + Delta{-1, -1, 0};
    CHECK(run(r,
              *s,
              std::format(
                  "teleport {} {} {}",
                  to.x,
                  to.y,
                  to.z))
              .ok);
    CHECK(s->where().cell == to);
    CHECK(run(r, *s, "teleport there").ok);
    CHECK((s->where().cell == to + Delta{1, 1, 0}));
    CHECK(!run(r, *s, "teleport 1 2").ok);
    // kill, heal, set
    const Handle dog = g.spawn(
        col->catalog->number(
            "species",
            "universe.colony:hound"),
        on_grid(
            s->where().grid,
            s->where().cell + Delta{3, 0, 0}),
        2);
    const WorldId dog_id = g.store.id(dog);
    CHECK(run(r, *s, "kill target", dog_id).ok);
    CHECK(!g.is_living(g.store.find(dog_id)));
    CHECK(!run(r, *s, "kill target").ok);
    CHECK(run(r, *s, "set me hp 3").ok);
    CHECK_EQ(g.store.get<Pools>(s->player())->hp.cur, 3);
    CHECK(run(r, *s, "set me speed 14").ok);
    CHECK_EQ(
        g.store.get<Sheet>(s->player())
            ->current[Attr::speed],
        14);
    CHECK(!run(r, *s, "set me luck 3").ok);
    CHECK(run(r, *s, "heal").ok);
    CHECK_EQ(
        g.store.get<Pools>(s->player())->hp.cur,
        g.store.get<Pools>(s->player())->hp.max);
    // time
    CHECK(run(r, *s, "time").ok);
    CHECK(run(r, *s, "time_set 86400").ok);
    CHECK_EQ(g.turn, 86400);
    // In god mode: the campaign's hounds bite three times a
    // turn at the placeholder costs, enough to end the player
    // character's five turns early.
    CHECK(run(r, *s, "god").ok);
    CHECK(run(r, *s, "time_step 5").ok);
    CHECK(g.turn >= 86405);
    CHECK(run(r, *s, "god").ok);
    // reveal, fov, inspect, mind, god, stats, save
    const std::size_t known = s->memory().count();
    CHECK(run(r, *s, "reveal 20").ok);
    CHECK(s->memory().count() > known);
    CHECK(run(r, *s, "fov me").ok);
    const auto in = run(r, *s, "inspect me");
    CHECK(in.ok && in.lines.size() >= 3);
    CHECK(run(r, *s, "inspect here").ok);
    CHECK(run(r, *s, "mind me").ok);
    CHECK(g.tracing);
    CHECK(run(r, *s, "god").ok);
    CHECK_EQ(g.god, s->player_id());
    CHECK(run(r, *s, "god").ok);
    CHECK_EQ(g.god, WorldId{0});
    CHECK(run(r, *s, "stats").ok);
    CHECK(run(r, *s, "save").save);
    // Unknown and too many words.
    CHECK(!run(r, *s, "dance").ok);
    CHECK(!run(r, *s, "time now").ok);
    // Quotes keep words together.
    CHECK(
        (words(R"(say "two words" three)")
         == std::vector<std::string>{
             "say",
             "two words",
             "three"}));
    // Every command was run above; every one has a test.
    std::set<std::string> names;
    for (const Command &c : r.all())
    {
        names.insert(c.name);
    }
    // walk_through and commands are run in test_play_powers
    // and declarations.
    CHECK_EQ(names.size(), std::size_t{18});
}

void
god_takes_no_damage()
{
    const Registry r = debug_commands();
    auto s = fresh();
    Game &g = s->game();
    CHECK(run(r, *s, "god").ok);
    const Handle dog = g.spawn(
        col->catalog->number(
            "species",
            "universe.colony:hound"),
        on_grid(
            s->where().grid,
            s->where().cell + Delta{1, 0, 0}),
        2);
    (void)dog;
    const Pools before = *g.store.get<Pools>(s->player());
    Act w;
    w.verb = Verb::wait;
    for (int i = 0; i < 20; ++i)
    {
        s->run();
        (void)s->act(w);
        s->run();
    }
    const Pools &after = *g.store.get<Pools>(s->player());
    CHECK_EQ(after.hp.cur, before.hp.cur);
    CHECK_EQ(after.pdc.cur, before.pdc.cur);
}

/// Test play's powers and place (test-play.md, sections 4
/// and 6): walk_through takes the player character into a
/// wall and out again, the site is revealed whole, and the
/// player character is put on a cell counted from the
/// site's corner.
void
test_play_powers()
{
    const Registry r = debug_commands();
    auto s = fresh();
    Game &g = s->game();
    // A heading into something that stops a step.
    const auto blocked = [&](const Location &at) -> std::int32_t
    {
        for (std::int32_t h = 0; h < 8; ++h)
        {
            const TileAbs to = at.cell + headings[static_cast<std::size_t>(h)];
            if (g.move_cost(at.grid, to) <= 0)
            {
                return h;
            }
        }
        return -1;
    };
    // Walk until something stops a step, at most 40 tries.
    Act w;
    w.verb = Verb::wait;
    std::int32_t h = blocked(s->where());
    for (std::int32_t tries = 0; h < 0 && tries < 40; ++tries)
    {
        Act m;
        m.verb = Verb::move;
        m.param = tries % 8;
        s->run();
        (void)s->act(m);
        s->run();
        h = blocked(s->where());
    }
    CHECK(h >= 0);
    if (h >= 0)
    {
        const Location before = s->where();
        Act m;
        m.verb = Verb::move;
        m.param = h;
        s->run();
        const Answer refused = s->act(m);
        CHECK(!refused.done && !refused.queued);
        CHECK(s->where().cell == before.cell);
        CHECK(run(r, *s, "walk_through").ok);
        s->run();
        const Answer went = s->act(m);
        CHECK(went.done || went.queued);
        s->run();
        s->run();
        CHECK(s->where().cell == before.cell + headings[static_cast<std::size_t>(h)]);
        // Again: walls stop it.
        CHECK(run(r, *s, "walk_through").ok);
        CHECK_EQ(g.walk_through, WorldId{0});
    }
    // The whole site, revealed.
    const SiteBox &box = s->site();
    CHECK(box.width > 0 && box.height > 0);
    CHECK(box.id == "campaign.first-landing:compound.test");
    const std::size_t before = s->memory().count();
    const auto revealed = run(r, *s, "reveal");
    CHECK(revealed.ok);
    CHECK(s->memory().count() > before);
    // The place: a cell from the site's corner.
    auto again = fresh();
    CHECK(again->place_player(TileAbs{3, 4, 0}).has_value());
    CHECK(again->where().cell
          == (TileAbs{box.corner.x + 3, box.corner.y + 4, 0}));
    CHECK(!again->place_player(TileAbs{box.width, 0, 0}).has_value());
    CHECK(!again->place_player(TileAbs{0, 0, 99}).has_value());
}

void
completion()
{
    const Registry r = debug_commands();
    const Catalog &c = *col->catalog;
    // Names.
    const auto t = r.complete(c, "ti");
    CHECK(
        (t
         == std::vector<std::string>{
             "time",
             "time_set",
             "time_step"}));
    // Ids of the argument's kind.
    const auto sp = r.complete(c, "spawn ");
    CHECK(
        std::ranges::find(sp, "universe.colony:hound")
        != sp.end());
    CHECK(
        std::ranges::find(
            sp,
            "universe.colony:knife.combat")
        == sp.end());
    const auto it
        = r.complete(c, "give universe.colony:kn");
    CHECK(
        (it
         == std::vector<std::string>{
             "universe.colony:knife.combat"}));
    // A cell's words, a being's words, a choice's list.
    CHECK(
        (r.complete(c, "teleport ")
         == std::vector<std::string>{"here", "there"}));
    CHECK(
        (r.complete(c, "kill ")
         == std::vector<std::string>{"me", "target"}));
    const auto set = r.complete(c, "set me st");
    CHECK(
        (set
         == std::vector<std::string>{
             "strength",
             "stamina"}));
    CHECK(
        r.complete(c, "spawn universe.colony:hound 2 ")
            .size()
        == 2);
}

void
declarations()
{
    const Registry r = debug_commands();
    const std::string text = r.declarations();
    auto doc = sq::data::parse_json(text);
    CHECK(doc.has_value());
    if (!doc.has_value())
    {
        return;
    }
    const auto *list = doc->find("commands");
    CHECK(list != nullptr && list->array_if() != nullptr);
    std::set<std::string> declared;
    for (const auto &c : *list->array_if())
    {
        declared.insert(*c.find("name")->string_if());
    }
    std::set<std::string> help;
    for (const Command &c : r.all())
    {
        help.insert(c.name);
        CHECK(!c.help.empty());
    }
    CHECK(declared == help);
    // The same list in sq.declare's shape, as the plugin
    // declares it and `commands` prints it.
    auto shaped = sq::data::parse_json(r.declares());
    CHECK(shaped.has_value());
    if (shaped.has_value())
    {
        const auto *commands = shaped->find("command");
        CHECK(commands != nullptr && commands->array_if() != nullptr);
        std::set<std::string> consoles;
        for (const auto &c : *commands->array_if())
        {
            consoles.insert(*c.find("console")->string_if());
            CHECK(*c.find("runs_in")->string_if() == "play");
            const std::string id = *c.find("id")->string_if();
            CHECK(id.find('_') == std::string::npos);
        }
        CHECK(consoles == help);
    }
    auto s = fresh();
    const auto printed = run(r, *s, "commands");
    CHECK(printed.ok);
    std::string joined;
    for (const std::string &line : printed.lines)
    {
        joined += line + "\n";
    }
    CHECK(sq::data::parse_json(joined).has_value());
    // A bad name is refused.
    Registry mine;
    CHECK(!mine.add(
        Command{
            "Bad Name",
            0,
            "x",
            {},
            [](CommandContext &, std::span<const Value>)
            { return true; }}));
    CHECK(mine.add(
        Command{
            "fine",
            0,
            "x",
            {},
            [](CommandContext &, std::span<const Value>)
            { return true; }}));
    CHECK(!mine.add(
        Command{
            "fine",
            0,
            "x",
            {},
            [](CommandContext &, std::span<const Value>)
            { return true; }}));
}

} // namespace

int
main()
{
    col = &colony("commands_test");
    every_command();
    god_takes_no_damage();
    test_play_powers();
    completion();
    declarations();
    return checks_done("commands_test");
}
