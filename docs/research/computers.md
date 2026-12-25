# Research: in-game computers, power and signals

Research for [../plans/computers.md](../plans/computers.md), written
2026-12-25 for Jesse's notes in [computers-notes.md](computers-notes.md).
Each section says how the game does it, what players and developers say,
and what sqgame takes. Where a fact comes from general knowledge and not
from a page read for this note, it says so.

## 1. Computers that control the world

### Fallout 4 terminals

- A terminal is a menu: read entries (logs, notes, emails), and a few
  control entries that act on things wired to it: turrets (on, off, or
  turned against everyone), doors and safes (unlock), lights, security
  robots and Protectrons (activate, set to defend). From general
  knowledge; the wiki page was refused to our fetch.
- Holotapes are items you load into a terminal or the Pip-Boy: logs,
  passwords, and small games. From general knowledge.
- Hacking is a word-guessing game (Mastermind-like, with "likeness"
  scores) gated by the Hacker perk: rank 1 advanced terminals, rank 2
  expert, rank 3 master, rank 4 never locked out (Fallout wiki's Hacker
  page, read). Four wrong guesses lock the terminal for a short while.
- Players love the look and sound: green text, clacking keys, the story
  in the logs (GamesRadar, "Why I love hacking terminals"). The common
  criticism of hacking mini-games in general is that the puzzle has
  nothing to do with hacking (GamesBeat, "The Art of Hacking": BioShock's
  pipes, Mass Effect's memory game; Uplink is its example of hacking that
  feels real).
- Settlements (Contraptions DLC) added switches, pressure plates, laser
  trip sensors and logic gates, wired with power conduits. From general
  knowledge.

What sqgame takes: authored terminals with logs and control entries are
the floor every universe needs, and they should be cheap to place on a
map. Hacking should be about the machine, not an unrelated puzzle.

### CDDA computers

- A computer is map data: a name, a list of options, a security level,
  and a list of failures (CDDA's contributor guide, read). Options are
  fixed actions: open or unlock metal doors in a radius, release glass
  cells, reveal maps, sound a toll, kill contained monsters, complete a
  mission. Each option can have its own security.
- A failed hack picks one failure at random, with no weighting: shut
  down, alarm (noise and a wanted event), spawn manhacks or secubots,
  electric damage, pump leaks, destroy data.
- Players on CDDA's forum ("Useful computers") say computers feel like
  decoration, and ask for automation (timed lights, sensors, locks,
  alarms, fire suppression), data and story from discs, and networks
  like Fallout 4's base building. A developer (kevin.granade) answers
  that communication and automation are realistic and simulation is not,
  and that powered furniture has to exist first.

What sqgame takes: CDDA's option list is exactly the trigger layer's
fixed effects (note 3, note 12). The players' complaint is the reason to
let computers drive the world, and the developer's reply is the reason
to build power before computers.

### Space Engineers programmable block

- A block that runs a C# script, written in an in-game editor or loaded
  from disk or the Workshop (Space Engineers wiki, read). The script
  finds blocks on its grid by name or group and calls their actions
  (doors, lights, thrusters, turrets, screens). A sensor, timer or button
  runs it with a text argument.
- Limits: 100,000 characters of source and 50,000 "code junctions"
  (calls, branches, loops) per run; a run that goes over is aborted
  (MDK-SE wiki "The Anatomy of a Script", read). A whitelist of .NET
  types. A script cannot wait inside a run: it reacts to a trigger or
  polls on a timer. Variables are not saved; one string, `Storage`, is
  saved with the block.
- Players and admins: "just 4-5 Inventory Manager scripts can lead to
  huge server lags"; many servers switch scripts off. Proposals: cap
  powered blocks per player, cap run time, schedule runs, a lightweight
  block with "a simpler, tick-limited language", and vetted stock
  scripts (Keen support forum, "Making scripts/Programs more server
  friendly", read). For Space Engineers 2, players ask to drop the size
  cap and add multi-file projects and a datapad item that stores code
  (Keen support forum, read).

What sqgame takes: per-run budgets, stock scripts that come with the
universe, code stored on an item, and the lesson that unbudgeted scripts
are the first thing to hurt performance.

### Stationeers IC10

- A chip in a housing, programmed in a MIPS-like assembly: 16 registers,
  a 512-value stack, six device pins set with a screwdriver, 128 lines of
  90 characters (Stationeers wiki, read). A script pauses one tick
  (half a second) after 128 lines or at `yield`.
- Devices expose named values (logic types) the chip reads with `l` and
  writes with `s`; batch reads and writes act on every device of one kind
  on the network, with average, sum, minimum, maximum or count. Each
  cable network has eight shared channels.
- Code is written on an in-game computer or laptop, saved to a library,
  or loaded from the Workshop.

What sqgame takes: devices as named integer values on a network is the
cleanest model of "signals" we found, and it is what both a computer and
the trigger layer can share.

### Stormworks microcontrollers

- Lua scripts inside a microcontroller part, with `onTick` (about 60 a
  second) and `onDraw` per monitor (Stormworks wiki, read). Over 16 ms
  slows the game; over 100 ms the tick's work is thrown away.
- Vehicles far away despawn and their scripts reset; only Memory
  components keep data.
- Scripts run on server and clients, so `math.random` can desync screens.

What sqgame takes: the closest existing match to Jesse's pick. Event
handlers, not long-running loops; a separate saved memory; no
randomness inside a machine.

### ComputerCraft (CC: Tweaked) and OpenComputers

- Minecraft mods with Lua computers, monitors, disk drives, printers,
  modems and robots ("turtles"). Programs react to events (keys, timers,
  redstone, network messages) (tweaked.cc, read). A program that runs too
  long without yielding is stopped (the "too long without yielding"
  error is well known; general knowledge).
- OpenComputers builds a computer from parts (CPU, RAM, disk) in tiers,
  uses power by load, ships OpenOS with a command line, and keeps running
  programs across unloads and restarts (9minecraft wiki summary, read).

What sqgame takes: these are the proof that a Lua computer with a made-up
OS, a command line and peripherals is fun and lasts: both have run for
more than a decade with large communities. OpenComputers shows parts in
tiers, which is sqgame's crafting tree.

### 0x10c and the DCPU-16

- Notch's cancelled space game, where every ship had an emulated 16-bit
  CPU: 8 registers, 65,536 words of RAM, 1 to 3 cycles per instruction,
  hardware by interrupt (DCPU-16 1.7 spec, read). Notch on viruses: "I
  won't stop viruses, the players will have to do that themselves" (PC
  Gamer, read).
- Shelved in 2013 because the planning "sucked out any fun from the
  project" (Wikipedia, read).

What sqgame takes: the "real" deal Jesse wants later. A machine with its
own instruction set is exactly saveable (its RAM is its state) and has an
exact cycle count, which is why it is a good second step after Lua.

### Hacking and OS games: Uplink, Hacknet, Hackmud, Bitburner, Duskers

- Uplink and Hacknet: made-up command lines and servers; Uplink is the
  usual example of hacking that feels real (GamesBeat; PC Gamer's list of
  games with simulated operating systems, read).
- Hackmud: an MMO where players write scripts that run against each
  other; praised for atmosphere, criticised for its learning curve, and
  within a week bots were tricking players into running scripts that
  moved their money (GameSpew review, read).
- Bitburner: real JavaScript, a Linux-like terminal, RAM bought in game
  limits how much runs (Hackaday, read).
- Duskers: drones and ship systems driven by typed commands; the command
  line itself is the tension (Wired review, read).

What sqgame takes: a command line can be the game's tension, not just
its interface. Trojan programs are a feature in a single-player world
too, as long as nothing leaves the sandbox. RAM as a resource the
player buys or builds limits what runs.

### Shenzhen I/O and TIS-100

- Programming puzzles with tiny machines. Zach Barth: people "actually
  like work and find it to be very purposeful until we ruin it" (Game
  Developer, read). That limits make the puzzles is general knowledge,
  not a quote we found.

What sqgame takes: small budgets are a design tool, not only a
performance limit.

### Factorio's circuit network

- Red and green wires carry signals, each a list of item kinds with
  integer counts; arithmetic, decider and constant combinators compute on
  them; logic gates, memory cells and timers are built from feedback
  (Factorio Friday Facts #88, read).

What sqgame takes: integers on wires are enough for real automation with
no code, which is the right first rung below a computer.

## 2. Power

### Oxygen Not Included

- Generators give watts; consumers draw watts; batteries store joules,
  charge only from surplus and leak over time (ONI wiki, read).
- A circuit is every connected wire; wire length does not matter. Each
  wire kind has a wattage limit (standard 1 kW, heavy 20 kW, conductive
  heavy 50 kW); one weak wire limits the whole circuit, and overloading
  damages wires. Transformers step heavy circuits down.
- Switches split circuits. Automation wires are separate from power
  wires; a smart battery uses one to start a generator below a set
  charge.

### Space Station 13 style (SS3D design notes)

- Circuits group connected things; switches join circuits when on.
  Producers put watts on their circuit; consumers need a set wattage and
  flicker, then shut off when short; batteries absorb surplus up to an
  intake rate and supply just enough when the circuit goes negative
  (SS3D design doc, read).

### Stationeers, Space Engineers, Fallout 4

- Stationeers cables carry power and data together; heavy cables carry
  more; cables burn out when overloaded (general knowledge).
- Space Engineers grids share power across a ship; blocks draw by use;
  batteries and reactors (general knowledge).
- Fallout 4 settlements: a generator gives power units; wires and
  conduits carry it; a thing is either powered or not (general
  knowledge).

What sqgame takes: grids by connectivity, watts per device, joules in
storage, and what happens when short (shed by priority). Jesse's turn is
one second, so a watt is a joule per turn and every number stays an
integer. Wire limits and overloads are a later rung.

## 3. Sources

- https://fallout-archive.fandom.com/wiki/Hacker
- https://www.gamesradar.com/au/why-i-love-hacking-terminals-fallout-4
- https://gamesbeat.com/the-art-of-hacking-how-hacking-mini-games-miss-the-point/
- https://github.com/CleverRaven/Cataclysm-DDA/wiki/New-Contributor-Guide-Computers
- https://discourse.cataclysmdda.org/t/useful-computers/11338
- https://spaceengineerswiki.com/Programmable_Block
- https://github.com/malware-dev/MDK-SE/wiki/The-Anatomy-of-a-Script
- https://support.keenswh.com/spaceengineers/pc/topic/making-scriptsprograms-more-server-friendly
- https://support.keenswh.com/spaceengineers2/pc/topic/46316-enhance-programmable-block-remove-limits-add-project-support-datapad
- https://stationeers-wiki.com/Integrated_Circuit_(IC10)
- https://stationeers-wiki.com/MIPS
- https://stormworks.fandom.com/wiki/Wiki/Guides/Lua/Special_Advice_for_Lua
- https://tweaked.cc/
- https://wiki.9minecraft.net/java/mod/opencomputers/
- https://gist.github.com/metaphox/3888117
- https://pcgamer.com/0x10cs-spaceships-will-have-fully-functional-on-board-cpu-emulators-are-already-available
- https://en.wikipedia.org/wiki/0x10c
- https://pcgamer.com/15-games-with-their-own-simulated-operating-systems
- https://www.gamespew.com/2016/10/hackmud-review/
- https://hackaday.com/2022/06/26/want-a-break-from-hardware-hacking-try-bitburner
- https://wirednews.pages.dev/2016/05/duskers-review
- https://gamedeveloper.com/design/zachtronics-i-shenzhen-i-o-i-is-a-game-for-people-who-code-games
- https://factorio.com/blog/post/fff-88
- https://oxygennotincluded.gamepedia.com/Power_Circuits
- https://ss3d.gitbook.io/design/environment/electricity/power-grid
