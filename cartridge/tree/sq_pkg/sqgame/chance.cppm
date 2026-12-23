// sqgame.chance: the one random stream, for the few
// places Jesse kept chance (docs/specs/resolution.md,
// section 1): choosing among outcomes a function has
// already decided (which body part, which injury), the
// spread of a long-range shot, and the near-equals
// swing. Nothing else in the engine draws from it.
//
// A PCG generator (PCG-XSH-RR, 64-bit state, 32-bit
// output), seeded when a game starts and saved with the
// clock. Tests fix the seed. The game promises no replay
// (Jesse, 2026-12-20), but the same seed and the same
// calls give the same numbers, which tests rely on.

export module sqgame.chance;

import std;

export namespace sqgame
{

/// The random stream.
class Random
{
public:
    Random() noexcept
        : Random(0x853c49e6748fea9bULL)
    {
    }

    explicit Random(
        std::uint64_t seed,
        std::uint64_t stream
        = 0xda3e39cb94b95bdbULL) noexcept
    {
        reseed(seed, stream);
    }

    void
    reseed(
        std::uint64_t seed,
        std::uint64_t stream) noexcept
    {
        state_ = 0;
        inc_ = (stream << 1) | 1;
        static_cast<void>(next());
        state_ += seed;
        static_cast<void>(next());
    }

    /// Its state and stream, for a save.
    [[nodiscard]] std::pair<std::uint64_t, std::uint64_t>
    raw() const noexcept
    {
        return {state_, inc_};
    }

    /// Its state and stream back from a save.
    void
    set_raw(std::uint64_t state, std::uint64_t inc) noexcept
    {
        state_ = state;
        inc_ = inc | 1;
    }

    /// 32 random bits.
    [[nodiscard]] std::uint32_t
    next() noexcept
    {
        const std::uint64_t old = state_;
        state_ = old * 6364136223846793005ULL + inc_;
        const auto shifted = static_cast<std::uint32_t>(
            ((old >> 18) ^ old) >> 27);
        const auto rot
            = static_cast<std::uint32_t>(old >> 59);
        return (shifted >> rot)
               | (shifted << ((~rot + 1) & 31));
    }

    /// A whole number from 0 to n - 1, every one equally
    /// likely (Lemire's method, no modulo bias). n > 0.
    [[nodiscard]] std::uint32_t
    below(std::uint32_t n) noexcept
    {
        std::uint64_t m = std::uint64_t{next()} * n;
        auto low = static_cast<std::uint32_t>(m);
        if (low < n)
        {
            const std::uint32_t floor = (~n + 1) % n;
            while (low < floor)
            {
                m = std::uint64_t{next()} * n;
                low = static_cast<std::uint32_t>(m);
            }
        }
        return static_cast<std::uint32_t>(m >> 32);
    }

    /// A whole number from lo to hi, both included.
    [[nodiscard]] std::int32_t
    between(std::int32_t lo, std::int32_t hi) noexcept
    {
        if (hi <= lo)
        {
            return lo;
        }
        const auto span = static_cast<std::uint32_t>(
            static_cast<std::int64_t>(hi) - lo + 1);
        return static_cast<std::int32_t>(
            lo + static_cast<std::int64_t>(below(span)));
    }

    /// An index into `weights`, each chosen in proportion
    /// to its weight (weights of 0 never). All weights 0
    /// or none: 0.
    [[nodiscard]] std::size_t
    weighted(std::span<const std::int64_t> weights) noexcept
    {
        std::int64_t total = 0;
        for (const std::int64_t w : weights)
        {
            total += w > 0 ? w : 0;
        }
        if (total <= 0)
        {
            return 0;
        }
        // Totals here are body-part shares and injury
        // weights: far below 2^32.
        std::int64_t pick = below(
            static_cast<std::uint32_t>(
                std::min<std::int64_t>(
                    total,
                    0xffffffffLL)));
        for (std::size_t i = 0; i < weights.size(); ++i)
        {
            const std::int64_t w
                = weights[i] > 0 ? weights[i] : 0;
            if (pick < w)
            {
                return i;
            }
            pick -= w;
        }
        return weights.size() - 1;
    }

    /// Its state, for the save.
    [[nodiscard]] std::pair<std::uint64_t, std::uint64_t>
    state() const noexcept
    {
        return {state_, inc_};
    }

    void
    restore(std::uint64_t state, std::uint64_t inc) noexcept
    {
        state_ = state;
        inc_ = inc | 1;
    }

    friend bool
    operator==(const Random &, const Random &) = default;

private:
    std::uint64_t state_ = 0;
    std::uint64_t inc_ = 1;
};

} // namespace sqgame
