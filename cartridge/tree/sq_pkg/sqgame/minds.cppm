// sqgame.minds: creatures' hard-coded behaviours and the
// agent mind that chooses by scored offers
// (docs/specs/behaviour.md).
//
// The player character is never run by a mind. Every act
// a mind picks is checked with can() and goes through
// submit(), like the player's. No dice: the same state
// always gives the same choice; chance only picks where a
// wandering creature steps.

export module sqgame.minds;

import std;
import sqgame.catalog;
import sqgame.combat;
import sqgame.coords;
import sqgame.entities;
import sqgame.game;
import sqgame.lists;
import sqgame.rules;
import sqgame.verbs;

export namespace sqgame
{

/// Thinking budgets per turn, in steps (section 5).
[[nodiscard]] constexpr std::int32_t
thinking_budget(Tier t) noexcept
{
    switch (t)
    {
        case Tier::background:
            return 32;
        case Tier::named:
            return 128;
        case Tier::cast:
            return 512;
        default:
            return 0;
    }
}

/// Steps of slow thinking per point of Focus (the trial,
/// section 5).
inline constexpr std::int32_t steps_per_focus = 32;

/// What a mind chose, with its trace.
struct Choice
{
    std::optional<Act> act;
    /// the catalog offer's index, or -1 (a synthesized
    /// order, or nothing)
    std::int32_t offer = -1;
};

/// Look around: update what an agent has seen and heard
/// (its stand-in for memories).
void
perceive(Game &g, Handle agent);

/// An agent's choice this turn (section 3).
Choice
think(Game &g, Handle agent);

/// A creature's choice this turn (section 2).
std::optional<Act>
simple_think(Game &g, Handle creature);

/// What its behaviour picks, before can() (simple_think
/// takes it only if valid).
std::optional<Act>
simple_pick(Game &g, Handle creature);

/// A signal's value for an agent, about a target (0:
/// none).
[[nodiscard]] std::int32_t
signal_value(
    const Game &g,
    Handle agent,
    Handle target,
    const SignalRef &s);

/// The best step toward (or away from) a cell: a heading,
/// or -1.
[[nodiscard]] std::int32_t
step_toward(Game &g, Handle mover, TileAbs to, bool away);

} // namespace sqgame

namespace sqgame
{

namespace
{

/// Its own threat against a target, in the resolution
/// scale: its best attack total, plus a share for its HP
/// (ours).
std::int32_t
threat(const Game &g, Handle h)
{
    const Sheet *s = g.store.get<Sheet>(h);
    const Pools *p = g.store.get<Pools>(h);
    if (s == nullptr || p == nullptr)
    {
        return 0;
    }
    std::int32_t best = 0;
    const Handle w = g.wielded(h);
    if (const ItemType *t = g.item_of(w);
        t && t->ranged && g.store.get<Item>(w)->charges > 0)
    {
        best = s->current.modifier(Attr::dexterity)
               + s->skills.level(
                   skill::marksmanship,
                   t->ranged->specialization)
               + t->ranged->accuracy + 2;
    }
    if (const MeleeSpec *m = melee_of(g, h, w))
    {
        std::int32_t dmg = 0;
        for (const DamageSpec &d : m->damage)
        {
            dmg += d.amount;
        }
        best = std::max(
            best,
            s->current.modifier(Attr::dexterity)
                + s->skills.level(
                    skill::melee,
                    m->specialization)
                + m->accuracy + dmg / 4);
    }
    return best
           + (p->hp.max > 0 ? p->hp.cur * 4 / p->hp.max : 0)
           + condition_term(g, h);
}

std::vector<Handle>
hostiles_known(Game &g, Handle agent, bool seen_only)
{
    std::vector<Handle> out;
    const Mind *m = g.store.get<Mind>(agent);
    if (m == nullptr)
    {
        return out;
    }
    for (const Seen &s : m->seen)
    {
        const Handle o = g.store.find(s.who);
        if (o && g.hostile(agent, o) && s.turn >= g.turn - 1
            && (s.saw || !seen_only))
        {
            out.push_back(o);
        }
    }
    std::ranges::sort(
        out,
        {},
        [&](Handle h) { return g.store.id(h); });
    return out;
}

/// The act an offer makes, aimed at `target`.
std::optional<Act>
act_for(
    Game &g,
    Handle agent,
    const OfferInfo &o,
    Handle target)
{
    Act a;
    a.verb = o.act;
    a.actor = g.store.id(agent);
    switch (o.act)
    {
        case Verb::attack:
        case Verb::fire:
        case Verb::aim:
            if (!target)
            {
                return std::nullopt;
            }
            a.target = g.store.id(target);
            a.param = 1;
            return a;
        case Verb::move:
        {
            std::int32_t h = -1;
            if (o.target == OfferTarget::post)
            {
                const Mind *m = g.store.get<Mind>(agent);
                const Location &p = g.store.place(agent);
                if (m && Game::steps(p.cell, m->post) > 3)
                {
                    h = step_toward(
                        g,
                        agent,
                        m->post,
                        false);
                }
                else
                {
                    // Wander near its post: a step chosen
                    // by chance (an aggregator).
                    h = static_cast<std::int32_t>(
                        g.rng.below(8));
                }
            }
            else if (target)
            {
                h = step_toward(
                    g,
                    agent,
                    g.store.place(g.store.outermost(target))
                        .cell,
                    o.target == OfferTarget::away);
            }
            if (h < 0)
            {
                return std::nullopt;
            }
            a.param = h;
            a.target = 0;
            return a;
        }
        case Verb::reload:
        case Verb::wait:
            return a;
        case Verb::first_aid:
            a.target = g.store.id(agent);
            return a;
        default:
            if (target)
            {
                a.target = g.store.id(target);
            }
            return a;
    }
}

std::int32_t
score_of(
    const Game &g,
    Handle agent,
    Handle target,
    const OfferInfo &o,
    TraceLine *line)
{
    std::int32_t score = o.base;
    for (const Consideration &c : o.considerations)
    {
        const std::int32_t v
            = signal_value(g, agent, target, c.signal);
        const std::int32_t out = curve_at(c.curve, v);
        const std::int32_t part = out * c.weight / 1000;
        score += part;
        if (line != nullptr)
        {
            line->parts.push_back({v, out, part});
        }
    }
    return score;
}

void
keep_trace(const Game &g, Mind &m, Trace t)
{
    if (!g.tracing)
    {
        return;
    }
    m.traces.push_back(std::move(t));
    while (m.traces.size() > 8)
    {
        m.traces.pop_front();
    }
}

} // namespace

std::int32_t
step_toward(Game &g, Handle mover, TileAbs to, bool away)
{
    const Location &p = g.store.place(mover);
    std::int32_t best = -1;
    std::int64_t best_d
        = away ? -1
               : std::numeric_limits<std::int64_t>::max();
    const std::int64_t now
        = std::int64_t{Game::steps(p.cell, to)} * 100
          + std::abs(p.cell.x - to.x)
          + std::abs(p.cell.y - to.y);
    for (int h = 0; h < 8; ++h)
    {
        const Step s = step_to(g, mover, h, false);
        if (!s.to || s.to->grid != p.grid)
        {
            continue;
        }
        // Chebyshev steps first, then Manhattan to break
        // ties toward the straight line.
        const std::int64_t d
            = std::int64_t{Game::steps(s.to->cell, to)}
                  * 100
              + std::abs(s.to->cell.x - to.x)
              + std::abs(s.to->cell.y - to.y);
        if (away ? d > best_d : d < best_d)
        {
            best_d = d;
            best = h;
        }
    }
    if (best >= 0 && (away ? best_d <= now : best_d >= now))
    {
        return -1;
    }
    return best;
}

void
perceive(Game &g, Handle agent)
{
    Mind *m = g.store.get<Mind>(agent);
    if (m == nullptr)
    {
        return;
    }
    const Location &me = g.store.place(agent);
    for (const Handle o : g.store.with<Pools>())
    {
        if (o == agent || !g.is_living(o))
        {
            continue;
        }
        const auto aw = g.awareness(agent, o);
        if (aw < Game::Awareness::knows_where)
        {
            continue;
        }
        const Location &op
            = g.store.place(g.store.outermost(o));
        const WorldId id = g.store.id(o);
        auto it
            = std::ranges::find(m->seen, id, &Seen::who);
        Seen s{
            id,
            op.cell,
            op.grid,
            g.turn,
            aw == Game::Awareness::sees};
        if (it == m->seen.end())
        {
            m->seen.push_back(s);
        }
        else
        {
            *it = s;
        }
    }
    static_cast<void>(me);
    // Forget what is long gone (ours: a minute).
    std::erase_if(
        m->seen,
        [&](const Seen &s)
        {
            return s.turn < g.turn - 60
                   || !g.store.find(s.who);
        });
}

std::int32_t
signal_value(
    const Game &g,
    Handle agent,
    Handle target,
    const SignalRef &s)
{
    const Mind *m = g.store.get<Mind>(agent);
    const Pools *p = g.store.get<Pools>(agent);
    if (s.is_trait)
    {
        return m && s.trait < m->traits.size()
                   ? m->traits[s.trait]
                   : 0;
    }
    switch (s.signal)
    {
        case Signal::fear:
            return m ? m->fear : 0;
        case Signal::anger:
            return m ? m->anger : 0;
        case Signal::hp_permille:
            return p && p->hp.max > 0
                       ? p->hp.cur * 1000 / p->hp.max
                       : 0;
        case Signal::pdc_permille:
            return p && p->pdc.max > 0
                       ? p->pdc.cur * 1000 / p->pdc.max
                       : 0;
        case Signal::stamina_band:
            return p ? static_cast<std::int32_t>(
                           p->stamina.band())
                     : 0;
        case Signal::focus_band:
            return p ? static_cast<std::int32_t>(
                           p->focus.band())
                     : 0;
        case Signal::hostiles_seen:
        case Signal::allies_seen:
        {
            std::int32_t n = 0;
            if (m)
            {
                for (const Seen &x : m->seen)
                {
                    const Handle o = g.store.find(x.who);
                    if (o && x.saw && x.turn >= g.turn - 1
                        && g.hostile(agent, o)
                               == (s.signal
                                   == Signal::
                                       hostiles_seen))
                    {
                        ++n;
                    }
                }
            }
            return n;
        }
        case Signal::odds:
        {
            if (!target)
            {
                return 0;
            }
            std::int32_t others = 0;
            if (m)
            {
                for (const Seen &x : m->seen)
                {
                    const Handle o = g.store.find(x.who);
                    if (o && o != target && x.saw
                        && x.turn >= g.turn - 1
                        && g.hostile(agent, o))
                    {
                        ++others;
                    }
                }
            }
            return threat(g, agent) - threat(g, target)
                   - 2 * others;
        }
        case Signal::distance_to:
            return target ? g.distance(agent, target) : 0;
        case Signal::in_cover:
            return 0;
        case Signal::ordered:
            return m && m->order ? 1 : 0;
        case Signal::has_ranged_ready:
        {
            const Handle w = g.wielded(agent);
            const ItemType *t = g.item_of(w);
            return t && t->ranged
                           && g.store.get<Item>(w)->charges
                                  > 0
                       ? 1
                       : 0;
        }
        case Signal::bleeding:
        {
            const Conditions *c
                = g.store.get<Conditions>(agent);
            return c ? c->stacks(Condition::bleeding) : 0;
        }
    }
    return 0;
}

Choice
think(Game &g, Handle agent)
{
    Choice out;
    Mind *mind = g.store.get<Mind>(agent);
    const ActorState *st = g.store.get<ActorState>(agent);
    if (mind == nullptr || st == nullptr
        || st->controller != Controller::mind)
    {
        // Never the player character's mind.
        return out;
    }
    perceive(g, agent);
    // A two-handed item left in one hand (a door opened
    // with a rifle): back into both when it next has points
    // (items.md version 2, section 6).
    for (const Held &x : g.store.held_by(agent))
    {
        const ItemType *t = g.item_of(x.what);
        const Item *i = g.store.get<Item>(x.what);
        if (x.how == PlaceKind::wielded && t && t->hands >= 2 && i && i->second == 255)
        {
            Act a;
            a.verb = Verb::regrip;
            a.actor = g.store.id(agent);
            a.target = g.store.id(x.what);
            if (can(g, a).ok())
            {
                g.note(Event{0, EventKind::decided, a.actor, a.target,
                             static_cast<std::int32_t>(a.verb), 0, PoolHit::none, -1, "regrip"});
                out.act = a;
                return out;
            }
        }
    }
    const auto seen_hostiles
        = hostiles_known(g, agent, true);
    const auto known_hostiles
        = hostiles_known(g, agent, false);

    // Fear (ours): rises as HP falls while hostiles are
    // about, eases when none are.
    if (const Pools *p = g.store.get<Pools>(agent);
        p && p->hp.max > 0)
    {
        const std::int32_t hurt
            = 100 - p->hp.cur * 100 / p->hp.max;
        mind->fear = known_hostiles.empty()
                         ? std::max(0, mind->fear - 5)
                         : std::max(mind->fear, hurt);
    }

    Trace trace;
    trace.turn = g.turn;
    const Domain top_goal = Domain::rest;
    const bool alarmed = !known_hostiles.empty();
    trace.domain = alarmed ? Domain::combat : top_goal;

    // Fast thinking: last turn's winner, while still on
    // offer, still valid, and nothing new seen.
    const Pools *pools = g.store.get<Pools>(agent);
    const PoolBand focus
        = pools ? pools->focus.band() : PoolBand::full;
    std::int32_t budget = thinking_budget(mind->tier);
    if (focus == PoolBand::strained)
    {
        budget /= 2;
    }
    const auto offers = g.catalog.offers();
    if (mind->habit_offer >= 0
        && static_cast<std::size_t>(mind->habit_offer)
               < offers.size())
    {
        const OfferInfo &o
            = offers[static_cast<std::size_t>(
                mind->habit_offer)];
        const Handle t = g.store.find(mind->habit_target);
        const bool still
            = o.source == OfferSource::hostile_seen
                  ? std::ranges::find(seen_hostiles, t)
                        != seen_hostiles.end()
              : o.source == OfferSource::hostile_known
                  ? std::ranges::find(known_hostiles, t)
                        != known_hostiles.end()
                  : true;
        const bool nothing_new = std::ranges::all_of(
            mind->seen,
            [&](const Seen &s)
            {
                return !(
                    s.turn == g.turn && s.saw
                    && g.hostile(agent, g.store.find(s.who))
                    && g.store.find(s.who) != t);
            });
        if (still
            && (nothing_new || focus == PoolBand::exhausted)
            && o.act != Verb::move)
        {
            if (auto a = act_for(g, agent, o, t);
                a && can(g, *a).ok())
            {
                trace.fast = true;
                trace.band = o.band;
                TraceLine line;
                line.offer = static_cast<std::uint16_t>(
                    mind->habit_offer);
                line.target = mind->habit_target;
                line.band = o.band;
                line.won = true;
                line.score
                    = score_of(g, agent, t, o, &line);
                trace.lines.push_back(std::move(line));
                g.note(
                    Event{
                        0,
                        EventKind::decided,
                        g.store.id(agent),
                        a->target,
                        static_cast<std::int32_t>(a->verb),
                        trace.lines.back().score,
                        PoolHit::none,
                        mind->habit_offer,
                        "fast"});
                keep_trace(g, *mind, std::move(trace));
                out.act = a;
                out.offer = mind->habit_offer;
                return out;
            }
        }
    }
    if (focus == PoolBand::exhausted)
    {
        // An exhausted agent thinks only fast: it waits.
        budget = 0;
    }

    // An order is an offer in band `order` (section 4).
    // A candidate it can't afford until a later turn still
    // competes, so a step it could start with its last
    // points (steps run into debt) never wins over the
    // attack it is waiting for (ours, 2026-12-23).
    struct Candidate
    {
        std::int32_t offer = -1;
        Handle target;
        Act act;
        OfferBand band = OfferBand::idle;
        bool now = true;
    };
    const auto later = [](const ActCheck &c)
    {
        return c.reason == Reason::not_enough_points
               || c.reason == Reason::top_of_turn_only;
    };
    std::vector<Candidate> cands;
    if (mind->order)
    {
        Act a;
        a.verb = mind->order->first;
        a.actor = g.store.id(agent);
        a.target = mind->order->second;
        if (a.verb == Verb::move)
        {
            const Handle t = g.store.find(a.target);
            a.target = 0;
            a.param = t ? step_toward(
                              g,
                              agent,
                              g.store.place(t).cell,
                              false)
                        : -1;
        }
        if (a.param >= 0 && can(g, a).ok())
        {
            cands.push_back(
                Candidate{
                    -1,
                    g.store.find(mind->order->second),
                    a,
                    OfferBand::order});
        }
    }
    for (std::size_t i = 0; i < offers.size(); ++i)
    {
        const OfferInfo &o = offers[i];
        const bool fits_domain
            = alarmed ? (o.domain == Domain::combat
                         || o.domain == Domain::survival
                         || o.band == OfferBand::reflex)
                      : (o.domain != Domain::combat);
        if (!fits_domain)
        {
            continue;
        }
        std::vector<Handle> targets;
        switch (o.source)
        {
            case OfferSource::hostile_seen:
                targets = seen_hostiles;
                break;
            case OfferSource::hostile_known:
                targets = known_hostiles;
                break;
            case OfferSource::self:
            case OfferSource::idle:
                targets.push_back(agent);
                break;
            case OfferSource::goal:
                for (const Goal &gl : mind->goals)
                {
                    if (gl.verb == o.act)
                    {
                        targets.push_back(
                            g.store.find(gl.target));
                    }
                }
                break;
            default:
                break;
        }
        for (const Handle t : targets)
        {
            const Handle aim
                = (o.source == OfferSource::self
                   || o.source == OfferSource::idle)
                      ? Handle{}
                      : t;
            if (auto a = act_for(g, agent, o, aim))
            {
                const ActCheck c = can(g, *a);
                if (c.ok() || later(c))
                {
                    cands.push_back(
                        Candidate{
                            static_cast<std::int32_t>(i),
                            aim,
                            *a,
                            o.band,
                            c.ok()});
                }
            }
        }
    }
    // The highest band that has any offer it can take.
    OfferBand band = OfferBand::idle;
    bool any = false;
    for (const Candidate &c : cands)
    {
        if (!any || c.band < band)
        {
            band = c.band;
            any = true;
        }
    }
    trace.band = band;
    std::int32_t best = -1;
    std::int32_t best_score
        = std::numeric_limits<std::int32_t>::min();
    for (std::size_t i = 0; i < cands.size(); ++i)
    {
        const Candidate &c = cands[i];
        if (c.band != band)
        {
            continue;
        }
        if (trace.steps >= budget && best >= 0)
        {
            // Out of budget: the best scored so far wins.
            break;
        }
        ++trace.steps;
        TraceLine line;
        line.offer = static_cast<std::uint16_t>(
            std::max(c.offer, 0));
        line.target = c.target ? g.store.id(c.target) : 0;
        line.band = c.band;
        line.score
            = c.offer >= 0
                  ? score_of(
                        g,
                        agent,
                        c.target,
                        offers[static_cast<std::size_t>(
                            c.offer)],
                        &line)
                  : 1000;
        // Ties: the offer listed first, then the lower
        // target world id (candidates come in that order).
        if (line.score > best_score)
        {
            best_score = line.score;
            best = static_cast<std::int32_t>(i);
        }
        trace.lines.push_back(std::move(line));
    }
    // The Focus trial: slow thinking costs Focus.
    mind->focus_steps += trace.steps;
    if (mind->focus_steps >= steps_per_focus)
    {
        g.spend_pool(
            agent,
            true,
            mind->focus_steps / steps_per_focus);
        mind->focus_steps %= steps_per_focus;
    }
    if (best >= 0)
    {
        const Candidate &w
            = cands[static_cast<std::size_t>(best)];
        for (TraceLine &l : trace.lines)
        {
            l.won
                = l.offer
                      == static_cast<std::uint16_t>(
                          std::max(w.offer, 0))
                  && l.target
                         == (w.target ? g.store.id(w.target)
                                      : 0)
                  && l.score == best_score;
        }
        if (w.now)
        {
            out.act = w.act;
        }
        out.offer = w.offer;
        mind->habit_offer = w.offer;
        mind->habit_target
            = w.target ? g.store.id(w.target) : 0;
        if (w.offer >= 0)
        {
            trace.domain
                = offers[static_cast<std::size_t>(w.offer)]
                      .domain;
        }
        if (w.band == OfferBand::order)
        {
            mind->order.reset();
        }
    }
    else if (known_hostiles.empty())
    {
        // Nothing it can afford now keeps its habit for
        // next turn; with no hostiles about, it lets go.
        mind->habit_offer = -1;
    }
    mind->domain = trace.domain;
    g.note(
        Event{
            0,
            EventKind::decided,
            g.store.id(agent),
            out.act ? out.act->target : 0,
            out.act
                ? static_cast<std::int32_t>(out.act->verb)
                : -1,
            best_score,
            PoolHit::none,
            out.offer,
            {}});
    keep_trace(g, *mind, std::move(trace));
    return out;
}

std::optional<Act>
simple_think(Game &g, Handle creature)
{
    std::optional<Act> picked = simple_pick(g, creature);
    // Like any actor, it takes only acts it can take now.
    if (picked && !can(g, *picked).ok())
    {
        return std::nullopt;
    }
    return picked;
}

std::optional<Act>
simple_pick(Game &g, Handle creature)
{
    SimpleMind *sm = g.store.get<SimpleMind>(creature);
    const Pools *p = g.store.get<Pools>(creature);
    if (sm == nullptr || p == nullptr)
    {
        return std::nullopt;
    }
    const WorldId me = g.store.id(creature);
    Act a;
    a.actor = me;
    // What it perceives: the nearest being of each kind it
    // cares about.
    Handle prey;
    Handle threat_near;
    std::int32_t prey_d
        = std::numeric_limits<std::int32_t>::max();
    std::int32_t threat_d
        = std::numeric_limits<std::int32_t>::max();
    for (const Handle o : g.store.with<Pools>())
    {
        if (o == creature || !g.is_living(o)
            || g.awareness(creature, o)
                   < Game::Awareness::knows_where)
        {
            continue;
        }
        const std::int32_t d = g.distance(creature, o);
        const Species *sp = g.species_of(o);
        const bool is_prey
            = sp
              && (sm->prey
                  & (1u
                     << static_cast<unsigned>(sp->subtype)))
                     != 0;
        if ((sm->behaviour == Behaviour::hunt && is_prey)
            || (sm->behaviour == Behaviour::guard
                && g.hostile(creature, o)))
        {
            if (d < prey_d
                || (d == prey_d
                    && g.store.id(o) < g.store.id(prey)))
            {
                prey = o;
                prey_d = d;
            }
        }
        if ((sm->behaviour == Behaviour::flee && is_prey)
            || g.store.id(o) == sm->fleeing)
        {
            if (d < threat_d)
            {
                threat_near = o;
                threat_d = d;
            }
        }
    }
    // Below flee_below of its HP it flees whatever hurt it.
    if (sm->flee_below > 0 && p->hp.max > 0
        && p->hp.cur * 1000 / p->hp.max < sm->flee_below)
    {
        if (!sm->fleeing)
        {
            // Whatever hurt it last.
            for (auto it = g.log.rbegin();
                 it != g.log.rend();
                 ++it)
            {
                if (it->kind == EventKind::damage
                    && it->whom == me && it->who != 0)
                {
                    sm->fleeing = it->who;
                    g.note(
                        Event{
                            0,
                            EventKind::fled,
                            me,
                            it->who,
                            0,
                            0,
                            PoolHit::none,
                            -1,
                            {}});
                    break;
                }
            }
        }
        const Handle from = g.store.find(sm->fleeing);
        if (from)
        {
            const std::int32_t h = step_toward(
                g,
                creature,
                g.store.place(g.store.outermost(from)).cell,
                true);
            if (h >= 0)
            {
                a.verb = Verb::move;
                a.param = h;
                return a;
            }
        }
        return std::nullopt;
    }
    if (threat_near && sm->behaviour == Behaviour::flee)
    {
        const std::int32_t h = step_toward(
            g,
            creature,
            g.store.place(threat_near).cell,
            true);
        if (h >= 0)
        {
            a.verb = Verb::move;
            a.param = h;
            return a;
        }
    }
    if (prey
        && prey_d
               <= (sm->behaviour == Behaviour::guard
                       ? sm->radius
                       : std::max(sm->radius, 60)))
    {
        sm->target = g.store.id(prey);
        Act hit = a;
        hit.verb = Verb::attack;
        hit.target = sm->target;
        if (can(g, hit).ok())
        {
            return hit;
        }
        if (g.distance(creature, prey) > 1)
        {
            const std::int32_t h = step_toward(
                g,
                creature,
                g.store.place(g.store.outermost(prey)).cell,
                false);
            if (h >= 0)
            {
                a.verb = Verb::move;
                a.param = h;
                return a;
            }
        }
        return std::nullopt;
    }
    if (sm->behaviour == Behaviour::wander
        || sm->behaviour == Behaviour::graze)
    {
        const Location &here = g.store.place(creature);
        if (Game::steps(here.cell, sm->home) > sm->radius)
        {
            const std::int32_t h
                = step_toward(g, creature, sm->home, false);
            if (h >= 0)
            {
                a.verb = Verb::move;
                a.param = h;
                return a;
            }
        }
        // Graze stops on food; wander steps by chance.
        if (sm->behaviour == Behaviour::graze
            && g.rng.below(4) != 0)
        {
            return std::nullopt;
        }
        a.verb = Verb::move;
        a.param = static_cast<std::int32_t>(g.rng.below(8));
        if (can(g, a).ok())
        {
            return a;
        }
    }
    return std::nullopt;
}

} // namespace sqgame
