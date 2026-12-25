-- sq/build/package_sqgame.lua: package.sqgame's part of the build, for
-- sqmake. GENERATED: package.sqgame owns this file and replaces it on update.
--
-- The template's build (sq/build/template.lua) includes every
-- sq/build/package_*.lua, after the kits', and adds what each returns.
-- `squared` names the squared libraries the engine is built on (the keys of
-- squared's build/squared.lua; preferences brings sq.drive and sq.cart).
local dir = "sq_pkg/sqgame/"
local srcs = {}
for _, f in ipairs({"units", "ids", "places", "schema", "kinds", "records",
                    "cartridge", "coords", "map", "turns", "payload",
                    "chunks", "save", "chance", "rules",
                    "lists", "catalog", "entities",
                    "game", "inventory", "combat", "vessels",
                    "verbs", "equipment", "minds", "play",
                    "sight", "memory", "view", "session", "tileset",
                    "input", "actions", "commands",
                    "sqgame"}) do
  srcs[#srcs + 1] = dir .. f .. ".cppm"
end
-- The debug build's commands (commands.md, section 4): the module is
-- empty without SQGAME_CONSOLE, so a release build links none of it.
local debug = mode ~= nil and mode.debug
return {
  id = "package.sqgame",
  srcs = srcs,
  flags = debug and {"-DSQGAME_CONSOLE=1"} or {},
  squared = {"data", "declare", "preferences"},
}
