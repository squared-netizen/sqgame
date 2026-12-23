// Attributes, derived values, pools, skills and outcome
// bands (attributes.md and skills.md, section 9 of each),
// and the random stream.
#include "check.hpp"

import std;
import sqgame;

namespace
{

using namespace sqgame;

void
modifiers()
{
    // The table: 0 gives -5, 8 gives -1, 10 and 11 give 0,
    // 12 gives +1, 16 gives +3, 30 gives +10.
    CHECK_EQ(mod(0), -5);
    CHECK_EQ(mod(1), -5);
    CHECK_EQ(mod(8), -1);
    CHECK_EQ(mod(9), -1);
    CHECK_EQ(mod(10), 0);
    CHECK_EQ(mod(11), 0);
    CHECK_EQ(mod(12), 1);
    CHECK_EQ(mod(16), 3);
    CHECK_EQ(mod(30), 10);
    for (std::int32_t s = 0; s <= 40; ++s)
    {
        // floor((s - 10) / 2), checked another way.
        const std::int32_t want
            = s >= 10 ? (s - 10) / 2 : -((11 - s) / 2);
        CHECK_EQ(mod(s), want);
    }
}

void
zero_and_absent()
{
    Attributes a;
    a.set(Attr::speed, 0);
    CHECK(incapacity(a).cannot_move);
    CHECK(incapacity(a).helpless());
    Attributes plant;
    plant.remove(Attr::iq);
    CHECK(!incapacity(plant).unconscious);
    CHECK_EQ(plant[Attr::iq], 10);
    CHECK_EQ(plant.modifier(Attr::iq), 0);
    CHECK(!plant.has(Attr::iq));
}

void
derived()
{
    const Attributes human;
    const Derived d = derive(human, Bases{12, 24});
    CHECK_EQ(d.hp_max, 22);
    CHECK_EQ(d.pdc_max, 44);
    CHECK_EQ(d.wound_threshold, 5);
    CHECK_EQ(d.ap, 100);
    CHECK_EQ(d.focus_max, 100);
    CHECK_EQ(d.stamina_max, 100);
    CHECK_EQ(d.carry_g, 40000);
    CHECK_EQ(d.walk_mm, 1400);
    CHECK_EQ(d.run_mm, 3500);
    CHECK_EQ(d.jump_mm, 400);
    CHECK_EQ(d.leap_mm, 2000);
    CHECK_EQ(step_cost(100, 1400), 71);
    CHECK_EQ(step_cost(100, 3500), 28);
    // A universe tunes a constant, not a formula: an
    // HP base of 20 gives an ordinary human 30.
    CHECK_EQ(derive(human, Bases{20, 24}).hp_max, 30);
    Tuning t;
    t.hp_mod_factor = 3;
    Attributes tough;
    tough.set(Attr::endurance, 14);
    CHECK_EQ(derive(tough, Bases{12, 24}, t).hp_max, 32);
    // At least 1.
    Attributes frail;
    frail.set(Attr::endurance, 0);
    frail.set(Attr::strength, 0);
    CHECK(derive(frail, Bases{0, 0}).hp_max >= 1);
    CHECK(derive(frail, Bases{0, 0}).pdc_max >= 1);
    // Monotonic: more Strength never lowers carry or PDC,
    // more Endurance never lowers HP, PDC or Stamina.
    Derived last = derive(Attributes{}, Bases{});
    for (std::int32_t s = 0; s <= 40; ++s)
    {
        Attributes a;
        a.set(Attr::strength, s);
        a.set(Attr::endurance, s);
        const Derived now = derive(a, Bases{});
        if (s > 0)
        {
            CHECK(now.carry_g >= last.carry_g);
            CHECK(now.pdc_max >= last.pdc_max);
            CHECK(now.hp_max >= last.hp_max);
            CHECK(now.stamina_max >= last.stamina_max);
            CHECK(
                tolerance(s, 0, 0)
                >= tolerance(s - 1, 0, 0));
        }
        last = now;
    }
    // Bands, one at each edge.
    CHECK_EQ(attr_band(0), 0);
    CHECK_EQ(attr_band(5), 1);
    CHECK_EQ(attr_band(10), 3);
    CHECK_EQ(attr_band(30), 6);
    CHECK_EQ(attr_band(31), 7);
}

void
pools()
{
    Pool p{50, 100};
    CHECK(p.band() == PoolBand::full);
    p.cur = 49;
    CHECK(p.band() == PoolBand::strained);
    p.cur = 20;
    CHECK(p.band() == PoolBand::strained);
    p.cur = 19;
    CHECK(p.band() == PoolBand::exhausted);
    CHECK_EQ(p.modifier(), -5);
    CHECK_EQ(p.spend(30), 19);
    CHECK_EQ(p.cur, 0);
    CHECK_EQ(p.restore(500), 100);
}

/// Deplete a pool `times` times, with rests between.
Weariness
deplete(
    std::int32_t times,
    std::int32_t attribute,
    std::int32_t training)
{
    Meter m;
    Pool p{100, 100};
    for (std::int32_t i = 0; i < times; ++i)
    {
        p.cur = 10;
        note_depletion(m, p);
        p.cur = 100;
        note_depletion(m, p);
    }
    return weariness(
        m.count,
        tolerance(attribute, training, 0));
}

void
tolerances()
{
    // Jesse's scholar: Endurance 8, tolerance 1, Fatigued
    // on the second depletion.
    CHECK(deplete(1, 8, 0) == Weariness::none);
    CHECK(deplete(2, 8, 0) == Weariness::tired);
    // The spec ops soldier: Endurance 14 and Will 13 with
    // conditioning and concentration 6: tolerances 4 and
    // 4, not tired after four of each.
    CHECK_EQ(tolerance(14, 6, 0), 4);
    CHECK_EQ(tolerance(13, 6, 0), 4);
    CHECK(deplete(4, 14, 6) == Weariness::none);
    CHECK(deplete(4, 13, 6) == Weariness::none);
    // A depletion counts once while the pool stays down.
    Meter m;
    Pool p{5, 100};
    note_depletion(m, p);
    note_depletion(m, p);
    CHECK_EQ(m.count, 1);
}

void
skills()
{
    CHECK_EQ(practice_level(99), 0);
    CHECK_EQ(practice_level(100), 1);
    CHECK_EQ(practice_level(2500), 5);
    CHECK_EQ(practice_level(9999), 9);
    CHECK_EQ(practice_level(10000), 10);
    // Every core skill has its id and a specialization
    // where the table gives one.
    CHECK_EQ(core_skills().size(), std::size_t{10});
    CHECK(core_skill("observation") != nullptr);
    CHECK(core_skill("conditioning")->hidden);
    CHECK_EQ(specialization_of(skill::melee, "blades"), 2);
    // Practice stops at theory + 2.
    Skills s;
    s.entry(skill::melee).theory = 1;
    for (int i = 0; i < 1000; ++i)
    {
        s.practise(skill::melee, 0, 50, 1);
    }
    CHECK_EQ(s.level(skill::melee), 3);
    // A specialist adds 1 in its field.
    s.set_level(skill::marksmanship, 2);
    s.set_level(skill::marksmanship, 2, 1);
    CHECK_EQ(s.level(skill::marksmanship), 2);
    CHECK_EQ(s.level(skill::marksmanship, 1), 3);
    CHECK_EQ(s.level(skill::marksmanship, 2), 2);
    // Experience from practice: none for 0, half for a
    // failure.
    CHECK_EQ(practice_xp(0, 6), 0u);
    CHECK_EQ(practice_xp(3, 6), 2u);
    CHECK_EQ(practice_xp(-3, 6), 1u);
    CHECK_EQ(practice_xp(2, -3), 1u);
}

void
rusting()
{
    // A month unused costs nothing yet; then 1 per-mille
    // a day, at least 1.
    SkillEntry e;
    e.skill = skill::marksmanship;
    e.practice_xp = 6400;
    e.peak = 8;
    e.last_used = 0;
    for (std::uint32_t d = 1; d < 30; ++d)
    {
        rust(e, d);
    }
    CHECK_EQ(e.practice_xp, 6400u);
    rust(e, 30);
    CHECK_EQ(e.practice_xp, 6394u);
    // A long absence stops at half the peak level: a
    // level 8 marksman never drops under level 4.
    for (std::uint32_t d = 31; d < 30 * 365; ++d)
    {
        rust(e, d);
    }
    CHECK_EQ(e.practice_xp, xp_for_level(4));
    CHECK_EQ(practice_level(e.practice_xp), 4);
}

void
bands()
{
    const std::array<std::int32_t, 31> want{
        -4, -4, -4, -4, -4, -4, -3, -3, -3, -2, -2,
        -2, -1, -1, -1, 0,  1,  1,  1,  2,  2,  2,
        3,  3,  3,  4,  4,  4,  5,  5,  5};
    for (std::int32_t o = -15; o <= 15; ++o)
    {
        CHECK_EQ(
            outcome_band(o),
            want[static_cast<std::size_t>(o + 15)]);
    }
    CHECK_EQ(outcome_band(-100), -4);
    CHECK_EQ(outcome_band(100), 5);
    CHECK(band_words(1) == "partial");
}

void
random_stream()
{
    Random a(42);
    Random b(42);
    for (int i = 0; i < 100; ++i)
    {
        CHECK_EQ(a.next(), b.next());
    }
    // Every value of a small range comes up, evenly.
    std::array<int, 3> seen{};
    for (int i = 0; i < 30000; ++i)
    {
        const std::int32_t v = a.between(-1, 1);
        CHECK(v >= -1 && v <= 1);
        ++seen[static_cast<std::size_t>(v + 1)];
    }
    for (const int n : seen)
    {
        CHECK(n > 9500 && n < 10500);
    }
    // Weighted: a zero weight never comes up.
    const std::array<std::int64_t, 3> w{0, 1, 3};
    std::array<int, 3> got{};
    for (int i = 0; i < 4000; ++i)
    {
        ++got[a.weighted(w)];
    }
    CHECK_EQ(got[0], 0);
    CHECK(got[2] > got[1] * 2);
    // State survives a save.
    Random c;
    c.restore(a.state().first, a.state().second);
    CHECK_EQ(c.next(), a.next());
}

} // namespace

int
main()
{
    modifiers();
    zero_and_absent();
    derived();
    pools();
    tolerances();
    skills();
    rusting();
    bands();
    random_stream();
    return checks_done("rules_test");
}
