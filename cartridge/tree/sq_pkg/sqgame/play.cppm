// sqgame.play: one turn of the bubble, headless.
//
// Every actor acts in one queue, fastest first, ties by
// world id (Jesse, "queue."), each asked for acts by its
// controller until it waits or runs out of points: the
// player's input, an agent's mind or a creature's
// behaviour. Then vehicles move, air vents, pools recover
// and the clock moves on.

export module sqgame.play;

import std;
import sqgame.combat;
import sqgame.entities;
import sqgame.game;
import sqgame.lists;
import sqgame.minds;
import sqgame.rules;
import sqgame.verbs;
import sqgame.vessels;

export namespace sqgame
{

/// What the player character does: asked for each act,
/// nothing to wait.
using PlayerInput
    = std::function<std::optional<Act>(Game &, Handle)>;

/// What a turn came to.
struct TurnReport
{
    std::int32_t acts = 0;
    std::int32_t refused = 0;
    std::int32_t player_acts = 0;
};

/// Play one turn of everything.
TurnReport
play_turn(Game &g, const PlayerInput &player = {});

/// The actors in queue order this turn.
[[nodiscard]] std::vector<Handle>
queue(const Game &g);

/// One actor's part of a turn: its conditions tick, its
/// points renew, and it acts until it waits or runs out
/// (the player character asks `player`).
void
actor_turn(
    Game &g,
    Handle h,
    const PlayerInput &player,
    TurnReport &r);

/// The end of a turn, after every actor: vehicles move,
/// air vents, pools recover and the clock moves on.
void
end_turn(Game &g);

} // namespace sqgame

namespace sqgame
{

std::vector<Handle>
queue(const Game &g)
{
    std::vector<Handle> out = g.store.with<ActorState>();
    std::erase_if(
        out,
        [&](Handle h) { return !g.is_living(h); });
    std::ranges::sort(
        out,
        [&](Handle a, Handle b)
        {
            const std::int32_t ba = g.budget(a);
            const std::int32_t bb = g.budget(b);
            return ba != bb ? ba > bb
                            : g.store.id(a) < g.store.id(b);
        });
    return out;
}

void
actor_turn(
    Game &g,
    Handle h,
    const PlayerInput &player,
    TurnReport &r)
{
    if (!g.is_living(h))
    {
        return;
    }
    tick_conditions(g, h);
    if (!g.is_living(h))
    {
        return;
    }
    begin_turn(g, h);
    if (!g.can_act(h))
    {
        return;
    }
    // At most as many acts as points allow; a guard on a
    // controller that never waits.
    for (int guard = 0; guard < 32; ++guard)
    {
        const ActorState *st = g.store.get<ActorState>(h);
        if (st == nullptr || st->points <= 0 || st->activity
            || !g.can_act(h))
        {
            break;
        }
        std::optional<Act> act;
        switch (st->controller)
        {
            case Controller::player:
                if (player)
                {
                    act = player(g, h);
                }
                break;
            case Controller::mind:
                act = think(g, h).act;
                break;
            case Controller::simple:
                act = simple_think(g, h);
                break;
            default:
                break;
        }
        if (!act || act->verb == Verb::wait)
        {
            break;
        }
        const Result res = submit(g, *act);
        if (res.refused)
        {
            ++r.refused;
            break;
        }
        ++r.acts;
        if (g.store.get<ActorState>(h) != nullptr
            && g.store.get<ActorState>(h)->controller
                   == Controller::player)
        {
            ++r.player_acts;
        }
    }
}

void
end_turn(Game &g)
{
    // Vehicles move; vessels' air.
    for (const Handle v : g.store.with<Vehicle>())
    {
        drive_turn(g, v);
    }
    std::vector<std::uint32_t> vessels;
    for (const auto &[n, vs] : g.vessels)
    {
        vessels.push_back(n);
    }
    for (const std::uint32_t n : vessels)
    {
        air_turn(g, n);
    }
    // Pools recover a tenth a minute unspent
    // (attributes.md, section 4).
    for (const Handle h : g.store.with<Pools>())
    {
        Pools *p = g.store.get<Pools>(h);
        if (++p->stamina_rest % 60 == 0)
        {
            p->stamina.restore(p->stamina.max / 10);
        }
        if (++p->focus_rest % 60 == 0)
        {
            p->focus.restore(p->focus.max / 10);
        }
    }
    ++g.turn;
    g.trim_log();
}

TurnReport
play_turn(Game &g, const PlayerInput &player)
{
    TurnReport r;
    for (const Handle h : queue(g))
    {
        actor_turn(g, h, player, r);
    }
    end_turn(g);
    return r;
}

} // namespace sqgame
