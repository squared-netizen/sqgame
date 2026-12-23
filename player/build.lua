-- build.lua: the sqgame player's build for sqmake (player-app.md).
--
--   sqmake                   build/sqgame.apk, the release build: -O3, no
--                            console, no debug code, no dev art
--   sqmake dev-tiles         fetch and make the CDDA dev tiles (CC BY-SA,
--                            never committed) for the debug build
--   sqmake --debug install   the debug build on the phone: the Console with
--                            sqgame's commands, and the dev tiles if made
--   sqmake cartridges        the test universe and campaign packed into
--                            build/cartridges/, to copy to shared storage
--                            and Import from the Cartridges screen
--   sqmake check-release     after `sqmake`: the release library carries no
--                            debug command (its symbols, read after linking)
--
-- sq/build/template.lua says every setting. The engine comes from this
-- repository (sq/build/package_sqgame.lua), squared from the SDK.
app = {
  name = "sqgame",
  package = "dev.squared.sqgame",
  -- squared's modules beyond `import squared;`: Settings (with the file
  -- dialog and the preferences) and sq.declare, which the engine reads
  -- records with.
  uses = {"sq.settings", "sq.dialogs", "sq.preferences", "sq.declare"},
  console = true,
  -- The release build is -O3 (player-app.md, section 1); the template's
  -- -O2 comes first, so this one wins. The debug build keeps -O2 and adds
  -- line tables (-g), so the Console's crash traces and allocation sites
  -- resolve with llvm-addr2line against build/debug/libsqgame.so.
  flags = mode.debug and {"-g"} or {"-O3"},
}

-- The dev art (tileset.md, section 1; decisions 18 and 49): CDDA's UltiCa
-- tiles, CC BY-SA 3.0, in the debug build only and never in the repo.
-- `sqmake dev-tiles` (tools/dev_tiles.lua) fetches and makes them in
-- ../dev/tiles/ultica; they are copied into the assets as this file runs.
-- Without them the debug build draws glyphs. sqmake cannot delete, so a
-- release build that finds them (a debug build's copy left behind)
-- refuses to build rather than ship them.
local dev_art = "sq_app/assets/dev/ultica/"
if mode.debug then
  local found = glob("../dev/tiles/ultica/*")
  for _, f in ipairs(found) do
    local name = f:match("([^/]+)$")
    local bytes = read_file(f)
    if bytes then write_file(dev_art .. name, bytes) end
  end
  if #found == 0 then
    print("build.lua: no dev art in ../dev/tiles/ultica, so this build draws glyphs; " ..
          "`sqmake dev-tiles` makes it (needs git and lua5.4)")
  end
else
  for _, f in ipairs(glob("sq_app/assets/**/LICENSE-CC-BY-SA")) do
    error("build.lua: " .. f .. ": CC BY-SA dev art is in the assets, left by a debug build. " ..
          "A release never carries it (tileset.md): `rm -r sq_app/assets/dev`, then build again.", 0)
  end
end

local built = include("sq/build/template.lua")

-- The test cartridges, packed with sqdrive (as the package's own build packs
-- package.sqgame), for shared storage.
local packs = {{"mkdir", "-p", "build/cartridges"}}
for _, c in ipairs({"universe.colony", "campaign.first-landing"}) do
  local out = "build/cartridges/" .. c .. ".sq"
  packs[#packs + 1] = {"rm", "-f", out} -- sqdrive pack makes a new file, never over one
  packs[#packs + 1] = {"sqdrive", "pack", "../test/data/" .. c, out}
end
packs[#packs + 1] = {"sh", "-c", "echo 'packed build/cartridges/*.sq: copy them to shared storage " ..
                     "(cp build/cartridges/*.sq ~/storage/downloads/) and Import each from the " ..
                     "Cartridges screen'"}
action{name = "cartridges", desc = "pack the test cartridges", cmds = packs}

-- The dev art: fetched from CDDA-Tilesets and made by tools/dev_tiles.lua
-- (decision 49). Never committed: the repo is MIT, the art CC BY-SA.
action{name = "dev-tiles", desc = "fetch and make the CDDA dev art (debug builds only)", cmd = {"sh", "-c",
  "cd .. && lua5.4 tools/dev_tiles.lua"}}

-- A release build has no console and no debug command: its library's
-- symbols, read after linking (player-app.md, section 10).
local lib = "build/libsqgame.so"
action{name = "check-release", desc = "look for debug code in the release library", cmd = {"sh", "-c",
  "nm=$(command -v llvm-nm || echo nm); " ..
  "if [ ! -f " .. lib .. " ]; then echo 'build the release first: sqmake'; exit 1; fi; " ..
  "found=$($nm -C " .. lib .. " | grep -E 'debug_commands|sqgame::Registry|connect_console|sqgame_console' | head -5); " ..
  "if [ -n \"$found\" ]; then echo 'the release library carries debug code:'; echo \"$found\"; exit 1; fi; " ..
  "echo 'the release library carries no debug command'"}}

return built
