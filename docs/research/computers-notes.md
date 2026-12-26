# Computers notes

Jesse's notes on in-game computers, word for word, then what we took from
them. Plan: [../plans/computers.md](../plans/computers.md) (written with
this design session).

## 2026-12-25, 9:11 AM

> There is a ton of system that need work. Lets add a note and design
> session to sqgame. I want tonadd computers like fallout4, where they can
> actually control things in the game. I guess spaceengineers is another
> example. what do you think?

## What we took

- Computers are things in the world that control other things in the
  game: doors, lights, turrets, machines, vehicles and ships, as Fallout
  4's terminals and Space Engineers' programmable blocks do.
- A design session comes first, under his research rule: his vision,
  then the games that do it, then an end goal and the questions, one at
  a time.
- "There is a ton of system that need work" is read as a general remark
  on sqgame's systems, not as a request about computers alone.

## 2026-12-25, 9:13 AM

> i was thinking we emulate a tiny actual computer with fake os systems,
> command line interfaces, gui, etc. and allow actual programming. what do
> you think? and if we are doing this we need to clarify the electrical
> systems a little.

## 2026-12-25, 9:14 AM (first design question)

Asked whether "actual programming" means an emulated tiny CPU, a
sandboxed Lua, or no code at all:

> A sandboxed lua. We can always add the "real" deal later.

## What we took (9:13 and 9:14 AM)

- Computers are real machines inside the game: an operating system that
  is made up for the game, command lines, graphical screens, and
  programs the player writes.
- The programming language is a sandboxed Lua (decision C1 in
  [../plans/computers.md](../plans/computers.md)). An emulated CPU with
  its own instruction set (the "real" deal) is an extension option for
  later.
- The electrical systems need to be made clear for computers to work:
  power (sources, wires, storage, draw, outages) and signals (how a
  computer reads sensors and drives doors, lights and turrets). Both are
  planned with computers.
- Ambiguities pointed out (his standing rule): "emulate a tiny actual
  computer" and "a sandboxed lua" pull two ways, since emulating means a
  machine with its own instructions and Lua runs on the engine's own
  interpreter. His 9:14 answer settles it for now: Lua first, the
  emulated machine later. "gui" does not yet say who draws the screens
  (the engine, or programs inside the machine), and "a little" does not
  say how deep the electrical model goes; both are questions in the
  plan.

## 2026-12-25, 9:29 AM (question C2: how programs run, what a save keeps)

> I like 2 becuase long activities are a thing in this game. Even though
> a turn is 1 sec a pc or agent can spend min or hours doing a task. If
> the player shuts the game down mid run and they lose work thats their
> problem. The app has a shutdown sequence for a reason. As to a save
> while a program is running, such as a port scanner or turret defense
> program, we save what we can, so progress on a necessarily long op isnt
> lost, and doesnt have to start over. However, i dobt think it
> unreasonable to require pc's to deal with their own state. What do you
> think, am i making sense.

## What we took (C2)

- Long jobs that pause at their budget and resume next turn (option 2).
- A save keeps memory, files and `checkpoint()` progress; a job restarts
  from the top after a load and resumes from its checkpoint.
- A hard kill loses unsaved work; the shutdown sequence saves.
- Ambiguity pointed out: "pc's" was first read as the in-game computers.
  Corrected 2026-12-26, his words: "by pc i always mean player
  character." So the player character (the player, through their code)
  deals with their programs' state; the engine saves memory, files and
  checkpoints and nothing more. "save what we can" is read as everything but the paused
  line, which Lua can't save.

## 2026-12-25, 9:34 AM (question C3: machines outside the bubble)

> outside the bubble they get scaled like the rest of the sim. If its a
> lone compter it gets caught up when the reality bubble return. if its a
> network it gets scaled. So that if the pc has remote access to the
> network, say through a sat link. they can still access the network and
> request data, etc from nodes, terminals on the network.

## What we took (C3)

- Lone computers sleep and catch up; networks are scaled and stay
  reachable by remote link.
- Remote requests are answered asynchronously, so the bubble never waits.
- Ambiguity pointed out: "scaled" for a network doesn't say whether its
  programs run. Note 28 forbids detail outside the bubble, and a running
  program is detail. Asked as C3b.

## 2026-12-25, 9:44 AM (question C3b: what runs on a scaled network)

> as 1 but actions taken that effect the rest of the sim get added to the
> catchup or drama material. So launching a missile at an enemy in the
> local bubble actually fires the missile. It appear in the reality bubble
> and now there is one less missile at the point outside the bubble.
>
> Some event like the missile launch are dramatic and serious enough to
> warrant more sim time, but its off screen so it can go into some
> background work. What do you think? for the most part i see only bying a
> book of the Net or a map, or blueprints or formulas, gear, etc. Thibgs
> that dont need a lot of detail. But what if the pc detonates a nuclear
> mining charge in a crowded city? that has to illicit a equally dramatic
> response. What if the pc hacks into the orbital defense platforms an
> fires on a monster on the surface? or steals Classified research data.
> These things should be possible but should also be able to cross scales.

## What we took (C3b)

- Option 1 (saved state and stock services), plus a rule for acts that
  cross scales: proposed in the plan's section 9, with a weight per act;
  light acts are level-record deltas, severe ones earn background
  simulation.
- Point raised: dramas are elite-only (note 31), so "drama material" for
  a city's response is read as elites through dramas and everyone else
  through the scaled level's catch-up.
- The rule reaches beyond computers (a nuclear charge needs none), so
  where it lives is asked as C3c.

## 2026-12-25, 9:45 AM (question C3c: where the cross-scale rule lives)

> Its own note 32

Filed as docs/design/32-cross-scale-acts.md, draft. The elites-only
reading of "drama material" is still waiting on him.

## 2026-12-25, 9:47 AM (question C4, and the drama reading)

> Powerful events can generate elites. We dont need every possible elite
> added and simulated at start. They can be generated from some in game
> events.
>
> Whole numbers at the edges. use 4/5 rounding.

## What we took (C4)

- Decimals inside a program; whole numbers at devices and saved memory,
  rounded half up.
- Point raised: the data format spec's one rounding rule is floor for
  integer division, so the game now has two rules. Negative halves asked;
  -2.5 to -3 until he answers.
- Note 32: serious and severe acts can make new elites.

## 2026-12-25, 9:49 AM (negative halves in 4/5 rounding)

> Away from zero

So -2.5 rounds to -3, and 2.5 to 3.

## 2026-12-25, 9:50 AM (question C5: who draws screens and the editor)

> Lets do engines now. The other options will be addons if they ever seem
> necessary .

Read as option 1, engine text screens, with squared's text area as the
code editor.

## 2026-12-25, 9:52 AM (question C6: game time at a computer)

> Activity costs turns

## 2026-12-25, 9:58 AM (question C7: player skill and character skill)

> Skill gates my code, but we will make it so a knowledgeable player gets
> an edge by adding things in the code a skilled player can take
> advantage of. like unsecured resources, "real" exploits, escalated
> privilege attacks, etc. We can add some manufactured friction so that a
> skilled player without the necessary skills may be able to pull off
> these hacks they suffer artificial failure and get caught, etc. if
> their agent isnt appropriately skilled. Since doing an activity
> increases ones skill i dont expect that to anger too many skilled
> players.

## What we took (C7)

- Option 1, plus real weaknesses in authored machines, and friction for a
  knowing player with an unskilled character.
- Points raised: "Skill gates my code" read as the option label;
  "artificial failure" read as a skill test with no dice, per his
  resolution rule.

## 2026-12-25, 10:09 AM (question C8: how deep power goes)

> Watts and batteries

Option 2: watts, joules, batteries and priority shedding.

## 2026-12-25, 10:14 AM (question C9: cables)

> I was thinking separate. its just tile features added to the floor,
> wall, or roof section of a tile. Which just means the file. seems an
> easy flag. A little like minecraft.

## What we took (C9)

- Separate power and data cables on a tile's floor, wall or roof.
- Points raised: "the file" read as "the tile". The cell has no sections
  yet; proposed a sparse cable layer instead of using 6 of the cell's 16
  flag bits.

## 2026-12-25, 5:21 PM (question C10: where it falls in the sprints)

> After the inventory sprint

Two sprints right after the inventory sprint: power and signals, then
computers.

## 2026-12-26, 8:59 AM (correction to C2)

> by pc i always mean player character.
