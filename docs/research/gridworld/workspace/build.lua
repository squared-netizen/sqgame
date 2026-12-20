-- build.lua: Gridworld's build for sqmake: `sqmake` makes
-- build/Gridworld, `sqmake run` runs it, `sqmake test` runs the tests
-- (the same program make's Makefile builds). This file is yours; what the
-- template knows is in sq/build/template.lua, which says every setting.
app = {
	name = "Gridworld",
	std = "c++23",
	optimize =false
}
include("sq/build/template.lua")
