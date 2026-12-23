# package.sqgame

A tile and turn-based story engine on squared, in the style of Cataclysm: DDA

Made by squared-pg 0.1.0-alpha.9 from template.package 0.1.0.

This workspace makes a **package**: reusable squared code that a workspace
takes in as source, in the cartridge in `cartridge/`, exploded.

```
cartridge/                 the package: what ships
  SQ-INF/manifest.json     what it is, provides and needs
  tree/                    what it adds to a workspace that uses it
    sq_pkg/sqgame/sqgame.cppm   its C++ module
    sq/build/package_sqgame.lua           its part of the build
build.lua                  yours
sq/build/cartridge.lua     the template's: pack and install
```

```sh
sqmake            # pack it into dist/package.sqgame.sq (sqdrive checks it)
sqmake install    # install it, exploded, where sqpg finds it
sqpg new probe -t template.terminal.cpp --package package.sqgame
```

In the new workspace, `import sqgame;`.

A kit bridges something outside squared; a package is squared code itself.

## The engine

The engine is C++23 modules in `cartridge/tree/sq_pkg/sqgame/`, built on
squared (sq.data, sq.declare, sq.drive and sq.cart). Sprint 2 is its
headless core ([docs/plans/sqgame.md](docs/plans/sqgame.md)), written to the
specs in [docs/specs/](docs/specs/README.md):

| Module | What it is | Spec |
| --- | --- | --- |
| `sqgame.units` | floor division and modulo, per-mille, integer square root | data format, 7 and 8 |
| `sqgame.ids` | ids and full ids (`cartridge:id`) | data format, 4 |
| `sqgame.places` | where each value of a JSON text is, for problems | data format, 10 |
| `sqgame.schema` | field types, checks, JSON Schema export | data format, 3 and 7 |
| `sqgame.kinds` | the record kinds and their schemas | data format, 3 |
| `sqgame.records` | the loader: inheritance, merging, validation | data format, 5, 6 and 10 |
| `sqgame.cartridge` | manifests, versions, load order, reading packaged | cartridges |
| `sqgame.coords` | typed points by scale and origin, conversions, wrapping, distance | coordinate ladder |
| `sqgame.map` | 8-byte cells, chunks, grids nested in grids, shapes, the bubble | map model |
| `sqgame.payload` | save entries: header, string palette, sections, value trees, text form | save format, 3 and 4 |
| `sqgame.chunks` | stored chunks: a palette per level, 1 to 8-bit indexes, fields and triggers | stored chunks |
| `sqgame.save` | saves on sqdrive: background writes, header last, commits, loading, versions | save format |
| `sqgame.turns` | the clock, the actor queue by speed, timed events, background work landing at turn boundaries | design note 6 |

```sh
sqmake test       # the engine's tests (test/*_test.cpp) and the Lua tools'
```

The tests need squared: `$SQUARED` (its `squared/` folder), squared's
repository cloned beside this one (`../squared`), or `pkg install squared`.
They pack the cartridges in `test/data/` and run headless.

## The player

`player/` is the program that plays a universe and a campaign on the phone
(Sprint 4, [docs/specs/player-app.md](docs/specs/player-app.md)): a
workspace of squared's Android template that builds this engine from
`cartridge/tree`. `sqmake --debug install` there puts the debug build on the
phone; [player/README.md](player/README.md) says how to import the test
cartridges and play. `sqmake test` here drives the same app on the desktop
(`test/player_test.cpp`).

## Tilesets

Until sqgame has art of its own (Sprint 8), the debug player draws with
CDDA's UltimateCataclysm tiles. They are CC BY-SA 3.0, so they are never
committed here (docs/specs/tileset.md, section 1). Make them on the device:

```sh
lua5.4 tools/dev_tiles.lua            # from this repo's root; or, in player/,
                                      # sqmake dev-tiles
```

It fetches one pinned commit of CDDA-Tilesets (gfx/UltimateCataclysm only,
with git, about 115 MB) into `build/cdda-tilesets/` and writes `dev/tiles/ultica/` (git
ignores it) with only the sprites `dev/cdda-map.json` names. Give it a
CDDA-Tilesets checkout you already have to skip the fetch:
`lua5.4 tools/dev_tiles.lua ~/CDDA-Tilesets`. Without the art the debug
build draws glyphs; a release build refuses to carry it.

## License

MIT: see [LICENSE](LICENSE). Everything in this repository is MIT. The CDDA
dev art that `tools/dev_tiles.lua` fetches stays CC BY-SA 3.0, under its own
notice beside it, and is never committed, packaged or released.
