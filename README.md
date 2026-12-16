# package.sqgame

The game engine from Cataclysm: DDA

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

## Tilesets

The UltiCa tilesets (UltimateCataclysm, Ultica_iso and Chibi_Ultica) are in
`cartridge/tree/sq_app/assets/sqgame/tilesets/`, so a game made with this
package has them in its `sq_app/assets/`. `tools/compose.lua` builds a
tileset's sheets from its sources, in Lua alone (it is CDDA's compose.py,
rewritten), and `tools/tilesets.lua` refreshes all three: see the README
beside them.

## License

CC BY-SA 3.0, as Cataclysm: Dark Days Ahead's code is: see [LICENSE](LICENSE).
A game built on this package is shared under the same license.
