// package.sqgame: the engine of sqgame, a tile and
// turn-based story engine (docs/plans/sqgame.md).
//
// `import sqgame;` brings every part. Sprint 2 is the
// headless core: records and cartridges, coordinates, the
// tile map with z-levels, turns, and save and load.
// Sprint 3 adds entities at fine detail: attributes and
// skills, bodies, items, combat with no dice, the verbs,
// creatures' behaviours and agents' scored-offer minds,
// and vehicles as vessel grids with air and local space.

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
export import sqgame.inventory;
export import sqgame.combat;
export import sqgame.vessels;
export import sqgame.verbs;
export import sqgame.equipment;
export import sqgame.minds;
export import sqgame.play;
export import sqgame.sight;
export import sqgame.memory;
export import sqgame.view;
export import sqgame.session;
export import sqgame.tileset;
export import sqgame.input;
export import sqgame.actions;
export import sqgame.commands;
