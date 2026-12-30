-- build.lua: package.sqgame's build, for sqmake. This file is yours; what the
-- template knows is in sq/build/cartridge.lua (generated).
--
--   sqmake          pack cartridge/ into dist/package.sqgame.sq (and check it)
--   sqmake install  install it, exploded, where sqpg and square find it
--   sqmake test     the engine's tests (test/*_test.cpp, headless) and the
--                   Lua tools' own tests (tools/lib's PNG and JSON).
--                   `sqmake --debug test` has squared's and the engine's
--                   asserts on; SQUARED_SANITIZE=1 before it adds
--                   AddressSanitizer and UndefinedBehaviorSanitizer
--                   (squared's build/sanitize.lua). CI runs all three
--                   (.github/workflows/test.yml)
--
-- The engine is C++23 with `import std;` (clang and libc++ 19 or later),
-- built on squared. Which squared: $SQUARED (its squared/ folder), else
-- squared's repository beside this one (../squared, as Jesse's clones
-- are), else the newest installed ($PREFIX/share/squared: pkg install
-- squared).
cartridge = {kind = "package", id = "package.sqgame"}
include("sq/build/cartridge.lua")

local function find_squared()
  local wanted = os.getenv("SQUARED")
  if wanted and wanted ~= "" then return wanted end
  local beside = "../squared/packages/package.squared-core/tree/squared"
  if #glob(beside .. "/build/squared.lua") > 0 then return beside end
  local base = (os.getenv("PREFIX") or "") .. "/share/squared"
  local found = glob(base .. "/*/squared/build/squared.lua")
  table.sort(found)
  if #found > 0 then return found[#found]:match("^(.*)/build/squared%.lua$") end
  return nil
end

local root = find_squared()
local engine_tests = {}
local sanitize = {on = false, flags = {}, command = function(program) return {program} end}
if root then
  local opt = mode.debug and {"-O0", "-g"} or {"-O2", "-g"}
  -- An installed squared from before 1.72.0 has no sanitize.lua.
  if #glob(root .. "/build/sanitize.lua") > 0 then sanitize = include(root .. "/build/sanitize.lua") end
  toolchain.cxxflags = {"-std=c++23", "-stdlib=libc++", opt, sanitize.flags}
  toolchain.cflags = {opt, sanitize.flags}
  toolchain.ldflags = {"-stdlib=libc++", "-pthread", sanitize.flags}
  toolchain.build = sanitize.on and "build/sanitize" or mode.debug and "build/debug" or "build/release"
  -- SQGAME_PICTURES=1 sqmake widgets: the player's own widgets, pictured for
  -- sqIDE's GUI editor with the backend a phone draws with (test/pictures).
  local pictures = os.getenv("SQGAME_PICTURES") ~= nil
  if pictures then toolchain.build = "build/pictures" end
  squared_settings = {root = root, platform = "host", graphics = pictures and "gles" or "null", debug = mode.debug}
  local squared = include(root .. "/build/squared.lua")

  -- The engine: the package's own build file names its sources and the
  -- squared libraries they use.
  local pkg = include("cartridge/tree/sq/build/package_sqgame.lua")
  local srcs = {}
  for _, f in ipairs(pkg.srcs) do srcs[#srcs + 1] = "cartridge/tree/" .. f end
  local deps = {}
  for _, name in ipairs(pkg.squared or {}) do
    deps[#deps + 1] = squared[name] or error("build.lua: squared has no " .. name, 0)
  end
  local warn = {"-Wall", "-Wextra", "-Wpedantic", "-Wshadow", "-Wconversion", "-Wsign-conversion"}
  -- The tests build the debug build's commands too (commands.md: only a
  -- debug build has them; the player's release build leaves this out).
  local engine_flags = {warn, "-DSQGAME_CONSOLE=1"}
  local engine = library{name = "sqgame", srcs = srcs, deps = deps, flags = engine_flags, default = false}

  -- Each test: one program from test/<name>_test.cpp. They run from the
  -- repository's root, where test/data/ is.
  for _, src in ipairs(glob("test/*_test.cpp")) do
    local t = src:match("([^/]+)%.cpp$")
    if t ~= "player_test" and t ~= "player_walk_test" and t ~= "test_play_test" and t ~= "plugin_tool_test" then
      engine_tests[#engine_tests + 1] = exe{name = "test/" .. t, srcs = {src}, deps = {engine},
                                            flags = engine_flags, default = false}
    end
  end

  -- The player app's own modules (player/sq_app/src), on the host with
  -- squared's null graphics: the app driven by its tests as the phone
  -- would (player-app.md, section 10). main.cpp, the Android entry, stays
  -- out; the test gives squared_main.
  -- The debug console is a tui program (sq.tui, squared's package beside
  -- its core) shown in sq.code's CellView (player-ui-on-squared.md).
  local tui = root .. "/../../../package.squared-tui/tree/sq_pkg/squared_tui"
  local player_srcs = glob("player/sq_app/src/*.cppm")
  for _, f in ipairs(glob(tui .. "/*.cppm")) do player_srcs[#player_srcs + 1] = f end
  for _, f in ipairs(glob(tui .. "/src/*.cpp")) do player_srcs[#player_srcs + 1] = f end
  -- The player's screens are layout files (player/sq/layouts, with
  -- player/sq/names.json), compiled by sqgui-gen as the template's build
  -- does for the phone, so the tests run the same screens.
  local player_gen = "build/gen-player"
  local player_layouts = glob("player/sq/layouts/*.json")
  local gen_inputs = {"player/sq/names.json"}
  for _, f in ipairs(player_layouts) do gen_inputs[#gen_inputs + 1] = f end
  local gen_listed = write_file(player_gen .. "/inputs", table.concat(gen_inputs, "\n") .. "\n")
  local layouts_cpp = player_gen .. "/layouts.cpp"
  target{out = layouts_cpp, ins = {gen_inputs, gen_listed}, desc = "sqgui-gen player", cmds = {
    {os.getenv("SQGUI_GEN") or "sqgui-gen", "--names", "player/sq/names.json",
     "--layouts", "player/sq/layouts", "--out", player_gen},
    {"touch", layouts_cpp}}}
  -- In the player's library, as the phone's build compiles it into the
  -- app; ui.cppm calls layouts::all() itself, so the linker takes these
  -- definitions and not squared's weak empty ones.
  player_srcs[#player_srcs + 1] = {layouts_cpp, imports = {"sq.gui", "sq.messaging", "std"}}
  local player = library{name = "sqgame_player", srcs = player_srcs,
                         deps = {engine, squared.all, squared.settings, squared.dialogs, squared.code,
                                 squared.term, squared.plugin},
                         flags = {engine_flags, "-I" .. player_gen}, default = false}
  if pictures then
    local wraps = {}
    for _, w in ipairs({"eglGetDisplay", "eglChooseConfig", "eglCreateWindowSurface"}) do
      wraps[#wraps + 1] = "-Wl,--wrap=" .. w
    end
    local program = exe{name = "widgets", srcs = {"test/pictures/widgets.cpp", "test/pictures/window.cpp"},
                        deps = {player}, flags = engine_flags, link = {wraps, "-lEGL", "-lGLESv2"}, default = false}
    action{name = "widgets", desc = "player/widgets: a picture and the size of each of the player's own widgets",
           needs = {program}, cmd = {program}}
  end
  engine_tests[#engine_tests + 1] = exe{name = "test/player_test", srcs = {"test/player_test.cpp"},
                                        deps = {player}, flags = engine_flags, default = false}
  engine_tests[#engine_tests + 1] = exe{name = "test/test_play_test", srcs = {"test/test_play_test.cpp"},
                                        deps = {player}, flags = engine_flags, default = false}
  engine_tests[#engine_tests + 1] = exe{name = "test/player_walk_test", srcs = {"test/player_walk_test.cpp"},
                                        deps = {player, squared.walk}, flags = engine_flags, default = false}
  -- The sqgame plugin's program (plugin/, sqgame-plugin.md): an SDK tool
  -- sqIDE calls, build/<mode>/sqgame. `sqmake tool` builds it, `sqmake
  -- install-tool` puts it in $PREFIX/bin, and `sqmake plugin` writes the
  -- plugin cartridge's manifest (plugins/plugin.sqgame) and packs it.
  local tool_lib = library{name = "sqgame_plugin_tool", srcs = {"plugin/tool.cppm", "plugin/tool.cpp"},
                           deps = {engine}, flags = engine_flags, default = false}
  local tool = exe{name = "sqgame", srcs = {"plugin/main.cpp"}, deps = {tool_lib},
                   flags = engine_flags, default = false}
  engine_tests[#engine_tests + 1] = exe{name = "test/plugin_tool_test", srcs = {"test/plugin_tool_test.cpp"},
                                        deps = {tool_lib}, flags = engine_flags, default = false}
  action{name = "tool", desc = "the plugin's program, " .. tool, needs = {tool},
         cmd = {"sh", "-c", "echo built " .. tool}}
  action{name = "install-tool", desc = "the plugin's program into $PREFIX/bin (the prefix of the app whose terminal runs it)",
         needs = {tool}, cmd = {"sh", "-c", "cp " .. tool .. " \"${PREFIX:?run in sqterm}/bin/sqgame\" && echo installed sqgame in $PREFIX/bin"}}
  action{name = "plugin", desc = "the plugin cartridge's manifest written and packed (dist/plugin.sqgame.sq)",
         needs = {tool}, cmds = {
           {"sh", "-c", tool .. " manifest > plugins/plugin.sqgame/SQ-INF/manifest.json"},
           {"mkdir", "-p", "dist"},
           {"rm", "-f", "dist/plugin.sqgame.sq"},
           {"sqdrive", "pack", "plugins/plugin.sqgame", "dist/plugin.sqgame.sq"},
         }}
end

verb("test", {needs = engine_tests, call = function()
  local failed = 0
  if not root then
    print("engine tests skipped: no squared (set SQUARED, clone squared beside this, or pkg install squared)")
  end
  for _, t in ipairs(engine_tests) do
    if exec{sanitize.command(t)} ~= 0 then failed = failed + 1 end
  end
  if exec{"lua5.4", "tools/test/png_test.lua"} ~= 0 then failed = failed + 1 end
  print(failed == 0 and "tests passed" or (failed .. " test(s) failed"))
  return failed == 0 and 0 or 1
end})
