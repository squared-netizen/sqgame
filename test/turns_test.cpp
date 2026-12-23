// Turns (design note 6): one queue by speed, a budget
// that renews at each actor's turn, timed events, and
// background results that land only at a boundary and
// never make the bubble wait.
#include "check.hpp"

import std;
import sqgame;

namespace
{

using namespace sqgame;

void
queue()
{
    ActorQueue q;
    q.add(3, 100);
    q.add(1, 150);
    q.add(2, 100);
    q.add(4, 80);
    std::vector<std::uint64_t> order;
    std::map<std::uint64_t, int> acts;
    q.run(
        [&](const Actor &a)
        {
            order.push_back(a.id);
            ++acts[a.id];
            // Each act costs 100; the slow one waits once
            // it is short.
            return a.points >= 100 || a.id != 4 ? 100 : 0;
        });
    // Fastest first, ties by id.
    CHECK(
        (std::vector<std::uint64_t>{order[0], order[1]}
         == std::vector<std::uint64_t>{1, 1}));
    CHECK_EQ(order[2], 2u);
    CHECK_EQ(order[3], 3u);
    CHECK_EQ(order.back(), 4u);
    CHECK_EQ(acts[1], 2); // 150: two acts
    CHECK_EQ(acts[2], 1);
    CHECK_EQ(acts[4], 1); // 80: asked once, it waits
    // Points left pay for reactions until its next turn.
    CHECK_EQ(q.find(1)->points, -50);
    CHECK_EQ(q.find(4)->points, 80);
    CHECK(q.react(4, 30));
    CHECK(!q.react(4, 60));
    CHECK_EQ(q.find(4)->points, 50);
    // The budget renews at its next turn.
    q.set_speed(4, 40);
    q.run([&](const Actor &a)
          { return a.id == 4 ? 0 : 100; });
    CHECK_EQ(q.find(4)->points, 40);
    q.remove(2);
    CHECK(q.find(2) == nullptr);
    CHECK_EQ(q.actors().size(), 3u);
}

void
timeline()
{
    Timeline t;
    const auto a = t.schedule(10, Timed{1, 0, 0});
    t.schedule(5, Timed{2, 0, 0});
    t.schedule(10, Timed{3, 0, 0});
    const auto d = t.schedule(7, Timed{4, 0, 0});
    CHECK(t.cancel(d));
    CHECK(!t.cancel(d));
    CHECK_EQ(t.next_due().value(), 5);
    std::vector<std::uint32_t> got;
    auto on = [&](const Timed &e)
    {
        got.push_back(e.kind);
    };
    CHECK_EQ(t.poll(4, on), 0u);
    CHECK_EQ(t.poll(10, on), 3u);
    // Same turn: in the order scheduled.
    CHECK((got == std::vector<std::uint32_t>{2, 1, 3}));
    (void)a;
    // Saved and put back: the same entries and tickets.
    t.schedule(20, Timed{5, 6, 7});
    t.schedule(15, Timed{8, 9, 10});
    Timeline again;
    again.restore(t.entries(), t.next_ticket());
    CHECK(again.entries() == t.entries());
    CHECK_EQ(
        again.schedule(1, Timed{}),
        t.schedule(1, Timed{}));
}

void
background(bool threaded)
{
    Background bg(threaded);
    std::vector<int> landed;
    // Three jobs; the second can't finish until let go.
    std::atomic<bool> go = threaded ? false : true;
    for (int i = 0; i < 3; ++i)
    {
        bg.submit(
            [&, i]() -> Background::Apply
            {
                if (i == 1)
                {
                    while (!go.load())
                    {
                        std::this_thread::yield();
                    }
                }
                return [&landed, i]
                {
                    landed.push_back(i);
                };
            });
    }
    if (threaded)
    {
        // Give the first job time to finish.
        for (int tries = 0; tries < 200 && landed.empty();
             ++tries)
        {
            bg.boundary();
            std::this_thread::sleep_for(
                std::chrono::milliseconds(1));
        }
        // The bubble never waits: the second job is still
        // running, so boundaries apply nothing past it.
        const auto t0 = std::chrono::steady_clock::now();
        bg.boundary();
        const auto took
            = std::chrono::steady_clock::now() - t0;
        CHECK(took < std::chrono::milliseconds(50));
        CHECK((landed == std::vector<int>{0}));
        CHECK_EQ(bg.pending(), 2u);
        go = true;
    }
    bg.finish();
    // In the order asked for, nothing dropped.
    CHECK((landed == std::vector<int>{0, 1, 2}));
    CHECK_EQ(bg.pending(), 0u);
}

void
advancing()
{
    Turns turns;
    Background bg(false);
    turns.actors.add(1, 100);
    turns.timeline.schedule(3, Timed{7, 1, 0});
    turns.timeline.schedule(50, Timed{9, 1, 0});
    int acts = 0;
    auto act = [&](const Actor &)
    {
        ++acts;
        return 100;
    };
    std::vector<Turn> fired;
    turns.advance(
        act,
        [&](const Timed &)
        { fired.push_back(turns.clock.now()); },
        &bg);
    CHECK_EQ(turns.clock.now(), 1);
    CHECK_EQ(acts, 1);
    // Fast-forward stops on the event that needs the
    // player.
    const Turn ran = turns.fast_forward(
        1000,
        act,
        [](const Timed &e) { return e.kind == 9; },
        &bg);
    CHECK_EQ(turns.clock.now(), 51);
    CHECK_EQ(ran, 50);
    CHECK_EQ(acts, 51);
    CHECK(turns.timeline.size() == 0);
}

} // namespace

int
main()
{
    queue();
    timeline();
    background(false);
    background(true);
    advancing();
    return checks_done("turns_test");
}
