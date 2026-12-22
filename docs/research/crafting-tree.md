# The crafting tree: research (2026-12-22)

Jesse's ask, then what other games and real manufacturing do with each
layer, then a draft tree for sqgame and the questions it leaves. Feeds
design notes 11 (crafting) and 30 (design skill).

## His words

Asked which design families the first game should have (firearm and
armour plate, coil gun and armour plate, or all three):

```text
weapons, armor, clothing, computers, vehicles, drugs, medicine, etc.

We first need to workout the entire tree; material, parts, components, frames and formfactors. we can use other games as examples Fallout4 and CDDA hace mature crafting systems, and their may even be better examples that i am unaware of.
```

He names five layers: material, parts, components, frames and form
factors. Note 11 so far has four records (Material, Part, Component,
Frame) and no form factor, so whether "frames" and "formfactors" are one
layer or two is the first question below.

## What others do

**Fallout 4.** Junk breaks down into 31 base components that can't be
broken down further (acid, adhesive, aluminium, circuitry, cloth, copper,
gears, glass, plastic, screws, springs, steel, wood and so on); an alarm
clock gives aluminium 2, glass, nuclear material and a spring. Weapons
have named mod slots: a ballistic gun has receiver, barrel, grip or stock,
magazine, sights and muzzle; an energy gun has a capacitor in place of the
receiver and magazine; melee weapons have upgrade, blade and material
slots. Better mods are gated by perk ranks (Gun Nut, Science!,
Blacksmith), not by grinding. Installing a mod replaces the old one, which
goes to the inventory. Its developers say the perk gates mean "grinding is
a poor choice", that crafted things "are immediately useful", and that
using world clutter as ingredients is "outrageously efficient in terms of
development" and makes the world feel alive. Players commonly complain
about carry weight and hoarding junk for scarce components such as
adhesive (general knowledge, not checked against a forum today).

**CDDA.** An item lists its materials with portions (cotton 9 to plastic
1 is 90% cotton). Items are one record type with subtypes (tool, armour,
gun, gunmod, ammo, magazine, comestible, engine, wheel, bionic). A gun
declares mod locations with slot counts (`["grip", 1]`), and a gunmod
names its location and the guns it fits. Recipes ask for tool qualities
and component groups. Disassembly comes three ways: a reversible recipe
(gives back the ingredients a player-made item used), a separate uncraft
recipe, and salvaging, which cuts an item by its materials, weight and
size with a cutting tool. Players praise tool qualities and complain about
thousands of recipes (see note 11).

**Space Engineers.** Ore is refined into ingots, ingots are assembled into
about 25 components (steel plate is iron 21, motor is iron 20 and nickel
5, computer is iron 0.5 and silicon wafer 0.2), and blocks are welded from
components. Three clean layers, and a ship is just blocks on a grid.

**Dwarf Fortress.** An item is an item type plus a material: the same
throne in gold is worth more than in lead. Not every item takes every
material (beds only wood, stone weapons only obsidian). A few metals are
weapon grade. A dwarf who likes the material makes better work. Items
carry quality levels from the maker's skill.

**Kenshi.** Raw goods become stock (cotton to fabric on a loom, skins to
leather, iron plates, steel bars), and stock becomes gear at benches.
Benches need research, better grades need more research, and many items
also need a blueprint. The crafter's skill sets quality and speed. A
furnace melts weapons back to iron.

**Vintage Story.** Ingots are heated and shaped on an anvil voxel by
voxel into a chosen part, such as a tool head; the part is then combined
with other parts. Making a part is a physical act on one material.

**Real manufacturing.** A bill of materials is a tree: the end item at the
top, then assemblies, subassemblies, components and parts, then raw
materials. A modular BOM gives each subassembly its own BOM; a
configurable BOM builds an end item from options (cars, PCs, servers).
Process industries call the same thing a formula or recipe. Separately,
"form factor" in industry means a standard shape and size that parts fit
(an ATX motherboard, an 18650 cell, a tablet or capsule for a drug).

## Draft tree for sqgame

Our draft, for him to correct. Each layer is one record kind in note 11.

1. **Material:** what something is made of, with properties (density,
   hardness, strength, melting point, conductivity) and transforms (ore
   to metal, cotton to fibre). Like Dwarf Fortress, one part kind can be
   made in many materials.
2. **Stock (maybe):** the shapes material comes in before it becomes a
   part: bar, sheet, wire, plank, fabric, powder. Kenshi and Space
   Engineers both have this layer; Fallout 4's 31 components are mostly
   stock. Whether it is its own layer or part of Material is a question.
3. **Part:** one material, one shape, one making step with a tool
   quality: a spring, a screw, a barrel blank, a circuit board, a lens.
4. **Component:** parts assembled to do one job: a trigger group, a
   motor, a processor, an armour lining. A component fills a slot.
5. **Frame:** the kind of object, with its slots: a firearm, a vehicle,
   a computer, a garment. Jesse settled that frame and form factor are
   one layer (below); this draft first had them as two.

An object is a frame with components in its slots,
and it remembers its bill of materials, so disassembly gives back
components and salvage gives back materials, as in CDDA.

### The families, walked through the draft

- **Weapons:** steel and polymer, as bar and sheet, into barrel blank,
  springs and pins, into barrel, trigger group and magazine, on a
  receiver frame, as pistol, rifle or coil gun.
- **Armour:** ceramic and aramid, as plate and fabric, into strike plate
  and backing, into a plate insert and carrier, on a vest frame.
- **Clothing:** cotton and polymer as fabric and thread, into panels,
  into a lined body, on a pattern frame, as shirt, jacket or coat.
- **Computers:** silicon, copper and polymer as wafer, wire and sheet,
  into chips and boards, into processor, memory and power supply, in a
  case frame, as handheld, laptop or desktop.
- **Vehicles:** already a frame of parts on a grid (note 9); its
  components are engines, wheels, seats and controls.
- **Drugs and medicine:** these fit a formula better than a tree:
  reagents into an active compound, mixed with inert fillers into a
  dose, in a dosage form (tablet, injection, patch). The dosage form is a
  form factor in the industry's own sense; the frame layer has nothing
  to do.

## His answers

Asked whether frame and form factor are one layer or two:

```text
One layer, but i was using them to mean the same thing. I was thinking vehile versus computer. A formula makes more sense for chemicals, medicine and drugs. And your right the tree can not be ahard limit. For example many herbs can be turned into medicine. I was thinking along the lines of general to specific. A material is obviously generic, while a spring is a specific part, but the receiver on a rifle may have a spring part, but is good only for firearms, but not necessarily a rifle. For example it could be used on a pistol.
```

What that settles:

- **Frame and form factor are one layer**, two names for the same thing:
  the kind of object, such as a vehicle or a computer. So the draft's
  layers 5 and 6 merge, and sqgame keeps the name Frame.
- **Chemicals, medicine and drugs use a formula**, not the full tree
  (question 3 below, answered with it).
- **The tree is not a hard limit**: a recipe can skip layers, as when
  herbs go straight into medicine.
- **Layers run general to specific**: a material is generic, a spring is
  a specific part, and a receiver, which holds a spring, is good only for
  firearms but fits more than one, a rifle or a pistol. So a component
  names the frames it fits, like CDDA's `mod_targets`.

Our reading, not yet his: with frame meaning the kind of object, a pistol
and a rifle are two designs on the firearm frame (note 30), not two
frames.

## Stock, and layers as roles

Asked whether stock is its own layer, part of material, or left out:

```text
It seems like part of material and own layer are the same?

I was thinking CDDA here. An ore can be a material, but i could also be a part. Given the context. Part of material like iron ore is a material, but can be turned into steel with the appropriate tools, skills and time. Tell me what you think here.
```

He's right that the two options were nearly the same: both let a recipe
ask for a steel bar. They differed only in whether stock is a record kind
of its own or a field on a material.

Our view, given to him: CDDA's model fits what he describes. CDDA has one
item record kind; every item lists the materials it is made of (steel,
cotton), and any item can be an ingredient in any recipe. So there are two
different things in play:

- **Material** is a substance with properties (density, hardness,
  melting point), what things are made of. It is never held on its own.
- **Item** is anything you can hold: iron ore, a steel bar, a spring, a
  receiver, a rifle. Each item says what materials it is made of.

Iron ore to steel is then a recipe from one item to another, with tools,
skill and time, as he says. Part, component and frame stop being record
kinds and become roles: what an item is depends on where it is used, his
"Given the context". Two roles still need data of their own: a frame
carries slots, and a component names the frames it fits. Stock is not a
layer at all; a steel bar is just an item.

## Questions for him, one at a time

1. Settled: one layer (above).
2. Settled 2026-12-22. Asked whether to follow CDDA with one item
   record and roles, or separate Part, Component and Frame records, he
   picked "Roles" (the option's label). Folded into note 11.
3. Settled: a formula for chemicals, medicine and drugs (above).
4. Settled 2026-12-22. Asked what taking an object apart gives back
   (what went in, what went in plus salvage, or salvage only), he picked
   "Plus salvage" (the option's label): disassembly returns what went in,
   minus losses, and salvage cuts any item down to its materials by
   weight. Folded into note 11. All four questions are now settled.

## Sources

- [Fallout 4 junk items (Fallout wiki)](https://fallout.fandom.com/wiki/Fallout_4_junk_items)
- [Fallout 4 weapon mods (Fallout wiki)](https://fallout.fandom.com/wiki/Fallout_4_weapon_mods)
- [Devs weigh in on key innovations in Fallout 4's crafting system (Game Developer)](https://gamedeveloper.com/design/devs-weigh-in-on-key-innovations-in-i-fallout-4-s-i-crafting-system)
- [CDDA item JSON (CDDA docs)](https://docs.cataclysmdda.org/JSON/ITEM.html)
- [CDDA item disassembly (CDDA docs)](https://docs.cataclysmdda.org/ITEM_DISASSEMBLY.html)
- [Components (Space Engineers wiki)](https://spaceengineers.wiki.gg/wiki/Component)
- [Material (Dwarf Fortress wiki)](https://dwarffortresswiki.org/index.php/Material)
- [Crafting (Kenshi wiki)](https://kenshi.fandom.com/wiki/Crafting)
- [Smithing (Vintage Story wiki)](https://wiki.vintagestory.at/index.php/Smithing)
- [Bill of materials (Wikipedia)](https://en.wikipedia.org/wiki/Bill_of_materials)
