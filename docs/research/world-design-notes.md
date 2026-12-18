# Jesse's world and travel design notes (2026-12-18)

> Jesse's notes, sent in the planning task on 2026-12-18 and kept here
> word for word (HTML apostrophes shown as plain '). He calls them
> evolving thoughts; the plan treats them as design input for the
> Sprint 1 review (see the plan's section "Jesse's world and travel
> notes"). He has more ideas on dynamic quests still to come.

```text
sqgame design notes
ideas
players start atna far flung colony, a single city; named firstlansing, a single obital station (mining, trade,starship docs/yards).
system has three planets, primarybplanet has three moons.

A planet has a total surface area in meters, or squares. the game will continue to generate squares upto this quantity. However, long distince travel is still possible, space and processing permitted. becuase the map is only generated as needed. This generation follows procedural processes. no planetary scale map gen is required. Any mode of fast travel or long distince travel is possible. Foot, mount, vehicle; for land, boat, ship, aircraft, space, teleport, portal, etc.

To travel the player enters their overmap and chooses an square or destination to travel to. They can also be choosen from a list or by search based on 'named' locations the player visited. Based on the mode of travel a path is chosen and an algorithm finds a route of appropriate terrain for travel. not necessarily the beat route only the first. Straight when possibly. pr the player can choose waypoints. including choosing every square. Travel stops when a choice is needed, or an even is triggered.

if the terrain is unexplored meaning not generated or under 'fog' then travel is slower and done region by region. where the player has to choose the next square to region eveny time. if there is a road or highway then the algorithm juat follows the road until it branches.

the same can be done for trails and foot travel.

in all cases the game fast forwards.

in each case only the terrain necessary is generated.

Everything is system with equality classes and transition functions.

scales?

dimension
universe
galaxy
solar system
world
nation (land mass)
city (region)
community (local area)
agent (npc/pc)
priorities

speed
ram
extensibility
developer ergonomics
top down? A world has certain resources, hard limits. like average templerature and climate. A colony that is in dune world has water shortages lowering the conatant of variation for the population growth function. which effects the required food producion, industrial requirments, material flows. This will determine how many farms their need to be on the world. how many power plants how many factories. these facilities have atteibutes. but they are moatly the same and can be aggregated at the world level. but the number of these things are needed. From that number and some other factors a city can be generated. for example the colony has one city, but more factories then the city can support and farms. so communities are generated or they are 'known' at generation time. so, for consistency lets peel that back.

Say through the pc's lifespan development squence (a fallout 3 style origin story / tutorial) the pc becomes an industrial worker working at the light industrial facility with his father. The world the pc inhabits is known, there is one city plus several communities build around mostly agriculture to feed the city, some mining and heavy industry. As the character explores the city its generated. even when its not rendered or modeled its generated. But an office high rise may only provide the city with a productivity score modifier. But if the character enters the buildings region or whatever it suddently has a work culture, employees, managers, executives. They have schedules, and it woeks like a tycoon game underneath. which the pc could join and participate in. or they couls walk around a bit and leave, never to return. but if they did enter the building a few years (game time) from then much of it would still be the same. its internal state is relavent and so its generated and updated when necessary. All behind the scenses. the level of similation whould not be as granular as the pcs place of work, but it would be enough to maybe effect the rest of the city.

here are some of my evolving thoughts. I also have some ideas on how dynamic quests can get, but i am tired of typing.
```
