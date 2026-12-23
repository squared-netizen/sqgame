-- sq/build/package_sqgame.lua: package.sqgame's part of this app's build.
-- The engine's own build file (../cartridge/tree/sq/build/package_sqgame.lua)
-- names its sources and flags; this one finds them from here, in the
-- repository beside the app, so the player always builds the engine as it
-- is in this checkout. The template's build includes every
-- sq/build/package_*.lua and adds what each returns.
local tree = "../cartridge/tree/"
local pkg = include(tree .. "sq/build/package_sqgame.lua")
local srcs = {}
for _, f in ipairs(pkg.srcs) do srcs[#srcs + 1] = tree .. f end
return {id = pkg.id, srcs = srcs, flags = pkg.flags}
