// test/fixtures.hpp: cartridges for the tests, packed as
// the game reads them. Include after `import std;`,
// `import sq.drive;` and `import sqgame;`: it includes
// nothing.
//
//   work = work_dir("cartridge_test");
//   auto path = pack_folder("test/data/universe.colony");
//   auto path = pack_files("addon.a", {{"SQ-INF/manifest.json", ...}});
//
// Every cartridge is packed afresh into build/test-work/,
// which each test empties first.

#pragma once

namespace fixtures
{

inline std::filesystem::path work;

inline std::filesystem::path
work_dir(std::string_view test)
{
    const std::filesystem::path d
        = std::filesystem::path("build/test-work") / test;
    std::filesystem::remove_all(d);
    std::filesystem::create_directories(d);
    work = d;
    return d;
}

inline std::filesystem::path
pack_folder(const std::filesystem::path &folder)
{
    const auto out = work / (folder.filename().string() + ".sq");
    std::filesystem::remove(out);
    auto r = sq::drive::pack(folder, out);
    if (!r.has_value())
    {
        std::println(std::cerr,
                     "pack {}: {}",
                     folder.string(),
                     r.error().what());
        std::exit(2);
    }
    return out;
}

inline std::filesystem::path
pack_files(std::string_view name,
           const std::map<std::string, std::string> &files)
{
    const auto dir = work / "src" / name;
    std::filesystem::remove_all(dir);
    for (const auto &[path, text] : files)
    {
        const auto p = dir / path;
        std::filesystem::create_directories(p.parent_path());
        std::ofstream(p) << text;
    }
    return pack_folder(dir);
}

inline std::string
manifest(std::string_view kind,
         std::string_view id,
         std::string_view version,
         std::string_view needs,
         std::string_view after = "")
{
    return std::format(
        R"({{"format": "squared-cartridge", "format_version": 3,
"kind": "{}", "id": "{}", "version": "{}", "tree": "tree/",
"title": "{}", "consumers": {{"sqgame": {{"data_format": 1,
"requires": {{"engine": ">=0.1.0 <0.2.0",
"cartridges": [{}]}}, "load_after": [{}]}}}}}})",
        kind,
        id,
        version,
        id,
        needs,
        after);
}

} // namespace fixtures
