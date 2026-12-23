// The integer rules (data-format.md, section 8) on table
// cases, negative numbers above all.
#include "check.hpp"

import std;
import sqgame;

int
main()
{
    struct Case
    {
        std::int64_t a, b, q, r;
    };
    for (const Case c :
         {Case{7, 2, 3, 1},
          Case{-7, 2, -4, 1},
          Case{7, -2, -4, -1},
          Case{-7, -2, 3, -1},
          Case{-1, 16, -1, 15},
          Case{-16, 16, -1, 0},
          Case{-17, 16, -2, 15},
          Case{0, 16, 0, 0},
          Case{15, 16, 0, 15}})
    {
        CHECK_EQ(sqgame::floor_div(c.a, c.b), c.q);
        CHECK_EQ(sqgame::floor_mod(c.a, c.b), c.r);
    }
    CHECK_EQ(sqgame::per_mille(10, 333), 3);
    CHECK_EQ(sqgame::per_mille(-10, 333), -4);
    CHECK_EQ(sqgame::per_mille(1000, 1000), 1000);
    for (std::uint64_t n :
         {0ull,
          1ull,
          2ull,
          3ull,
          4ull,
          15ull,
          16ull,
          17ull,
          1'000'000ull,
          999'999ull,
          (1ull << 62) + 12345ull})
    {
        const std::uint64_t r = sqgame::isqrt(n);
        CHECK(r * r <= n);
        CHECK((r + 1) * (r + 1) > n);
    }
    return checks_done("units_test");
}
