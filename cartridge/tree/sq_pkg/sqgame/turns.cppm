// sqgame.turns: the clock, who acts, timed events, and
// the turn boundary (design note 6).
//
// A turn is one second. Every actor in the bubble is in
// one queue, ordered by speed (Jesse, 2026-12-22,
// "queue."). Speed is the actor's action points: "a per
// turn budget that renews at the beginning of the beings
// next turn"; points left when it stops acting pay for
// its reactions until then. Timed events wait in a
// deadline queue by turn.
//
// Background work (saving now; dramas and the levels
// later) runs off the bubble's thread and hands its
// results over only at a turn boundary, in the order it
// was asked for. The bubble never waits on it: a result
// not ready at a boundary lands at a later one, and
// nothing is dropped.

export module sqgame.turns;

import std;

export namespace sqgame
{

/// A time in turns (seconds) since the game's start.
using Turn = std::int64_t;

/// The game clock.
class Clock
{
public:
    [[nodiscard]] Turn
    now() const noexcept
    {
        return now_;
    }

    void
    advance(Turn turns = 1) noexcept
    {
        now_ += turns;
    }

    void
    set(Turn now) noexcept
    {
        now_ = now;
    }

private:
    Turn now_ = 0;
};

/// One actor in the queue.
struct Actor
{
    /// the entity's id
    std::uint64_t id = 0;
    /// its action points per turn (100: CDDA's normal)
    std::int32_t speed = 100;
    /// points left: spent on acts, then on reactions
    std::int32_t points = 0;

    friend constexpr bool
    operator==(const Actor &, const Actor &) = default;
};

/// Every actor in the bubble, in one queue: fastest
/// first, ties by id, so the order is always the same.
class ActorQueue
{
public:
    /// Add an actor (or change its speed). Its points
    /// come at its next turn.
    void
    add(std::uint64_t id, std::int32_t speed);

    void
    remove(std::uint64_t id);

    /// Fatigue and injury lower an actor's speed; the
    /// new budget starts at its next turn.
    void
    set_speed(std::uint64_t id, std::int32_t speed);

    [[nodiscard]] const Actor *
    find(std::uint64_t id) const;

    /// One turn of every actor, in queue order: its
    /// points renew to its speed, then `act(actor)` is
    /// asked for acts until it returns 0 (it waits) or
    /// its points run out. Each act's cost is spent.
    /// Points left stay for its reactions.
    template <class Act>
    void
    run(Act &&act)
    {
        order();
        for (std::size_t i = 0; i < actors_.size(); ++i)
        {
            Actor &a = actors_[i];
            a.points = a.speed;
            while (a.points > 0)
            {
                const std::int32_t cost
                    = act(std::as_const(a));
                if (cost <= 0)
                {
                    break;
                }
                a.points -= cost;
            }
        }
    }

    /// Spend `cost` of an actor's points on a reaction,
    /// if it has them left.
    bool
    react(std::uint64_t id, std::int32_t cost);

    /// Every actor, in queue order.
    [[nodiscard]] std::span<const Actor>
    actors();

    /// Put back actors read from a save.
    void
    restore(std::vector<Actor> actors);

private:
    void
    order();

    std::vector<Actor> actors_;
    bool sorted_ = true;
};

/// A timed event: what it is is its owner's business.
struct Timed
{
    /// what kind of event (a system's own numbers)
    std::uint32_t kind = 0;
    /// what it is about (an entity, a place)
    std::uint64_t subject = 0;
    std::int64_t value = 0;

    friend constexpr bool
    operator==(const Timed &, const Timed &) = default;
};

/// Timed events by turn: those due at the same turn come
/// back in the order they were scheduled.
class Timeline
{
public:
    struct Entry
    {
        Turn due = 0;
        /// its order of scheduling, and its ticket
        std::uint64_t ticket = 0;
        Timed event;

        friend constexpr bool
        operator==(const Entry &, const Entry &) = default;
    };

    /// Schedule `event` at turn `due`; its ticket, to
    /// cancel it.
    std::uint64_t
    schedule(Turn due, Timed event);

    bool
    cancel(std::uint64_t ticket);

    [[nodiscard]] std::optional<Turn>
    next_due() const;

    /// Hand every event due at or before `now` to
    /// `on(event)`, in order, and forget it.
    template <class On>
    std::size_t
    poll(Turn now, On &&on)
    {
        std::size_t n = 0;
        while (!heap_.empty() && heap_.front().due <= now)
        {
            std::ranges::pop_heap(heap_, later);
            Entry e = std::move(heap_.back());
            heap_.pop_back();
            on(e.event);
            ++n;
        }
        return n;
    }

    /// Every entry, in the order they come due.
    [[nodiscard]] std::vector<Entry>
    entries() const;

    [[nodiscard]] std::uint64_t
    next_ticket() const noexcept
    {
        return next_;
    }

    /// Put back entries read from a save.
    void
    restore(std::vector<Entry> entries, std::uint64_t next);

    [[nodiscard]] std::size_t
    size() const noexcept
    {
        return heap_.size();
    }

private:
    static bool
    later(const Entry &a, const Entry &b) noexcept
    {
        return std::pair{a.due, a.ticket}
               > std::pair{b.due, b.ticket};
    }

    std::vector<Entry> heap_;
    std::uint64_t next_ = 1;
};

/// Work off the bubble's thread, its results applied at
/// turn boundaries. Threaded, it has one thread of its
/// own; inline (few cores, or a test), each job runs
/// when the next boundary asks for results.
class Background
{
public:
    /// A job runs off the bubble's thread and returns
    /// what to apply at a boundary (may be empty).
    using Apply = std::function<void()>;
    using Job = std::function<Apply()>;

    explicit Background(bool threaded);
    ~Background();
    Background(const Background &) = delete;
    Background &
    operator=(const Background &) = delete;

    [[nodiscard]] bool
    threaded() const noexcept
    {
        return threaded_;
    }

    /// Ask for a job. Never waits.
    void
    submit(Job job);

    /// The turn boundary: apply every result that is
    /// ready, in the order the jobs were asked for. A
    /// result not ready yet lands at a later boundary.
    /// Never waits for a running job. The results
    /// applied.
    std::size_t
    boundary();

    /// Wait until every job asked for is done (quitting,
    /// or a test), then apply their results.
    std::size_t
    finish();

    /// Jobs asked for whose results are not applied yet.
    [[nodiscard]] std::size_t
    pending() const;

private:
    struct Item
    {
        std::uint64_t order = 0;
        Job job;
        Apply apply;
        bool done = false;
    };

    void
    run();

    bool threaded_;
    mutable std::mutex mutex_;
    std::condition_variable wake_;
    std::condition_variable done_;
    std::deque<std::shared_ptr<Item>> queue_;
    std::deque<std::shared_ptr<Item>> waiting_;
    std::uint64_t next_ = 0;
    bool quit_ = false;
    std::thread thread_;
};

/// The clock, the actors and the timeline, advanced
/// together a turn at a time.
class Turns
{
public:
    Clock clock;
    ActorQueue actors;
    Timeline timeline;

    /// One turn: actors act, timed events due fire, then
    /// the boundary applies background results. The turn
    /// ends with the clock one later.
    template <class Act, class On>
    void
    advance(Act &&act, On &&on, Background *background)
    {
        actors.run(act);
        timeline.poll(clock.now(), on);
        if (background != nullptr)
        {
            background->boundary();
        }
        clock.advance();
    }

    /// Turns with no input until `until`, or until
    /// `stop(event)` says an event needs the player. The
    /// turns run.
    template <class Act, class On>
    Turn
    fast_forward(
        Turn until,
        Act &&act,
        On &&stop,
        Background *background)
    {
        const Turn start = clock.now();
        bool stopped = false;
        while (clock.now() < until && !stopped)
        {
            advance(
                act,
                [&](const Timed &e)
                {
                    if (stop(e))
                    {
                        stopped = true;
                    }
                },
                background);
        }
        return clock.now() - start;
    }
};

} // namespace sqgame

namespace sqgame
{

void
ActorQueue::add(std::uint64_t id, std::int32_t speed)
{
    for (Actor &a : actors_)
    {
        if (a.id == id)
        {
            a.speed = speed;
            sorted_ = false;
            return;
        }
    }
    actors_.push_back(Actor{id, speed, 0});
    sorted_ = false;
}

void
ActorQueue::remove(std::uint64_t id)
{
    std::erase_if(
        actors_,
        [id](const Actor &a) { return a.id == id; });
}

void
ActorQueue::set_speed(std::uint64_t id, std::int32_t speed)
{
    for (Actor &a : actors_)
    {
        if (a.id == id)
        {
            a.speed = speed;
            sorted_ = false;
        }
    }
}

const Actor *
ActorQueue::find(std::uint64_t id) const
{
    for (const Actor &a : actors_)
    {
        if (a.id == id)
        {
            return &a;
        }
    }
    return nullptr;
}

bool
ActorQueue::react(std::uint64_t id, std::int32_t cost)
{
    for (Actor &a : actors_)
    {
        if (a.id == id)
        {
            if (a.points < cost)
            {
                return false;
            }
            a.points -= cost;
            return true;
        }
    }
    return false;
}

std::span<const Actor>
ActorQueue::actors()
{
    order();
    return actors_;
}

void
ActorQueue::restore(std::vector<Actor> actors)
{
    actors_ = std::move(actors);
    sorted_ = false;
}

void
ActorQueue::order()
{
    if (sorted_)
    {
        return;
    }
    std::ranges::sort(
        actors_,
        [](const Actor &a, const Actor &b)
        {
            return std::pair{-a.speed, a.id}
                   < std::pair{-b.speed, b.id};
        });
    sorted_ = true;
}

std::uint64_t
Timeline::schedule(Turn due, Timed event)
{
    const std::uint64_t t = next_++;
    heap_.push_back(Entry{due, t, event});
    std::ranges::push_heap(heap_, later);
    return t;
}

bool
Timeline::cancel(std::uint64_t ticket)
{
    const auto it
        = std::ranges::find(heap_, ticket, &Entry::ticket);
    if (it == heap_.end())
    {
        return false;
    }
    heap_.erase(it);
    std::ranges::make_heap(heap_, later);
    return true;
}

std::optional<Turn>
Timeline::next_due() const
{
    if (heap_.empty())
    {
        return std::nullopt;
    }
    return heap_.front().due;
}

std::vector<Timeline::Entry>
Timeline::entries() const
{
    std::vector<Entry> out = heap_;
    std::ranges::sort(
        out,
        [](const Entry &a, const Entry &b)
        {
            return std::pair{a.due, a.ticket}
                   < std::pair{b.due, b.ticket};
        });
    return out;
}

void
Timeline::restore(
    std::vector<Entry> entries,
    std::uint64_t next)
{
    heap_ = std::move(entries);
    std::ranges::make_heap(heap_, later);
    next_ = next;
}

Background::Background(bool threaded)
    : threaded_(threaded)
{
    if (threaded_)
    {
        thread_ = std::thread([this] { run(); });
    }
}

Background::~Background()
{
    {
        std::lock_guard lock(mutex_);
        quit_ = true;
    }
    wake_.notify_all();
    if (thread_.joinable())
    {
        thread_.join();
    }
}

void
Background::submit(Job job)
{
    auto item = std::make_shared<Item>();
    item->job = std::move(job);
    {
        std::lock_guard lock(mutex_);
        item->order = next_++;
        waiting_.push_back(item);
        if (threaded_)
        {
            queue_.push_back(item);
        }
    }
    wake_.notify_one();
}

void
Background::run()
{
    while (true)
    {
        std::shared_ptr<Item> item;
        {
            std::unique_lock lock(mutex_);
            wake_.wait(
                lock,
                [this]
                { return quit_ || !queue_.empty(); });
            if (queue_.empty())
            {
                return;
            }
            item = queue_.front();
            queue_.pop_front();
        }
        Apply apply = item->job();
        {
            std::lock_guard lock(mutex_);
            item->apply = std::move(apply);
            item->done = true;
        }
        done_.notify_all();
    }
}

std::size_t
Background::boundary()
{
    std::vector<std::shared_ptr<Item>> ready;
    {
        std::unique_lock lock(mutex_);
        if (!threaded_)
        {
            // Inline: run what is asked for now, as the
            // shared background thread would have.
            std::vector<std::shared_ptr<Item>> todo(
                waiting_.begin(),
                waiting_.end());
            lock.unlock();
            for (auto &item : todo)
            {
                if (!item->done)
                {
                    item->apply = item->job();
                    item->done = true;
                }
            }
            lock.lock();
        }
        // In order: stop at the first not done, so
        // results land in the order they were asked for.
        while (!waiting_.empty() && waiting_.front()->done)
        {
            ready.push_back(waiting_.front());
            waiting_.pop_front();
        }
    }
    for (auto &item : ready)
    {
        if (item->apply)
        {
            item->apply();
        }
    }
    return ready.size();
}

std::size_t
Background::finish()
{
    if (threaded_)
    {
        std::unique_lock lock(mutex_);
        done_.wait(
            lock,
            [this]
            {
                for (const auto &i : waiting_)
                {
                    if (!i->done)
                    {
                        return false;
                    }
                }
                return true;
            });
    }
    return boundary();
}

std::size_t
Background::pending() const
{
    std::lock_guard lock(mutex_);
    return waiting_.size();
}

} // namespace sqgame
