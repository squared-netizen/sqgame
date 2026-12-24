# plugin.sqgame

The sqgame plugin cartridge (sqgame docs/specs/sqgame-plugin.md). Its
manifest, `SQ-INF/manifest.json`, is written by `sqmake plugin` from the
plugin's program (plugin/) and the debug build's command registry; edit
those, not the manifest. sqIDE reads this folder as the workspace's own
plugin when sqgame's repository is the workspace open.
