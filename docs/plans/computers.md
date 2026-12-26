# Plan: computers, power and signals

Status: all ten questions answered 2026-12-25 (C1 to C10, with C3b and C3c); started 2026-12-25. Design session only; no
engine code until he accepts it. Notes: [../research/computers-notes.md](../research/computers-notes.md).
Research: [../research/computers.md](../research/computers.md).

## 1. Jesse's vision

> Lets add a note and design session to sqgame. I want tonadd computers
> like fallout4, where they can actually control things in the game. I
> guess spaceengineers is another example. (2026-12-25, 9:11 AM)

> i was thinking we emulate a tiny actual computer with fake os systems,
> command line interfaces, gui, etc. and allow actual programming. [...]
> and if we are doing this we need to clarify the electrical systems a
> little. (9:13 AM)

> A sandboxed lua. We can always add the "real" deal later. (9:14 AM)

Read together: computers are things in the world, built, found and
broken like any other object. They run a made-up operating system with a
command line and screens, the player can program them in a sandboxed
Lua, and what they run really drives doors, lights, turrets, machines and
ships. Power and signals are made clear first, because a computer is
only as useful as what it is wired to.

Ambiguities pointed out (his standing rule):

1. "emulate a tiny actual computer" and "a sandboxed lua" pull two ways:
   emulating means a machine with its own instructions; Lua runs on the
   engine's interpreter. Settled by his 9:14 answer: Lua now, the
   emulated machine later (decision C1).
2. "gui" does not say who draws the screens: the engine, or programs
   inside the machine. Question C5.
3. "clarify the electrical systems a little": "a little" does not say how
   deep the power model goes (powered or not, or watts and storage, or
   wire limits too). Question C8.
4. "like fallout4" and "allow actual programming" are two different
   things: Fallout 4's terminals are menus with no programming. Not a
   contradiction; the plan has both, as layers (section 3).

## 2. What sqgame already has that this builds on

- **The trigger layer** (notes 3 and 12): one machinery for traps and map
  links, fixed causes and effects in JSON, several triggers per cell,
  later Lua hooks "where those later lua hook go". Computers are those
  Lua hooks' natural home.
- **Crafting** (note 11, crafting tree): materials, parts, components,
  frame; tool qualities; computers are already one of the first game's
  design families ("weapons, armor, clothing, computers, ..."). The
  design skill (note 30) gives a computer family its relations ("double
  the clock, double the draw").
- **"Blueprints as items"** (note 30): the same idea gives programs as
  items, on a data chip or disk, found, bought, stolen or copied.
- **Skills** (note 29, skills spec): CDDA's computers and electronics
  skills are in the mined list; resolution is "No dice", functions and
  tests, ties by a tiny swing.
- **The Energy pool** for implants (note 29): a body's pool, not the
  electrical grid, and not ER (energy resistance). Nothing in sqgame's
  docs defines electrical power yet: no generators, wires, batteries or
  draw. This plan adds it.
- **Vehicles and vessels** (vehicles spec): a vessel is a grid of parts,
  so each ship already has the shape a power grid needs.
- **Threads**: "the pc and its reality bubble should NEVER wait on a
  background system". Machines must run inside a hard budget.
- **Integers everywhere**; one turn is one second, so a watt is a joule
  per turn and power stays integer.
- **Lua**: squared embeds Lua 5.4 and gives sqedit recipes and sqmake
  build files a capability sandbox (main channel notes, Dec 21; not
  re-read for this plan). DDA's lesson (research/sqgame.md): "bind
  little".

## 3. The layers

Each layer works alone, and each one below a computer is useful without
one. An author can stop at any layer.

1. **Authored terminals** (Fallout 4 and CDDA's floor): a terminal
   placed on a map with pages of logs and control entries. Entries apply
   the trigger layer's fixed effects or set a device's value. A security
   level and a list of failure effects, as CDDA has. Data only; the
   universe's stock OS runs it.
2. **Signals**: every device has named integer values (On, Open, Locked,
   Setting, Charge, Temperature, Occupied, Target mode, ...), from one
   fixed engine list, each readable or writable. Devices joined by cable
   form a network. The trigger layer gains one cause (a value changes or
   crosses a threshold) and one effect (set a value), so authored maps
   use signals with no code. Sensors and timers are devices.
3. **Power**: producers, consumers and storage on grids (section 5).
4. **Programmable computers**: a computer part runs the stock OS and the
   player's Lua programs, reads and writes the values of devices on its
   network, draws to its screens, and stores files on a disk item
   (section 4).
5. **Later**: the emulated machine with its own instruction set (0x10c's
   DCPU-16 is the model), logic parts with no code (Factorio's
   combinators), wireless, and wire overloads (extension options).

## 4. Computers (sandboxed Lua)

Proposal, ours unless marked:

- **One small Lua state per running machine**, with its own allocator
  capped by the machine's RAM part (for example 64 KB to 1 MB by grade),
  so RAM is a real resource, as Bitburner and OpenComputers make it.
- **A budget per turn**: a count hook stops a machine after its CPU's
  instructions per turn (set by the CPU part's grade and the design
  skill's relations). Machines never make the bubble wait (C3).
- **A tiny API, bound once** ("bind little"): `get(device, value)`,
  `set(device, value, n)`, `find(kind)` and batch reads by kind (IC10's
  idea), events (a value changed, a key, a timer, a message, a turn),
  screen and keyboard, files on the disk, messages between machines on a
  network. No `os`, `io`, `require`, `load` of bytecode, `debug` or
  randomness. Every value that leaves the machine is an integer (C4).
- **Programs are content**: files on a data chip or disk item; the
  universe ships stock programs (the OS, an editor, a few tools), as
  Space Engineers players ask for vetted scripts.
- **The stock OS** is Lua shipped in the universe's cartridge: a command
  line, a file list, logs, run and edit, and the menu runner for
  authored terminals (layer 1). Its name is Jesse's to give.
- **Hacking** reaches the machine, not a separate puzzle (Uplink's
  lesson): a skill test against the machine's security gets you in, with
  CDDA's failure effects; once in, you read and change its programs and
  settings (C7).
- **Agents use computers** through the same verbs and stock programs;
  they never write Lua (ours; agents' minds are Sprint 9 and 10's).
- **Trojans are allowed in play** (Hackmud, 0x10c): a program can trick
  the player, but nothing leaves the sandbox.

## 5. Power

Proposal, ours unless marked:

- **Units**: power in watts, energy in joules, both integers. One turn is
  one second, so a 10 W light uses 10 J a turn.
- **Producers** (generators that burn fuel items, solar panels by light,
  reactors), **consumers** (a draw when on and a smaller one idle) and
  **storage** (batteries: joules held, maximum in and out per turn).
- **A grid** is every device joined by power cable, or by a vessel's own
  parts; data cables make networks the same way (C9: separate cables).
  Grids are found again only when a cable or part is built or broken,
  not every turn. Docking joins two vessels' grids.
- **Each turn, per grid**: supply against demand; batteries cover a
  shortfall and take a surplus; if still short, devices shut off from
  the lowest priority up (a priority the player or a computer sets).
  ONI's and SS13's model, kept integer.
- **What losing power does**: lights go dark, doors stay as they are
  (manual opening takes time), turrets stop, computers halt (running
  programs end; files stay).
- **Outside the bubble**: a grid is reduced to its totals; fuel and
  charge catch up by net watts times the time away.
- **The Energy pool** (implants) counts joules too, so a charger moves an
  exact number of joules from a grid into a body (ours; his pool, so
  question C8 asks).

## 6. End goal

Needed (the first game):

- Authored terminals with pages, control entries, security and failures.
- Device values, networks, sensors and timers; the trigger layer's new
  cause and effect.
- Power grids with producers, consumers, batteries and priority shedding,
  on maps and on vessels.
- Computers with sandboxed Lua, the budget per turn, the API, screens,
  keyboard, disks, the stock OS and its tools.
- A computer design family (CPU, RAM, disk, screen, ports) with draw and
  heat relations; hacking and programming through skills.
- Tests: a grid's joules balance every turn; a machine over budget stops
  at the exact count; no machine can reach anything outside its API; a
  save and load keeps files, memory and device values.

Extension options:

- The emulated machine ("the real deal") with its own instruction set,
  beside Lua, sharing devices and screens.
- Logic parts with no code (compare, latch, counter), Factorio style.
- Wire ratings and overloads (ONI), transformers.
- Wireless: radios, antennas, ship to ship and ship to station networks.
- Add-ons, only if they ever seem necessary (Jesse, C5): pixel screens
  and a windowed GUI inside the OS; an editor and screens built as
  programs inside the machine.
- Remote control of robots and drones (Duskers), and turrets with friend
  lists the player edits.
- Program sharing between players as share packs ("Only new art" style
  rules).
- Agents who program, as a design skill specialization.

## 7. Questions for Jesse (one at a time)

- **C1, settled 9:14 AM**: "actual programming" is a sandboxed Lua, the
  emulated CPU later. His words: "A sandboxed lua. We can always add the
  "real" deal later."
- **C2, settled 9:29 AM**: long jobs. Each program runs as a coroutine;
  when it uses up its budget it pauses and carries on from the same line
  next turn; handlers ("on turn", "on signal", "on key") are short jobs.
  A save keeps what Lua lets us keep: the machine's memory table, its
  files, and the progress a program writes with `checkpoint()`. After a
  load a job starts again from the top and reads its checkpoint, so a long
  job (a port scanner, a turret defence program) picks up where it last
  checkpointed, not from nothing. The app's shutdown sequence saves like
  any save; a hard kill loses what was not saved. His words: "I like 2
  becuase long activities are a thing in this game. Even though a turn is
  1 sec a pc or agent can spend min or hours doing a task. If the player
  shuts the game down mid run and they lose work thats their problem. The
  app has a shutdown sequence for a reason. As to a save while a program
  is running, such as a port scanner or turret defense program, we save
  what we can, so progress on a necessarily long op isnt lost, and doesnt
  have to start over. However, i dobt think it unreasonable to require
  pc's to deal with their own state." "pc" means the player character
  (Jesse, 2026-12-26: "by pc i always mean player character"), so the
  last sentence reads: the player character, that is the player writing
  their programs, is responsible for those programs' own state. The
  engine saves what it can (memory, files, checkpoints); a program that
  doesn't checkpoint its progress loses it on a load, and that is the
  player's to handle, not the engine's. "a pc or agent can spend min or
  hours doing a task" is the player character or an agent running a long
  activity. "save what we can" read as memory, files and checkpoints,
  not the paused line itself, which Lua cannot save without option 3.
- **C3, settled 9:34 AM**: machines outside the bubble are scaled like
  the rest of the simulation (note 28). A lone computer sleeps and catches
  up when the bubble returns (timers fire once, its grid settles, a long
  job resumes from its checkpoint). A network is scaled: it stays
  reachable, so a player character with remote access (a satellite link,
  for example) can reach the network and request data from its nodes and
  terminals. Inside the bubble each machine gets its CPU's instructions
  per turn, and all machines share a fixed slice of the turn; when it runs
  out machines slow down, never the bubble. Remote requests are answered
  asynchronously, a turn or more later, so the bubble never waits on a
  scaled network (ours). His words: "outside the bubble they get scaled
  like the rest of the sim. If its a lone compter it gets caught up when
  the reality bubble return. if its a network it gets scaled. So that if
  the pc has remote access to the network, say through a sat link. they
  can still access the network and request data, etc from nodes,
  terminals on the network."
- **C3b, settled 9:44 AM**: a scaled network answers from its saved
  state (files, logs, last device values plus catch-up rules) and its
  stock services; player programs on it wait until it is back in detail.
  Added by Jesse: an act taken through a scaled network that affects the
  rest of the simulation becomes catch-up or drama material. A missile
  launched from a site outside the bubble at a target in the bubble
  really fires: it appears in the bubble, and the site has one fewer.
  Most remote acts need little detail (buying a book off the Net, a map,
  blueprints, formulas, gear); some are serious enough to earn more
  simulation time off screen (a nuclear mining charge in a crowded city,
  firing an orbital defence platform at a monster on the surface,
  stealing classified research), and must draw an equally dramatic
  response across scales. His words: "as 1 but actions taken that effect
  the rest of the sim get added to the catchup or drama material. So
  launching a missile at an enemy in the local bubble actually fires the
  missile. It appear in the reality bubble and now there is one less
  missile at the point outside the bubble. Some event like the missile
  launch are dramatic and serious enough to warrant more sim time, but
  its off screen so it can go into some background work. [...] These
  things should be possible but should also be able to cross scales."
  Proposed rule in section 9.
- **C3c, settled 9:45 AM**: the cross-scale rule is its own design note,
  [32](../design/32-cross-scale-acts.md). His words: "Its own note 32".
  Still waiting on him: whether "drama material" means dramas only for
  the elites an act touches (our reading) or dramas for everyone.
- **C4, settled 9:47 AM**: whole numbers at the edges. A program may use
  decimals in its own math; anything it sends to a device or keeps in
  saved memory is rounded to a whole number with 4/5 rounding (half up:
  2.5 becomes 3). His words: "Whole numbers at the edges. use 4/5
  rounding." Point raised: the data format spec (section 8) gives the
  engine one rounding rule, floor, for integer division, because
  coordinates need -1 / 16 to be -1. So the game now has two rules: floor
  for integer division, 4/5 for turning a program's decimal into a whole
  number. Negative halves, settled 9:49 AM: away from zero, so -2.5
  becomes -3 and 2.5 becomes 3 (his words: "Away from zero").
- **C5, settled 9:50 AM**: engine text screens. Programs write to a grid
  of text cells and the engine draws them; the code editor is squared's
  own text area, readable and selectable on the phone. Screens and an
  editor built inside the machine, and pixel screens with windows, are
  add-ons only if they ever seem necessary. His words: "Lets do engines
  now. The other options will be addons if they ever seem necessary."
- **C6, settled 9:52 AM**: using a computer is an activity that costs
  turns. Each command run and each file saved costs turns, sized by the
  work and charged when it goes through, not per keystroke; it can be
  cancelled like CDDA's activities, and the world goes on meanwhile. His
  words: "Activity costs turns".
- **C7, settled 9:58 AM**: skill gates, the code is the player's. The
  character's skill decides breaking in, reading others' code and the
  largest machine they can use; the player's programs run as written.
  Added by Jesse: authored machines hold real weaknesses a knowledgeable
  player can use (unsecured resources, "real" exploits, privilege
  escalation). A player who knows the trick but whose character lacks the
  skill can still try, against manufactured friction: failure, getting
  caught, alarms. Doing the activity trains the skill. His words: "Skill
  gates my code, but we will make it so a knowledgeable player gets an
  edge by adding things in the code a skilled player can take advantage
  of. like unsecured resources, "real" exploits, escalated privilege
  attacks, etc. We can add some manufactured friction so that a skilled
  player without the necessary skills may be able to pull off these hacks
  they suffer artificial failure and get caught, etc. if their agent isnt
  appropriately skilled. Since doing an activity increases ones skill i
  dont expect that to anger too many skilled players."
  Points raised: "Skill gates my code" is read as the option's label
  ("Skill gates, code is yours"), not as skill limiting what his own
  programs can do. "artificial failure" is read under his resolution
  rule ("No dice", "as little chance as we can get away with"): the
  friction is a skill test against the machine's security, with the
  outcome band set by the gap and circumstances such as an active
  administrator or logging, not a random roll (ours). Both readings were
  put to him at 9:58 AM and are unconfirmed.
- **C8, settled 10:09 AM**: watts and joules with batteries and priority
  shedding (section 5); wire ratings and overloads stay an extension. His
  words: "Watts and batteries". The Energy pool for implants counting
  joules is still ours, not asked separately.
- **C9, settled 10:14 AM**: separate power and data cables, laid as tile
  features on a tile's floor, wall or roof section, a little like
  Minecraft. His words: "I was thinking separate. its just tile features
  added to the floor, wall, or roof section of a tile. Which just means
  the file. seems an easy flag. A little like minecraft." Points raised:
  "Which just means the file" is read as "the tile". The map model's
  cell (map-model.md, section 5) has no floor, wall or roof sections: it
  is 8 bytes of terrain, furniture, 16 flag bits, state and light. So
  sections are new. Proposal (ours): a sparse cable layer beside the
  cells, like fields and triggers, holding for each cell with cable a
  small mask (power and data, each on floor, wall or ceiling: 6 bits) and
  the network ids, so the 8-byte cell and its flags stay as they are and
  cells with no cable cost nothing. Flag bits in the cell are the other
  way; they would take 6 of the 16 flag bits on every cell.
- **C10, settled 2026-12-25, 5:21 PM**: two sprints right after the
  inventory sprint: power and signals, then computers. His words: "After
  the inventory sprint".

## 8. Where it falls in the sprints

Order now: Sprint 5 (in progress), the inventory, equipment and sheets
sprint, the proposed martial practice sprint, then 9, 10, 11, then 6, 7
and 8.

Decided (Jesse, C10, "After the inventory sprint"): two sprints.

- **Power and signals** right after the inventory sprint: engine work
  that the colony's station needs for doors, lights and turrets, and it
  fits his focus on "getting the engine stable". Layers 1 to 3.
- **Computers** right after it: layer 4. Lua is already in squared, so it
  needs nothing from Sprints 9 to 11.

Each sprint gets its specs (device values and networks, power grids,
the machine sandbox and API, the stock OS) before code, as the other
sprints do.

## 9. Acts that cross scales

Moved to its own design note, [32](../design/32-cross-scale-acts.md)
(Jesse, C3c). A remote command through a scaled network is one source
of the acts it carries.
