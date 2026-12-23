// sqgame.units: integer arithmetic every system shares
// (docs/specs/data-format.md, sections 7 and 8).
//
// Every division rounds toward minus infinity and a
// remainder is never negative, so -1 / 16 is -1, as
// coordinates need. Intermediate products use 64 bits.

export module sqgame.units;

import std;

export namespace sqgame
{

/// a / b rounded toward minus infinity. b is not 0.
[[nodiscard]] constexpr std::int64_t
floor_div(std::int64_t a, std::int64_t b) noexcept
{
    std::int64_t q = a / b;
    if ((a % b != 0) && ((a < 0) != (b < 0)))
    {
        --q;
    }
    return q;
}

/// a mod b with the sign of b: 0 to b - 1 for b > 0.
[[nodiscard]] constexpr std::int64_t
floor_mod(std::int64_t a, std::int64_t b) noexcept
{
    return a - floor_div(a, b) * b;
}

/// A per-mille share of x: floor(x * p / 1000).
[[nodiscard]] constexpr std::int64_t
per_mille(std::int64_t x, std::int64_t p) noexcept
{
    return floor_div(x * p, 1000);
}

/// The largest r with r * r <= n.
[[nodiscard]] constexpr std::uint64_t
isqrt(std::uint64_t n) noexcept
{
    if (n < 2)
    {
        return n;
    }
    std::uint64_t r = static_cast<std::uint64_t>(
        std::sqrt(static_cast<double>(n)));
    while (r * r > n)
    {
        --r;
    }
    while ((r + 1) * (r + 1) <= n)
    {
        ++r;
    }
    return r;
}

} // namespace sqgame
