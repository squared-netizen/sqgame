// The coordinate ladder (coordinates.md, section 7).
#include "check.hpp"

import std;
import sqgame;

namespace
{

using namespace sqgame;

// Mixing scales or origins does not compile.
template <class A, class B>
concept comparable = requires(A a, B b) { a == b; };
template <class A, class B>
concept subtractable = requires(A a, B b) { a - b; };
template <class P>
concept has_chunk = requires(P p) { chunk_of(p); };
template <class P>
concept has_local = requires(P p) { local_of(p); };
static_assert(!comparable<TileAbs, ChunkAbs>);
static_assert(!comparable<TileAbs, TileBubble>);
static_assert(!subtractable<TileAbs, ChunkAbs>);
static_assert(!has_chunk<TileLocal>);
static_assert(!has_local<ChunkAbs>);
static_assert(comparable<TileAbs, TileAbs>);
static_assert(has_chunk<TileAbs>);
static_assert(sizeof(TileAbs) == 12);

void
conversions()
{
    struct Case
    {
        std::int32_t tile, chunk, block, region, local;
    };
    for (const Case c :
         {Case{0, 0, 0, 0, 0},
          Case{15, 0, 0, 0, 15},
          Case{16, 1, 0, 0, 0},
          Case{-1, -1, -1, -1, 15},
          Case{-16, -1, -1, -1, 0},
          Case{-17, -2, -1, -1, 15},
          Case{63, 3, 0, 0, 15},
          Case{64, 4, 1, 0, 0},
          Case{-65, -5, -2, -1, 15},
          Case{4095, 255, 63, 0, 15},
          Case{4096, 256, 64, 1, 0},
          Case{-4097, -257, -65, -2, 15}})
    {
        const TileAbs t{c.tile, c.tile, 3};
        CHECK_EQ(chunk_of(t).x, c.chunk);
        CHECK_EQ(chunk_of(t).y, c.chunk);
        CHECK_EQ(block_of(t).x, c.block);
        CHECK_EQ(region_of(t).x, c.region);
        CHECK_EQ(local_of(t).x, c.local);
        CHECK_EQ(int{chunk_of(t).z}, 3);
        // Round trip.
        CHECK(tile_at(chunk_of(t), local_of(t)) == t);
        CHECK(
            coarser<Scale::block>(chunk_of(t))
            == block_of(t));
        CHECK(
            coarser<Scale::region>(block_of(t))
            == region_of(t));
    }
    const ChunkAbs bubble{-4, 7, 0};
    const TileAbs t{-50, 130, -2};
    CHECK(from_bubble(in_bubble(t, bubble), bubble) == t);
    CHECK_EQ(in_bubble(t, bubble).x, -50 + 64);
}

void
wrapping()
{
    const Edges e{4096, 2048, true};
    CHECK_EQ(wrapped_x(-1, e), 4095);
    CHECK_EQ(wrapped_x(4096, e), 0);
    CHECK_EQ(wrapped_x(-4097, e), 4095);
    // The two tiles at the east and west edges are
    // neighbours, a step apart.
    const TileAbs west{0, 100, 0};
    const TileAbs east{4095, 100, 0};
    CHECK_EQ(delta_x(east.x, west.x, e), 1);
    CHECK_EQ(delta_x(west.x, east.x, e), -1);
    CHECK_EQ(move_distance(west, east, e), 1);
    CHECK(neighbour(east, 2, e) == west);
    CHECK(neighbour(west, 6, e) == east);
    // y stops: off the map.
    CHECK(!on_map(TileAbs{5, -1, 0}, e));
    CHECK(!on_map(TileAbs{5, 2048, 0}, e));
    CHECK(on_map(TileAbs{-5, 5, 0}, e));
    const Edges ship{12, 6, false};
    CHECK(!on_map(TileAbs{12, 0, 0}, ship));
    CHECK_EQ(delta_x(0, 11, ship), 11);
}

void
distances()
{
    const Edges e{};
    CHECK_EQ(
        move_distance(
            TileAbs{0, 0, 0},
            TileAbs{3, -5, 0},
            e),
        5);
    CHECK_EQ(
        move_distance(
            TileAbs{0, 0, 0},
            TileAbs{3, 3, 2},
            e),
        5);
    CHECK_EQ(
        distance_squared_mm(
            TileAbs{0, 0, 0},
            TileAbs{3, 4, 0},
            e),
        25'000'000);
    CHECK_EQ(
        distance_squared_mm(
            TileAbs{0, 0, 0},
            TileAbs{0, 0, 1},
            e),
        9'000'000);
    CHECK_EQ(
        isqrt(
            static_cast<std::uint64_t>(distance_squared_mm(
                TileAbs{0, 0, 0},
                TileAbs{3, 4, 0},
                e))),
        5000u);
    // Neighbours: 4 sides, 8 headings clockwise from
    // north, up and down.
    CHECK(sides[0] == (Delta{0, -1, 0}));
    CHECK(headings[1] == (Delta{1, -1, 0}));
    CHECK(headings[4] == (Delta{0, 1, 0}));
    CHECK((TileAbs{1, 1, 0} + up).z == 1);
    CHECK((TileAbs{1, 1, 0} + down).z == -1);
}

} // namespace

int
main()
{
    conversions();
    wrapping();
    distances();
    return checks_done("coords_test");
}
