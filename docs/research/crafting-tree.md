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
5. **Frame:** the structural component that carries the slots: a
   receiver, a chassis, a hull, a garment's pattern, a computer case.
   Like Fallout 4's receiver and CDDA's mod locations.
6. **Form factor:** the shape class inside a family that sets which frame
   and slots apply: pistol or rifle, vest or coat, laptop or desktop,
   tablet or injection. Our reading of his word; it may instead be the
   same thing as Frame.

An object is a frame of one form factor with components in its slots,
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

## Questions for him, one at a time

1. Are frame and form factor one layer or two?
2. Is stock (bar, sheet, wire, fabric) its own layer, or part of
   Material?
3. Should drugs and medicine use a formula (ingredients into a dose in a
   dosage form) rather than the full tree?
4. Does breaking an object down give back components (Fallout 4 style),
   or does salvage also cut things back to materials (CDDA style)?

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
