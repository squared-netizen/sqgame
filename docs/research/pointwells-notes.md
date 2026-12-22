# Jesse's notes on pointwells (2026-12-22)

Jesse's design notes of 2026-12-22 on how much damage agents and objects
can take, kept word for word. They are not yet folded into the design
notes (10 combat, 7 entities, 29 vocabulary) and no specification has
started; questions on them are being put to him one at a time.

## The notes

```text
Lets talk about pointwells. All agents will have two primary pointwells representing how much damage they can suffer before they die.
these are 
hitpoints
and
personal damage capacity 
objects get a structural damage capacity

HPnrepresent how much lethal damage a creature can sustain. hpndamage is searious, any hp damage gives an Injured condition. Injured conditions are serious status effect that require a higher level of skill, like paramedic or doctor or special medicine yo treat. recovery times are realistic, but gamified. Fornexample an injury that is a broken arm or hand persists until the agent can recover. the penalties from the injury and the pain persists until healed or treated. they are separate debuffs.

Personal Damage Capacity represents how much of a beating the agent can take. Damage is removed from PDC first, unless it has the lethal descriptor and or conditions warrent it. If the agent suffers enough damage, in excess to its wound threshold, it suffers a wound debuff in addition to damage dealt. These can be treated with basic intelligence or first aid. they can become dangerous, like a bite from a wild animal or zombie can get infected etc. but they recover fairly quickly. Once all PDC is gone however, damage is deducted from hp. This represent that even a physical beating with less than lethal weapons, like fists and boots, can result in serious injury if a enough of them are dealt. 

Structural damage capacity is for non living in animate objects. 

SDC has a DR or damage resistance. this represents mechanically the difference between a peiece of wood and a piece of steel. A punch or kick from a normal human isnt going to dent steel regardless of mortal mass or strength. This is ignoring equipment of course. Atracks have a Penetration Value. These scores are simply integers. A PV value subtracts a DR value. Point for point. So say mild steel as a DR 2 and an attack has PV 1. The DR for the calculation is DR 1. Or divide the damage dealt by 10 (round down). If the PV 3 then the DR is -1, and damage goes through the object, dealing 50/50 damage to object and thing on other side. -2 is 10/90 object thing on other side. -3 is 1/99. this is the cap. higher PV is carried with the attack. so a PV of 5 against a DR 1 is DR -3 on the target and PV 0 for the next. counting 1, 0, -1, -2,-3. But a PV of 6 is PV 1 on whatever is on the otherside. Note that some objects like computers are likely non operational if an object passes through them, even if they take say 1 damage. Which may normallybdo nothing, but in this case breaks the object. Maybe a sensitive flag? not sure.
on the other end an object that has DR 3 and is the target of a PV 1 attack sees damage divided by 100 (DR 2). if damage rounded down is 0 then no real damage is dealt though the objects condition could be "marked". 

Tell me your thoughts
```

## Being asked of him (2026-12-22)

1. "Point for point" subtraction gives PV 5 against DR 1 an effective DR
   of -4, capped at -3, so 1 PV would carry over; his count "1, 0, -1,
   -2, -3" gives 0 carried, and PV 6 gives 1. Which holds?
2. Does "all agents" mean every creature (animals, zombies)?
3. How is the wound threshold set?
4. What does "and or conditions warrent it" cover for lethal damage?
5. Does flesh have a DR?
6. A sensitive flag for objects such as computers.
