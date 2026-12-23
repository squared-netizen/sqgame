// package.sqgame: the engine of sqgame, a tile and
// turn-based story engine (docs/plans/sqgame.md).
//
// `import sqgame;` brings every part. Sprint 2 is the
// headless core: records and cartridges, coordinates, the
// tile map with z-levels, turns, and save and load.

export module sqgame;

export import sqgame.units;
export import sqgame.ids;
export import sqgame.places;
export import sqgame.schema;
export import sqgame.kinds;
export import sqgame.records;
export import sqgame.cartridge;
export import sqgame.coords;
export import sqgame.map;
export import sqgame.turns;
export import sqgame.payload;
export import sqgame.chunks;
export import sqgame.save;
export import sqgame.chance;
export import sqgame.rules;
export import sqgame.lists;
export import sqgame.catalog;
export import sqgame.entities;
export import sqgame.game;
export import sqgame.combat;
export import sqgame.vessels;
export import sqgame.verbs;
