# Plan: computers, power and signals

Status: draft for Jesse, started 2026-12-25. Design session only; no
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
- **A grid** is every device joined by cable, or by a vessel's own parts.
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
- Pixel screens and a windowed GUI inside the OS.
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
  pc's to deal with their own state." Read as: "pc's" are the in-game
  computers (their programs keep their own state through checkpoints);
  waiting on his confirmation, since elsewhere "pc" means the player
  character. "save what we can" read as memory, files and checkpoints,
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
- **C3c. Where the cross-scale rule lives.** The rule in section 9 is not
  only about computers: a nuclear charge set by hand crosses scales with
  no computer involved. Options: (a) its own design note, 32, beside notes
  28 and 31, which this plan points to (pick); (b) inside this plan,
  limited to acts through computers; (c) as amendments to notes 28 and
  31.
- **C4. Numbers inside programs.** Lua 5.4 has integers and floats.
  Options: (a) integers at the edges: anything sent to a device, screen
  or file is an integer, floats stay inside a program (pick); (b)
  integers only: floats removed from the sandbox.
- **C5. Who draws the screens and the editor.** Options: (a) the engine
  shows a screen of text cells the program writes, and the code editor
  is a squared text area for readability on a phone (pick); (b)
  everything, editor included, is a program inside the machine; (c)
  pixel screens with a GUI from the start.
- **C6. Game time at a computer.** Options: (a) using a computer is an
  activity: each command or save costs turns, cancellable like CDDA's
  (pick); (b) reading and typing are free, only running and acting cost
  time; (c) the world pauses while you use it.
- **C7. Player skill against character skill.** Options: (a) the
  character's skill gates breaking in, reading others' code and the
  largest machine they can use; what the player writes is the player's
  (pick); (b) skill only: programming is abstracted to tests; (c) player
  only: no skill checks on code.
- **C8. How deep power goes, for "a little".** Options: (a) powered or
  not, as Fallout 4; (b) watts and joules with batteries and priority
  shedding (pick); (c) (b) plus wire ratings and overloads. Also: the
  Energy pool counts joules (ours, his pool).
- **C9. Cables.** Options: (a) one cable carries power and data, as
  Stationeers (pick, less on screen); (b) separate power and data cables,
  as ONI.
- **C10. Where it falls in the sprints.** Recommendation below.

## 8. Where it falls in the sprints

Order now: Sprint 5 (in progress), the inventory, equipment and sheets
sprint, the proposed martial practice sprint, then 9, 10, 11, then 6, 7
and 8.

Recommendation (ours): two sprints.

- **Power and signals** right after the inventory sprint: engine work
  that the colony's station needs for doors, lights and turrets, and it
  fits his focus on "getting the engine stable". Layers 1 to 3.
- **Computers** right after it: layer 4. Lua is already in squared, so it
  needs nothing from Sprints 9 to 11.

Each sprint gets its specs (device values and networks, power grids,
the machine sandbox and API, the stock OS) before code, as the other
sprints do.

## 9. Acts that cross scales (proposal, from C3b)

Ours, built on Jesse's C3b answer and notes 6, 22, 28 and 31.

- **Two directions.** Down: something at a scaled level lands in the
  bubble (the missile). It is reduced into the bubble at the boundary
  when it arrives, as an ordinary entity, and the level record it left
  is debited at the same handover. Up: something done in or from the
  bubble lands at a scaled level (the nuke, the stolen research, a
  purchase over the Net). It writes a delta to that level's record and
  a history event (22).
- **A weight on every such act.** Each act carries an integer weight from
  its kind and size (a book bought: trivial; a death: small; a city
  struck: severe). Trivial and small acts are only deltas to level
  records, applied at the turn boundary. Above a threshold the act also
  starts or feeds a response, worked in background time on the Social or
  Aggregate thread, and it lands only through the handover. The bubble
  never waits for it.
- **Who responds.** Dramas are among elites only (note 31), so a severe
  act splits in two. The elites it touches (the Commander of Colonial
  Security, the owner of the stolen research) react through dramas,
  started or fed by the event. Everyone else (a city's people, a
  faction's mood, prices) reacts through the scaled level's catch-up
  rules and counts. This is a point to check with Jesse: "drama material"
  in his words could mean dramas for everyone, which note 31's elite rule
  does not allow.
- **Surfacing.** Responses reach the player as note 31 surfaces dramas:
  news, rumours, arrivals, changed places, a bounty.
- **Computers' part.** A remote command through a scaled network is one
  source of such acts. The network's stock services check what the
  machine could do (a launcher with missiles, a platform with power),
  then hand the act to this rule.
