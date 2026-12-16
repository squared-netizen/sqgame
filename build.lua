-- build.lua: package.sqgame's build, for sqmake. This file is yours; what the
-- template knows is in sq/build/cartridge.lua (generated).
--
--   sqmake          pack cartridge/ into dist/package.sqgame.sq (and check it)
--   sqmake install  install it, exploded, where sqpg and square find it
cartridge = {kind = "package", id = "package.sqgame"}
include("sq/build/cartridge.lua")

-- sqmake test: the Lua tools' own tests (tools/compose.lua's PNG and JSON).
verb("test", {call = function()
  return exec{"lua5.4", "tools/test/png_test.lua"}
end})
