# Save format

Version 1. Status: draft, waiting for Jesse. Design note 15.

What a save holds, how its files are laid out and written, and how it
stays readable across engine and universe versions. Chunks inside it are
in [stored-chunks.md](stored-chunks.md).

## 1. What a save is

- The state as play left it, not a log of inputs, since replay is not a
  goal (Jesse, 2026-12-20; note 15).
- A squared cartridge of kind `save` ([cartridges.md](cartridges.md)),
  exploded in the player's saves folder while in use, packed to travel or
  back up (ours).
- It names the exact versions of the universe, campaign and add-ons it was
  made with (the plan; note 15).
- Written only at a turn boundary, never mid-turn (note 15).
- Disk use is capped at 20 GB to start, as a setting (Jesse, question 4);
  the game warns at 90% of the cap (ours).

## 2. Layout

```text
<save>/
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
  (ours, to keep files few but small; measured in Sprint 2, as note 15
  asks).
- `header.json` and `grid.json` stay text, so a save can be looked at
  without tools (ours). The game's own records in `content/` are JSON in
  the [data format](data-format.md), so the editor reads them like any
  cartridge's records.

## 3. Binary files

Every `.bin` file starts with the same header, then its payload
(little-endian throughout; ours):

| Bytes | Field |
| --- | --- |
| 4 | magic `SQGS` |
| 2 | save format version (1) |
| 2 | file kind (chunks, entities, state) |
| 4 | payload length before compression |
| 32 | SHA-256 of the uncompressed payload, to detect a corrupt file (note 15) |
| rest | the payload, compressed with zstd |

squared's cartridge library already carries SHA-256 and zstd, so nothing
new is added (ours).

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

## 5. Writing safely

- Each file is written to a new name, flushed, then renamed over the old
  one, so a crash leaves either the old file or the new one, never half
  of each (ours).
- The header is written last; a save whose header names a turn some file
  doesn't match is reported as incomplete (ours).
- Autosave runs at a turn boundary on a setting (note 15), on the World
  I/O thread so the bubble never waits (note 6).

## 6. Loading and versions

- **Same versions:** loads.
- **Older save format:** each component migrates (section 4), or the save
  is refused with the reason (note 15).
- **A newer universe or campaign version than the save names:** the
  player is asked. If every string id in the save still resolves, it
  loads; otherwise it is refused with the list of what's missing (ours).
- **Corrupt file** (wrong digest or length): reported with the file's
  name; the rest of the save isn't loaded (note 15).

## 7. Tests

- Save then load gives the same state for every registered part: equality,
  not replay (note 15).
- A truncated or altered file is detected by its digest.
- An older version migrates, or is refused with a reason (note 15).
- The text form converts to binary and back unchanged.
- Killing the game while it saves leaves a save that loads as the old or
  the new one.
- Save time and size measured on the phone (note 15).
