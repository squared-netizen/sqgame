# Tilesets

Three tilesets from CDDA-Tilesets (https://github.com/I-am-Erk/CDDA-Tilesets),
the tilesets Cataclysm: Dark Days Ahead ships, at the commit in `SOURCE`:

- `UltimateCataclysm/`: UltiCa, the game's default tileset.
- `Ultica_iso/`: UltiCa drawn isometric.
- `Chibi_Ultica/`: UltiCa's world with MShockXotto+'s monsters and
  characters.

Each folder is what the game reads: `tile_config.json`, one PNG sheet per
sprite size, `tileset.txt`, `layering.json` and `fallback.png`.

## Credits and license

By the CDDA-Tilesets contributors, under the Creative Commons
Attribution-ShareAlike 3.0 Unported License (CC BY-SA 3.0,
https://creativecommons.org/licenses/by-sa/3.0/), as the game is. Each
tileset's `tileset.txt` and `README.md` carry its own credits; the credits
for single sprites are beside them in CDDA-Tilesets' `gfx/` folders. UltiCa's
filler trees are by Yar (opengameart.org), edited by I-am-Erk. Chibi Ultica's
monsters and characters are MShockXotto+'s, from the MShock and Xotto
tilesets.

Changes: the sprites are composed into sheets by sqgame's
`tools/compose.lua`, a Lua rewrite of CDDA's `compose.py`; no sprite is
redrawn. A work that includes these tilesets is shared under the same
license.

## Refreshing them

    git clone --depth 1 https://github.com/I-am-Erk/CDDA-Tilesets
    lua5.4 tools/tilesets.lua CDDA-Tilesets

from the sqgame repo's root. That composes all three again and records the
new commit in `SOURCE`.
