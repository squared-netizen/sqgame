-- build.lua: the sqgame player's build for sqmake (player-app.md).
--
--   sqmake                   build/sqgame.apk, the release build: -O3, no
--                            console, no debug code, no dev art
--   sqmake dev-tiles         fetch and make the CDDA dev tiles (CC BY-SA,
--                            never committed) for the debug build
--   sqmake --debug install   the debug build on the phone: the Console with
--                            sqgame's commands, and the dev tiles if made
--   sqmake cartridges        the test universe and campaign packed into
--                            build/cartridges/ and pushed into the debug
--                            build's files (it starts the app), to Import
--                            from the Cartridges screen
--   sqmake check-release     after `sqmake`: the release library carries no
--                            debug command (its symbols, read after linking)
--
-- Each action names the card it is on in sqIDE's Home (sqmake 0.14.0's
-- group; an older sqmake ignores it): dev-tiles on Build, cartridges on
-- Run, check-release on Test. squared's own (logcat, devices, console,
-- uninstall) are on Device.
--
-- sq/build/template.lua says every setting. The engine comes from this
-- repository (sq/build/package_sqgame.lua). Which squared, as the engine's
-- tests find it (../build.lua): $SQUARED (its squared/ folder), else
-- squared's repository beside sqgame's (~/squared beside ~/sqgame), else
-- the SDK (pkg install squared). The game tests squared's widgets
-- (docs/plans/player-ui-on-squared.md), so a change made in squared for it
-- reaches the phone from a clone before a release of the SDK.
local function local_squared()
  local wanted = os.getenv("SQUARED")
  if wanted and wanted ~= "" then return wanted end
  local beside = "../../squared/packages/package.squared-core/tree/squared"
  if #glob(beside .. "/build/squared.lua") > 0 then return beside end
  return nil
end
app = {
  name = "sqgame",
  package = "dev.squared.sqgame",
  -- squared's modules beyond `import squared;`: Settings (with the file
  -- dialog and the preferences) and sq.declare, which the engine reads
  -- records with.
  -- And sq.plugin: the debug build is also sqIDE's game library for test
  -- play (app.play below; sq_app/src/play_window.cppm).
  uses = {"sq.settings", "sq.dialogs", "sq.preferences", "sq.declare", "sq.code", "sq.plugin"},
  -- Android 15 (API 35), so sqIDE can update the player with no prompt
  -- after its first install (Jesse, 2026-12-29: "Go with the newer
  -- target"). Android skips the prompt only for an app that targets 33 or
  -- later on Android 15, and the bar rises with each Android (squared's
  -- docs/developer/android.md). The template's default is 28.
  target_sdk = 35,
  -- Landscape to play; while the keyboard is up the window turns as the
  -- phone is held (Jesse, 2026-12-30: "I type in portrait, because its
  -- easier").
  turn_to_type = true,
  console = true,
  -- The release build is -O3 (player-app.md, section 1); the template's
  -- -O2 comes first, so this one wins. The debug build keeps -O2 and adds
  -- line tables (-g), so the Console's crash traces and allocation sites
  -- resolve with llvm-addr2line against build/debug/libsqgame.so.
  flags = mode.debug and {"-g"} or {"-O3"},
  squared = local_squared(),
  -- The debug build is linked again as the game library sqIDE's play
  -- window runs (test-play.md, section 2): build/debug/libsqgame-play.so,
  -- where the sqgame plugin's Run finds it in this workspace (decision 74),
  -- `sqmake --debug build/debug/libsqgame-play.so` alone.
  play = mode.debug and {name = "sqgame-play", make = "sqgame::player::play_window::make"} or nil,
}
if app.squared then print("build.lua: squared from " .. app.squared) end

-- The assets each build packs (tileset.md, section 1; decisions 18, 49, 51
-- and 58): sq_app/assets copied into a folder of the build's own,
-- build/debug-assets or build/release-assets, which the template packs
-- (app.assets). The debug build's adds the dev art, CDDA's UltiCa tiles
-- (CC BY-SA 3.0, never in the repo), from ../dev/tiles/ultica, where `sqmake
-- dev-tiles` (tools/dev_tiles.lua) makes them; without them it draws glyphs.
-- The release's never has them, so its APK carries no dev folder at all. A
-- dev/ left in sq_app/assets by an older build is never copied.
local staged = mode.debug and "build/debug-assets/" or "build/release-assets/"
for _, f in ipairs(glob("sq_app/assets/**/*")) do
  local rel = f:sub(#"sq_app/assets/" + 1)
  if rel ~= "SQ-INF/index" and not rel:match("^dev/") then
    local bytes = read_file(f)
    if bytes then write_file(staged .. rel, bytes) end
  end
end
-- The debug console's font (JetBrains Mono NL, SIL OFL 1.1, as sqterm
-- ships it): in the debug build only, as the console is.
if mode.debug then
  for _, f in ipairs(glob("console-fonts/*")) do
    local bytes = read_file(f)
    if bytes then write_file(staged .. "fonts/" .. f:match("([^/]+)$"), bytes) end
  end
end
local found = mode.debug and glob("../dev/tiles/ultica/*") or {}
for _, f in ipairs(found) do
  local bytes = read_file(f)
  if bytes then write_file(staged .. "dev/ultica/" .. f:match("([^/]+)$"), bytes) end
end
if mode.debug and #found == 0 then
  print("build.lua: no dev art in ../dev/tiles/ultica, so this build draws glyphs; " ..
        "`sqmake dev-tiles` makes it (needs git and lua5.4)")
end
app.assets = staged:sub(1, -2)

local built = include("sq/build/template.lua")

-- The test cartridges, packed with sqdrive (as the package's own build packs
-- package.sqgame), then pushed into the debug build's files/ through its
-- Console (sqconsole), where Import... opens: an app may not read another
-- app's files in shared storage (Download) without a storage permission.
local packs = {{"mkdir", "-p", "build/cartridges"}}
local carts = {"universe.colony", "campaign.first-landing"}
local push = {}
for _, c in ipairs(carts) do
  local out = "build/cartridges/" .. c .. ".sq"
  packs[#packs + 1] = {"rm", "-f", out} -- sqdrive pack makes a new file, never over one
  packs[#packs + 1] = {"sqdrive", "pack", "../test/data/" .. c, out}
  push[#push + 1] = "--run 'push " .. out .. "'"
end
packs[#packs + 1] = {"sh", "-c",
  "if [ ! -f build/dev/bridge.conf ]; then " ..
  "echo 'packed build/cartridges/*.sq; install the debug build (sqmake --debug install), then run this again to push them'; exit 0; fi; " ..
  "if command -v sqterm-launch >/dev/null; then sqterm-launch " .. app.package .. "; fi; " ..
  "sqconsole --conf build/dev/bridge.conf --wait 30 " .. table.concat(push, " ") .. " && " ..
  "echo 'pushed into the app: Cartridges, Import..., App, then each .sq' || " ..
  "echo 'could not reach the app: start sqgame, keep it open, and run this again'"}
action{name = "cartridges", group = "run", desc = "pack the test cartridges and push them into the debug build", cmds = packs}

-- The dev art: fetched from CDDA-Tilesets and made by tools/dev_tiles.lua
-- (decision 49). Never committed: the repo is MIT, the art CC BY-SA.
action{name = "dev-tiles", group = "build", desc = "fetch and make the CDDA dev art (debug builds only)", cmd = {"sh", "-c",
  "cd .. && lua5.4 tools/dev_tiles.lua"}}

-- A release build has no console and no debug command: its library's
-- symbols, read after linking (player-app.md, section 10).
local lib = "build/libsqgame.so"
action{name = "check-release", group = "test", desc = "look for debug code in the release library", cmd = {"sh", "-c",
  "nm=$(command -v llvm-nm || echo nm); " ..
  "if [ ! -f " .. lib .. " ]; then echo 'build the release first: sqmake'; exit 1; fi; " ..
  "found=$($nm -C " .. lib .. " | grep -E 'debug_commands|sqgame::Registry|connect_console|squared_console' | head -5); " ..
  "if [ -n \"$found\" ]; then echo 'the release library carries debug code:'; echo \"$found\"; exit 1; fi; " ..
  "echo 'the release library carries no debug command'"}}

return built
