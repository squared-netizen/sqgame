> Jesse's summary of a discussion he had with another agent about the
> sqgame plan's open questions, pasted into the sqgame plan doc on
> 2026-12-17 and kept here word for word. His note with it: "This was a
> discussion so take what you need from it, but doesnt consider it
> absolute". Where it differs from the plan (it describes a "Cataclysm
> Engine" evolved from CDDA's code and a C++20 squared), the plan's
> decisions stand: Jesse confirmed on 2026-12-18 that sqgame is still a
> rewrite with no CDDA code, and squared is C++23.

# Emergent Worlds & Simulation Architecture

## A design vision for Squared, Cataclysm Engine, and future simulation games

**Status:** Consolidated conceptual design

**Date:** December 17, 2026

# 1. Core Vision

The overarching objective is to develop a foundation for complex, persistent, emergent simulations.

Rather than constructing games primarily from scripted events, quests, and predetermined narratives, the objective is to construct interconnected systems capable of generating their own histories, societies, conflicts, characters, and stories.

The world should exist independently of the player. Its inhabitants should possess their own motivations, knowledge, relationships, and interests. Its institutions and civilizations should evolve according to their circumstances.

The player participates in this world rather than serving as the reason it exists.

The central design principle is:

**Simulate the world. Let the story emerge from its interactions.**

The ambition combines several established design traditions:

- Dwarf Fortress: historical generation, simulated societies, interconnected entities, and emergent narratives.
- Cataclysm: Dark Days Ahead: detailed environmental simulation, survival mechanics, persistent world state, and tabletop-RPG-inspired systems.
- RimWorld: individual psychology, relationships, social dynamics, and emergent storytelling.
- Aurora 4X: industrial systems, logistics, technology, resource management, and large-scale strategic simulation.

These are references and sources of inspiration rather than templates to reproduce.

The intended result is a simulation architecture that can support multiple genres and scales.

# 2. Architectural Projects

There are two principal projects and a broader long-term objective.

## 2.1 Squared SDK

Squared provides the underlying technical infrastructure.

Its purpose is to give developers the foundational capabilities needed to construct complex applications and simulations without repeatedly solving the same engineering problems.

Its priorities, in order:

1. RAM efficiency.
2. Execution speed.
3. Developer ergonomics.
4. Extensibility.

Important architectural characteristics:

- C++20 implementation.
- OpenGL/OpenGL ES rendering.
- Stage-based application architecture.
- Telegraph messaging between components.
- Separation of simulation and presentation.
- Multithreaded GUI architecture.
- Lua as a potential scripting interface.
- Declarative content and data definitions.
- Strong separation between application logic and platform implementation.

Application code should use Squared's abstractions rather than accessing platform or rendering APIs directly.

## 2.2 Cataclysm Engine (CE)

Cataclysm Engine is a specialized game and simulation project derived from Cataclysm: Dark Days Ahead.

It is not intended to become a general-purpose game engine.

The initial objective is to preserve CDDA's simulation foundations and tabletop-RPG-like mechanics while restructuring the architecture to support substantially more sophisticated world generation, character cognition, and procedural storytelling.

### Existing foundations to preserve

- Persistent world simulation.
- Turn-based simulation.
- Environmental and spatial systems.
- Item and creature definitions.
- JSON-based content infrastructure.
- Resource and survival mechanics.
- Existing simulation rules where practical.

### Proposed development direction

- Remove the existing SDL presentation layer.
- Reduce unnecessary dependencies.
- Rebuild the GUI and player interaction systems.
- Formalize the data layer and content tooling.
- Improve the separation between simulation and presentation.
- Introduce more sophisticated agent cognition.
- Develop procedural dialogue around the proposed Mind abstraction.
- Extend world generation toward historical and societal simulation.

The objective is evolutionary rather than an immediate ground-up rewrite of every subsystem.

## 2.3 Future simulation applications

Squared should eventually support other simulation-oriented games.

Potential directions include:

- Civilization and empire simulations.
- Space exploration and industrial simulations.
- Historical simulation.
- Political and economic simulation.
- Large-scale strategy games.
- Agent-based social simulations.

The intention is to avoid tying the underlying simulation architecture exclusively to CDDA's survival-game mechanics.

# 3. The Shape of the Mind

The Shape of the Mind is a proposed abstraction for representing the internal state of simulated characters.

It is one of the most important conceptual components of the architecture.

Rather than treating characters as collections of dialogue responses or simple behavioral states, the Mind represents the information and internal conditions that influence how an entity perceives, interprets, and responds to the world.

It provides the foundation for procedural dialogue and potentially more sophisticated agent behavior.

The Mind should be a structured representation, not an unrestricted language model.

## 3.1 Conceptual components

The proposed Mind consists of several interconnected components.

### Knowledge

Represents what an entity knows or believes it knows.

Knowledge is not equivalent to the authoritative world state.

A character may possess incorrect information, incomplete information, rumors, assumptions, or outdated knowledge.

Knowledge capacity should also vary between entities.

For example:

- A named character may possess extensive personal history, knowledge, and relationships.
- An ordinary civilian may possess limited local knowledge.
- A faceless hostile creature may have extremely limited representational requirements.

This allows the simulation to allocate complexity according to the importance and capabilities of individual entities.

### Memories

Represent retained experiences and information from previous interactions.

Memories provide continuity between events.

They can influence:

- Recognition.
- Relationships.
- Trust.
- Hostility.
- Expectations.
- Beliefs.
- Future decisions.

Memory should not simply duplicate the entire world history. It should represent what an entity has retained from its experiences.

### Beliefs

Represent an entity's internal interpretation of reality.

Beliefs may be:

- Correct.
- Incorrect.
- Incomplete.
- Contradictory.
- Influenced by other characters.
- Changed by new experiences.

Beliefs must remain distinct from authoritative simulation facts.

For example, a character might believe that a neighboring faction intends to attack, even when the faction has no such intention.

That belief can nevertheless influence the character's behavior.

### Personality

Represents relatively stable characteristics that influence how an entity behaves.

Potential dimensions include:

- Temperament.
- Values.
- Fears.
- Ambitions.
- Dispositions.
- Preferences.
- Behavioral tendencies.

Personality should influence interpretation and decision-making rather than directly dictate every action.

### Emotions and mental state

Represent more immediate and potentially changing internal conditions.

Examples include:

- Fear.
- Anger.
- Happiness.
- Stress.
- Confidence.
- Desperation.
- Curiosity.

These should be distinguishable from stable personality characteristics.

A normally courageous character can experience fear. A generally hostile character can temporarily become sympathetic.

### Relationships

Represent an entity's social connections and history with other entities.

Potential relationships include:

- Friendship.
- Family.
- Loyalty.
- Trust.
- Rivalry.
- Hostility.
- Obligation.
- Dependency.
- Respect.

Relationships should be contextual and potentially asymmetric.

Two characters do not necessarily interpret their relationship in the same way.

### Capacity

Represents the limits of an entity's cognitive and informational representation.

Capacity determines how much information and complexity an entity can reasonably retain and process.

This is particularly important for RAM efficiency and large-scale simulations.

Not every entity needs the same level of cognitive detail.

## 3.2 The Mind as an interconnected structure

The components should not operate as independent databases.

They influence one another.

For example:

1. An entity experiences an event.
2. The event becomes a memory.
3. The memory influences a belief.
4. The belief influences an emotional response.
5. The emotional response affects disposition.
6. The experience may change an existing relationship.
7. Future behavior is influenced by the resulting internal state.

This provides a mechanism for character development without requiring individually scripted character arcs.

## 3.3 Knowledge, disposition, and influence

An important distinction in the proposed design is that these are separate concepts.

**Knowledge:** What does the character know?

**Disposition:** How does the character feel or think about something?

**Influence:** How does an interaction change the character's internal state?

For example, telling someone about a betrayal may provide new knowledge.

Their existing personality and relationships determine how they interpret that knowledge.

The interaction may then influence their beliefs, emotions, or relationships.

These processes should not be collapsed into one dialogue-response variable.

# 4. Procedural Dialogue and Communication

The dialogue system should be an expression of the Mind rather than a collection of predetermined conversations.

Most dialogue should be procedurally generated from the available information, context, character state, and communication rules.

The proposed implementation direction is a native C++ dialogue system inspired by CDDA's existing Dialogscript architecture.

The objective is not to depend on an open-weight language model.

## 4.1 Interaction interface

The proposed player interface has two primary components:

- Three or four contextually generated dialogue options.
- A free-text roleplaying input.

The available options should emerge from the current interaction.

They should reflect what the player knows, what the other character knows, their relationship, and the circumstances of the conversation.

Free-text input provides additional flexibility without requiring every possible conversation to be explicitly authored.

## 4.2 Dialogue generation pipeline

The proposed processing pipeline is:

1. **Information resolution:** Determine what information is available to the participants.
2. **Topic resolution:** Identify what the conversation concerns.
3. **Intent resolution:** Determine what the speaker is attempting to communicate.
4. **Semantic resolution:** Establish the meaning and implications of the communication.
5. **Language generation:** Produce an appropriate verbal expression.
6. **Influence resolution:** Determine the intended effects on the receiving Mind.

This separates the meaning of communication from its presentation.

For example, threatening a character, persuading them, informing them, and lying to them are different communication intentions.

Their resulting effects should depend on context and the receiving character's internal state.

## 4.3 Language privilege levels

Language and information access should have explicit privilege boundaries.

The proposed categories are:

- **Generic:** Information and language available to ordinary entities.
- **Character/faction:** Information associated with particular characters or organizations.
- **Designer:** Authored information and special content definitions.
- **Engine:** Authoritative simulation information and internal state.

These privileges prevent ordinary characters from automatically accessing information simply because it exists in the simulation.

A character should only communicate information they can reasonably know or obtain.

The engine may know the truth, but that does not mean the character knows it.

## 4.4 Influence levels

The proposed influence system uses qualitative, symmetric levels:

- Greater
- High
- Medium
- Low
- VeryLow
- None

These levels describe the intended magnitude of influence.

They should be usable across different communication effects without being tied exclusively to positive or negative outcomes.

For example, a conversation might produce:

- High trust.
- Low suspicion.
- Medium fear.
- VeryLow curiosity.
- None change in loyalty.

`None` is particularly important: it explicitly indicates flavor or communication without an intended change to the receiving Mind.

The influence system should remain separate from the authoritative mechanics that determine whether an action succeeds.

A character can be persuaded to trust someone without automatically being compelled to obey them.

# 5. Agent Behavior and Decision-Making

The Mind provides the internal context for agent behavior.

Agents should act according to their circumstances, capabilities, needs, motivations, and available knowledge.

Potential decision-making inputs include:

- Immediate needs.
- Long-term goals.
- Personality.
- Emotional state.
- Memories.
- Beliefs.
- Relationships.
- Factional obligations.
- Environmental conditions.
- Available resources.

Hierarchical finite-state machines (HFSMs) are a potential implementation technique for organizing complex behavior.

They can provide predictable behavioral structures while allowing decisions to be influenced by the Mind.

The objective is to avoid two extremes:

1. Characters that behave like simple scripted objects.
2. Unrestricted autonomous systems that are difficult to predict, debug, or simulate efficiently.

The engine should remain authoritative over what characters can actually do.

# 6. Emergent History and Civilization

The same simulation philosophy should extend beyond individual characters.

The world should contain interconnected social, political, economic, and environmental systems.

Potential simulated structures include:

- Families and generations.
- Settlements.
- Organizations.
- Factions.
- Governments.
- Cultures.
- Religions and belief systems.
- Trade networks.
- Political institutions.
- Military organizations.
- Civilizations and empires.

These systems should evolve through the interactions of their constituent entities.

## 6.1 Historical generation

World generation should eventually extend beyond geography and static settlement placement.

It should produce a history.

Potential historical processes include:

- Migration.
- Settlement.
- Resource discovery.
- Technological development.
- Trade.
- Political consolidation.
- Succession disputes.
- Religious movements.
- Wars.
- Revolutions.
- Collapse.
- Cultural change.

Historical figures should have their own personalities, relationships, ambitions, and influence.

The present world should reflect the consequences of its history.

## 6.2 Generational storytelling

One particularly interesting possibility is the emergence of narrative arcs across generations.

For example, a hero's journey might arise approximately every four generations.

This is not intended to be a fixed quest schedule.

Rather, historical circumstances may create opportunities for extraordinary individuals to emerge.

Some may succeed, others may fail, and others may become influential for entirely unexpected reasons.

The simulation should preserve those consequences.

## 6.3 Civilizational dynamics

The architecture should eventually support systems inspired by historical and social science research.

Relevant areas include:

- Complex adaptive systems.
- Agent-based modeling.
- Historical sociology.
- Political instability.
- Resource constraints.
- Energy and industrial development.
- Institutional evolution.
- Demographic change.

The work of Peter Turchin and Vaclav Smil provides useful research directions.

The intention is to construct interacting systems rather than implement a single grand formula that determines the fate of civilizations.

# 7. Simulation and Presentation Separation

The underlying simulation must remain independent of the interface.

The GUI should communicate with the simulation through defined interfaces and messaging mechanisms.

This separation is particularly important because Squared uses a multithreaded presentation architecture.

The simulation should remain authoritative.

The GUI should not directly modify internal simulation state.

Instead, interactions should become requests or commands processed by the simulation.

This also applies to dialogue.

A dialogue interaction may request an action, but the simulation determines whether the action is valid and what actually happens.

The same principle should apply to external tools, scripting, and development interfaces.

# 8. Performance and Representation

The intended scale of these simulations makes efficiency a fundamental architectural concern.

Not every entity should receive the same computational budget.

The Mind's capacity abstraction provides one potential mechanism for allocating cognitive complexity.

Other potential techniques include:

- Data-oriented representations.
- Compact entity storage.
- Selective simulation detail.
- Event-driven updates.
- Cached derived information.
- Efficient historical storage.
- Separation of persistent and transient state.
- Simulation detail based on relevance and proximity.

A named historical figure may justify extensive memory and relationship data.

An insignificant background entity may need only a minimal behavioral representation.

This is not merely an optimization of convenience. It is essential to making large populations and persistent worlds practical.

# 9. Research Foundations and References

The following subjects are particularly relevant to the continued design.

| Reference | Relevant contribution |
| --- | --- |
| Dwarf Fortress | Historical world generation and emergent simulation |
| Cataclysm: Dark Days Ahead | Detailed world simulation and data-driven content |
| RimWorld | Individual psychology and social dynamics |
| Aurora 4X | Industrial and strategic simulation |
| Growing Artificial Societies | Agent-based social simulation |
| Peter Turchin | Historical and political dynamics |
| Vaclav Smil | Energy, resources, and industrial systems |
| ChatScript | Rule-based conversational architecture |
| HFSM | Hierarchical behavioral organization |

These should be treated as research references, not requirements to reproduce their implementations.

# 10. Outstanding Architectural Questions

The following questions remain open and deserve dedicated investigation.

### Mind representation

- What is the precise internal data model?
- Which components are persistent?
- How are memories formed, retained, and forgotten?
- How are contradictory beliefs represented?
- How are relationships represented symmetrically or asymmetrically?
- How should cognitive capacity be measured and allocated?

### Dialogue

- How should semantic interpretation work without an external language model?
- How should free-text input map to communication intents?
- How should dialogue influence be calculated?
- How should language privilege be enforced?
- How should the system distinguish information, persuasion, deception, and roleplaying flavor?

### Agent simulation

- How should Mind state influence HFSM behavior?
- How should agents prioritize competing goals?
- How should agents learn from experience?
- How should knowledge spread through social networks?
- How should the simulation handle large populations efficiently?

### Historical simulation

- How should historical events be represented?
- How should civilizations develop through generations?
- How should institutions emerge?
- How should historical causality be preserved?
- How should long-term simulation be accelerated without destroying meaningful consequences?

### Engine architecture

- Which capabilities belong in Squared?
- Which capabilities belong in Cataclysm Engine?
- What should be implemented in native C++?
- Where would Lua or declarative data definitions be appropriate?
- How should simulation state be inspected and debugged?

# 11. Guiding Principles

The following principles summarize the intended direction.

1. **Simulation over scripting:** Prefer interacting systems that produce outcomes over predetermined narratives.
2. **Persistent consequences:** Events should leave lasting effects on the world and its inhabitants.
3. **Cognitive continuity:** Characters should possess internal states that evolve through experience.
4. **Knowledge is not truth:** The authoritative world state and an individual character's understanding must remain separate.
5. **Emergent relationships:** Social connections should develop through interactions and shared history.
6. **Authoritative simulation:** The engine determines what happens; dialogue and presentation cannot bypass its rules.
7. **Scalable representation:** Computational complexity should reflect the importance and requirements of individual entities.
8. **Separation of concerns:** Infrastructure, simulation logic, content, and presentation should have clear boundaries.
9. **Developer ergonomics:** Complex systems should be accessible through consistent abstractions and tooling.
10. **Extensible foundations:** The architecture should support new simulation domains without requiring fundamental reconstruction.

# Conclusion

The long-term objective is not simply to build another survival game, strategy game, or RPG.

It is to develop a technical and conceptual foundation for worlds that can evolve independently, populated by entities with their own knowledge, memories, personalities, relationships, and motivations.

Squared provides the engineering foundation.

Cataclysm Engine provides the initial practical application and a substantial existing simulation foundation.

The Shape of the Mind provides a proposed abstraction for character cognition, communication, and internal development.

Historical, economic, political, and environmental systems provide the mechanisms through which larger-scale complexity can emerge.

The ultimate ambition is a world where the player is not the center of the simulation, where history is not merely background lore, and where stories are not necessarily written in advance.

**The world produces the circumstances. The inhabitants produce the history. The player experiences the consequences.**


