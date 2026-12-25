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
- Ambiguity pointed out: "pc's" is read as the in-game computers, though
  in his other notes "pc" means the player character. Waiting on his
  confirmation. "save what we can" is read as everything but the paused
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
