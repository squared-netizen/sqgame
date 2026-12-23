// Cartridges: manifests, versions, load order, and a
// universe and a campaign loaded packaged
// (cartridges.md, sections 3, 4 and 6).
#include "check.hpp"

import std;
import sq.data;
import sq.cart;
import sq.drive;
import sqgame;

#include "fixtures.hpp"

namespace
{

using namespace fixtures;

using sqgame::Cartridge;

Cartridge
open(const std::filesystem::path &p)
{
    auto c = Cartridge::open(p);
    if (!c.has_value())
    {
        std::println(std::cerr, "{}", c.error());
        std::exit(2);
    }
    return std::move(*c);
}

std::string
load_problem(std::vector<const Cartridge *> set)
{
    auto r = sqgame::load(set);
    if (r.has_value())
    {
        return "loaded";
    }
    return r.error().front().text();
}

void
versions()
{
    using sqgame::in_range;
    CHECK(in_range("1.0.0", ">=1.0.0 <2.0.0").value());
    CHECK(!in_range("2.0.0", ">=1.0.0 <2.0.0").value());
    CHECK(!in_range("2.0.0-alpha.1", "<2.0.0-alpha.0")
               .value());
    CHECK(in_range("2.0.0-alpha.1", "<2.0.0").value());
    CHECK(in_range("1.2.0", "=1.2.0").value());
    CHECK(in_range("1.2.0", "1.2.0").value());
    CHECK(!in_range("1.2.1", "=1.2.0").value());
    CHECK(in_range("1.9.3", "^1.2.0").value());
    CHECK(!in_range("2.0.0", "^1.2.0").value());
    CHECK(in_range("0.2.9", "^0.2.3").value());
    CHECK(!in_range("0.3.0", "^0.2.3").value());
    CHECK(!in_range("1.3.0", "~1.2.0").value());
    CHECK(in_range("3.0.0", "<1.0.0 || >=3.0.0").value());
    CHECK(!in_range("1.0.0", "lots").has_value());
    CHECK(!in_range("one", ">=1.0.0").has_value());
    CHECK(
        sqgame::compare(
            *sqgame::parse_version("1.0.0-alpha.9"),
            *sqgame::parse_version("1.0.0-alpha.10"))
        < 0);
}

void
manifests()
{
    const std::string good = manifest(
        "campaign",
        "campaign.x",
        "1.0.0",
        R"({"id": "universe.colony", "version": ">=1.0.0"})");
    auto m = sqgame::parse_manifest(good);
    CHECK(m.has_value());
    if (m.has_value())
    {
        CHECK(m->kind == sqgame::CartridgeKind::campaign);
        CHECK_EQ(m->needs.size(), 1u);
        CHECK_EQ(m->engine, ">=0.1.0 <0.2.0");
    }
    // A field the engine doesn't know is refused, by
    // name (section 7).
    std::string extra = good;
    extra.replace(
        extra.find("\"load_after\""),
        12,
        "\"colour\": 1, \"load_after\"");
    auto bad = sqgame::parse_manifest(extra);
    CHECK(!bad.has_value());
    if (!bad.has_value())
    {
        CHECK(
            bad.error().find("consumers.sqgame.colour")
            != std::string::npos);
    }
    // A save names exact versions only.
    auto save = sqgame::parse_manifest(manifest(
        "save",
        "save.one",
        "1.0.0",
        R"({"id": "universe.colony", "version": ">=1.0.0"})"));
    CHECK(!save.has_value());
}

void
universe_and_campaign()
{
    const auto u
        = open(pack_folder("test/data/universe.colony"));
    const auto c = open(
        pack_folder("test/data/campaign.first-landing"));
    CHECK_EQ(c.manifest().title, "First Landing");
    auto r = sqgame::load(
        std::vector<const Cartridge *>{&c, &u});
    CHECK(r.has_value());
    if (!r.has_value())
    {
        for (const auto &p : r.error())
        {
            std::println(std::cerr, "{}", p.text());
        }
        return;
    }
    const auto *wall = r->find(
        "terrain",
        "universe.colony:wall.concrete");
    CHECK(wall != nullptr);
    CHECK_EQ(wall->text("name"), "weathered concrete wall");
    CHECK_EQ(wall->history.size(), 2u);
    const auto *fort = r->find(
        "terrain",
        "campaign.first-landing:wall.fort");
    CHECK(fort != nullptr);
    CHECK_EQ(fort->text("name"), "fort wall");
    CHECK_EQ(
        fort->text("broken"),
        "universe.colony:rubble.concrete");
    CHECK_EQ(
        sq::data::write_json(*fort->field("flags")).value(),
        R"(["climbable"])");
    const auto *ramp = r->find(
        "terrain",
        "universe.colony:ramp.concrete.north");
    CHECK_EQ(ramp->integer("move_cost"), 150);
    CHECK_EQ(ramp->integer("top"), 4);
    CHECK(r->find("world", "universe.colony:first-landing")
              ->flag("wraps_x"));
    CHECK(
        r->find(
            "world",
            "campaign.first-landing:fort.cellar")
        != nullptr);
    CHECK(
        r->find("universe", "universe.colony:colony")
        != nullptr);
}

void
refused()
{
    const auto u
        = open(pack_folder("test/data/universe.colony"));
    // A campaign that needs a newer universe (section 6).
    const auto newer = open(pack_files(
        "campaign.newer",
        {{"SQ-INF/manifest.json",
          manifest(
              "campaign",
              "campaign.newer",
              "1.0.0",
              R"({"id": "universe.colony",
                       "version": ">=2.0.0 <3.0.0"})")},
         {"tree/data/.keep", ""}}));
    CHECK_EQ(
        load_problem({&u, &newer}),
        "refused: campaign.newer needs universe.colony "
        ">=2.0.0 <3.0.0; this is universe.colony 1.0.0");
    // One that needs a universe that isn't here.
    const auto missing = open(pack_files(
        "campaign.missing",
        {{"SQ-INF/manifest.json",
          manifest(
              "campaign",
              "campaign.missing",
              "1.0.0",
              R"({"id": "universe.other",
                       "version": ">=1.0.0"})")},
         {"tree/data/.keep", ""}}));
    CHECK_EQ(
        load_problem({&u, &missing}),
        "refused: campaign.missing needs universe.other "
        ">=1.0.0, which is not here");
    // A cycle between add-ons.
    const auto x = open(pack_files(
        "addon.x",
        {{"SQ-INF/manifest.json",
          manifest(
              "addon",
              "addon.x",
              "1.0.0",
              R"({"id": "universe.colony", "version": ">=1.0.0"})",
              R"("addon.y")")}}));
    const auto y = open(pack_files(
        "addon.y",
        {{"SQ-INF/manifest.json",
          manifest(
              "addon",
              "addon.y",
              "1.0.0",
              R"({"id": "universe.colony", "version": ">=1.0.0"})",
              R"("addon.x")")}}));
    CHECK(
        load_problem({&u, &x, &y}).find("a cycle")
        != std::string::npos);
}

/// The load order is the same for every order the
/// add-ons were installed in (section 6).
void
order_is_fixed()
{
    const auto u
        = open(pack_folder("test/data/universe.colony"));
    const auto c = open(
        pack_folder("test/data/campaign.first-landing"));
    const std::string on_u
        = R"({"id": "universe.colony", "version": ">=1.0.0"})";
    const auto a = open(pack_files(
        "addon.a",
        {{"SQ-INF/manifest.json",
          manifest("addon", "addon.a", "1.0.0", on_u)}}));
    const auto b = open(pack_files(
        "addon.b",
        {{"SQ-INF/manifest.json",
          manifest(
              "addon",
              "addon.b",
              "1.0.0",
              on_u
                  + R"(, {"id": "addon.c", "version": "^1.0.0"})")}}));
    const auto cc = open(pack_files(
        "addon.c",
        {{"SQ-INF/manifest.json",
          manifest("addon", "addon.c", "1.0.0", on_u)}}));
    const auto d = open(pack_files(
        "addon.d",
        {{"SQ-INF/manifest.json",
          manifest(
              "addon",
              "addon.d",
              "1.0.0",
              on_u,
              R"("addon.b", "addon.absent")")}}));
    std::vector<const Cartridge *>
        set{&u, &c, &a, &b, &cc, &d};
    std::ranges::sort(set);
    std::optional<std::vector<std::string>> first;
    std::size_t permutations = 0;
    do
    {
        auto order = sqgame::load_order(set);
        CHECK(order.has_value());
        if (!order.has_value())
        {
            std::println(std::cerr, "{}", order.error());
            return;
        }
        std::vector<std::string> ids;
        for (const std::size_t i : *order)
        {
            ids.push_back(set[i]->manifest().id);
        }
        if (!first)
        {
            first = ids;
        }
        CHECK(ids == *first);
        ++permutations;
    } while (std::ranges::next_permutation(set).found);
    CHECK_EQ(permutations, 720u);
    const std::vector<std::string> want{
        "universe.colony",
        "campaign.first-landing",
        "addon.a",
        "addon.c",
        "addon.b",
        "addon.d"};
    CHECK(*first == want);
}

void
corrupt()
{
    const auto path
        = pack_folder("test/data/universe.colony");
    // Change one byte of a record file's stored bytes:
    // sqcart's digest catches it when the entry is read.
    std::uint64_t at = 0;
    {
        auto archive = sq::cart::Archive::open(path);
        CHECK(archive.has_value());
        auto e
            = archive->find("tree/data/terrain/built.json");
        CHECK(e.has_value());
        at = e->offset + e->stored_size / 2;
    }
    std::string bytes;
    {
        std::ifstream in(path, std::ios::binary);
        bytes.assign(
            std::istreambuf_iterator<char>(in),
            {});
    }
    bytes[static_cast<std::size_t>(at)] ^= 0x5a;
    {
        std::ofstream out(path, std::ios::binary);
        out << bytes;
    }
    auto c = Cartridge::open(path);
    bool caught = !c.has_value();
    if (c.has_value())
    {
        auto r = c->records();
        caught = !r.has_value();
    }
    CHECK(caught);
}

} // namespace

int
main()
{
    work_dir("cartridge_test");
    versions();
    manifests();
    universe_and_campaign();
    refused();
    order_is_fixed();
    corrupt();
    return checks_done("cartridge_test");
}
