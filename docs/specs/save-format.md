# Save format

Version 1. Status: accepted 2026-12-23 (Jesse, "Accept save format"), with
his note on threads in section 5, and the parts marked ours. Design note
15.

What a save holds, how its files are laid out and written, and how it
stays readable across engine and universe versions. Chunks inside it are
in [stored-chunks.md](stored-chunks.md).

## 1. What a save is

- The state as play left it, not a log of inputs, since replay is not a
  goal (Jesse, 2026-12-20; note 15).
- One packed squared cartridge of kind `save` ([cartridges.md](cartridges.md)),
  `<slot>.sq` in the player's saves folder, read packaged like every
  cartridge (Jesse, 2026-12-22: "sqcart 3.0 cartridge are designed to be
  used packaged").
- **Written through sqdrive.** The game mounts its save read-write through
  squared's sqdrive (`sq.drive`, the Virtual Cartridge Drive). Writes go
  to sqdrive's journal, a temporary file in the app's own storage that
  survives a crash, and sqdrive packs them into the `.sq` at an
  opportunity (Jesse, 2026-12-22: "Saves get wrote to a temp file and
  packed at opportunity. [...] this game will be a good test of thensqdrive
  abstraction which is meant to handle this."). Packing is slow, and that
  is the cost of fast reads (Jesse, same message).
- It names the exact versions of the universe, campaign and add-ons it was
  made with (the plan; note 15).
- Written only at a turn boundary, never mid-turn (note 15).
- Disk use is capped at 20 GB to start, as a setting (Jesse, question 4);
  the game warns at 90% of the cap (ours).

## 2. Layout

Paths inside the save's tree (sqdrive opens each as a file):

```text
<slot>.sq
  SQ-INF/manifest.json       kind "save", exact versions, data_format
  tree/
    header.json              text: turn, player character, grids, engine version
    content/<kind>/*.json    the save's own records: designs, bible
                             characters, generated records (note 1)
    grids/<grid number>/
      grid.json              text: the grid's record id, placement, z range
      chunks/<rx>.<ry>.bin   stored chunks, one file per save region
    entities/<grid number>/<rx>.<ry>.bin
                             entities whose position is in that save region
    state/<system>.bin       one file per system with state of its own:
                             the clock and queues (6), level records (28),
                             history (22), memories (23), relationships
                             (24), dramas (31)
```

- A **save region** is 32 by 32 chunks, 512 by 512 tiles, all levels
  (ours, so an autosave rewrites a few small entries rather than a big one;
  measured in Sprint 2, as note 15 asks).
- `header.json` and `grid.json` stay text, so a save can be looked at
  without tools (ours). The game's own records in `content/` are JSON in
  the [data format](data-format.md), so the editor reads them like any
  cartridge's records.

## 3. Binary files

Every `.bin` entry starts with the same header, then its payload
(little-endian throughout; ours):

| Bytes | Field |
| --- | --- |
| 4 | magic `SQGS` |
| 2 | save format version (1) |
| 2 | entry kind (chunks, entities, state) |
| 4 | payload length |
| rest | the payload |

sqcart compresses each entry (zstd) and checks its digest on every read,
so a corrupt entry is caught without a digest of sqgame's own (note 15;
ours).

## 4. The payload

GridWorld's approach (note 15): **each component registers one serialise
function used in both directions**, with a name and a version.

- **String palette first.** Integer ids change between loads
  ([data-format.md](data-format.md)), so each payload starts with the list
  of full string ids it uses (`universe.colony:wall.concrete`), and the
  rest refers to them by their place in that list.
- **Then sections:** each is the component's name (from the palette), its
  version, its length in bytes, and its bytes. A reader skips a section by
  its length.
- **Unknown component:** an error, unless the component is registered as
  safe to skip (ours).
- **Older version:** the component's own migration runs, version by
  version.
- **Missing field in a newer reader:** takes its default, as in GridWorld
  (note 15).

**Text form.** The same registry writes and reads JSON instead of binary,
for debugging (note 15). A save converted to text and back is the same
save.

## 5. Writing and packing

- **At a turn boundary** the game writes the entries that changed and
  calls sqdrive's `sync()`, which flushes them to the journal. That is
  quick, and a crash after it loses nothing (sqdrive replays the journal
  at the next mount).
- **Packing at an opportunity:** sqdrive's `commit()` packs the journal
  into the `.sq`. The game commits when play is quiet (a menu, a pause,
  sleeping or fast-forward), when a budget of changes is reached, and on
  quit (ours).
- **On a background thread, between other work** (Jesse, 2026-12-23:
  "saves should be on a background thread inbetween other work like
  dramas."): writing and packing run as World I/O work (note 6), taking
  their turn on the background thread with dramas and the other
  background systems, never on the bubble's thread. The game mounts the
  save with sqdrive's `explicit_only` policy and calls `commit()` itself
  from that work, so sqdrive starts no thread of its own (ours).
- The header is written last in each sync; a save whose header names a
  turn some entry doesn't match is reported as incomplete (ours).
- Autosave runs at a turn boundary on a setting (note 15), as the same
  background work.
- If packing proves too slow on the phone, packs are optimised then
  (Jesse: "we can optimize packs if needed"), measured in Sprint 2.

## 6. Loading and versions

- **Same versions:** loads.
- **Older save format:** each component migrates (section 4), or the save
  is refused with the reason (note 15).
- **A newer universe or campaign version than the save names:** the
  player is asked. If every string id in the save still resolves, it
  loads; otherwise it is refused with the list of what's missing (ours).
- **Corrupt entry** (sqcart's digest or the length doesn't match):
  reported with the entry's name; the rest of the save isn't loaded (note
  15).

## 7. Tests

- Save then load gives the same state for every registered part: equality,
  not replay (note 15).
- A truncated or altered entry is detected by sqcart's digest.
- An older version migrates, or is refused with a reason (note 15).
- The text form converts to binary and back unchanged.
- Killing the game after a sync but before a commit loses nothing: the
  next mount replays the journal.
- Killing the game during a commit leaves a save that loads as the old or
  the new one.
- Save time and size measured on the phone (note 15).
