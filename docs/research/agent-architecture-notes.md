---
title: "Emergent Agent Architecture — Research and Design Notes"
aliases:
  - Emergent Agent Model
  - Procedural NPC Cognition and History
tags:
  - game-ai
  - agent-simulation
  - complex-systems
  - procedural-generation
  - evolutionary-computation
  - narrative-simulation
  - c++
status: design-notes
created: 2026-10-17
---

# Emergent Agent Architecture — Research and Design Notes

> **Jesse's design notes**, written 2026-10-17 and added here on
> 2026-12-17 as research input for sqgame. They are his hypotheses, not
> settled decisions: the sqgame plan ([../plans/sqgame.md](../plans/sqgame.md),
> "Jesse's agent architecture") maps them onto the system review, and his
> open questions (section 16) are answered there by experiment. The notes
> are kept as he wrote them, apart from this box. Where they say "a larger
> CDDA-like world", read sqgame's own engine: sqgame is a rewrite and
> carries no CDDA code.

## 1. Purpose and scope

This report consolidates the conversation about a proposed C++ agent model for a simulation-heavy game in the spirit of **Cataclysm: Dark Days Ahead (CDDA)** and **Dwarf Fortress**. The goal is to explore agents whose behavior, dialogue, relationships, and personal histories arise from interacting systems rather than from a large collection of hand-authored scripts.

The proposed system combines:

- Complex systems and emergent behavior.
- Evolutionary algorithms and genetic programming.
- A bounded bytecode virtual machine for evolved behavior programs.
- Hierarchical finite-state machines (HFSMs) and decision trees.
- Parsing Expression Grammars (PEGs) for structured dialogue generation and interpretation.
- Personality traits and value orientations.
- Multiple levels or modes of cognitive processing.
- A persistent world-history graph and directed social-relationship graph.

These are **design hypotheses**, not a finalized architecture. The recommendations below aim to keep each subsystem understandable, testable, and replaceable.

## 2. Design goals

1. **Shared agent model:** player characters and NPCs use the same underlying personality, cognition, memory, and behavior machinery.
2. **Context-sensitive behavior:** traits influence choices without mechanically determining a single response.
3. **Emergent narrative:** meaningful stories arise from simulation events, memories, beliefs, and relationships.
4. **Procedural dialogue:** speech is generated from intent, knowledge, context, and personality, rather than being only a fixed dialogue tree.
5. **Evolutionary behavior:** training evolves strategies or programs within a controlled execution environment.
6. **Explainability:** developers can inspect why an agent acted, spoke, trusted, feared, or rejected another agent.
7. **Bounded computation:** cognitive work and evolved programs have explicit execution budgets.
8. **C++ portability:** simulation logic remains independent of SDL or any one rendering framework.

## 3. High-level architecture

A proposed flow:

```text
                         ┌─────────────────────────┐
                         │ World / Simulation State│
                         │ events, needs, threats, │
                         │ resources, surroundings │
                         └────────────┬────────────┘
                                      │
                         ┌────────────▼────────────┐
                         │ Agent State             │
                         │ traits, values, goals,  │
                         │ memories, beliefs, ties │
                         └────────────┬────────────┘
                                      │
                         ┌────────────▼────────────┐
                         │ Cognitive Controller    │
                         │ fast / deliberative /   │
                         │ reflective processing   │
                         └────────────┬────────────┘
                                      │
                         ┌────────────▼────────────┐
                         │ HFSM + Decision Trees   │
                         │ select active behavior  │
                         └────────────┬────────────┘
                                      │
                         ┌────────────▼────────────┐
                         │ Evolved Bytecode VM     │
                         │ evaluate candidate acts │
                         └────────────┬────────────┘
                                      │
                 ┌────────────────────┴────────────────────┐
                 │                                         │
       ┌─────────▼─────────┐                     ┌─────────▼─────────┐
       │ Action / Thought  │                     │ Dialogue Acts      │
       │ world interaction │                     │ PEG realization    │
       └─────────┬─────────┘                     └─────────┬─────────┘
                 │                                         │
                 └────────────────────┬────────────────────┘
                                      │
                         ┌────────────▼────────────┐
                         │ Event + Memory Updates  │
                         │ history, beliefs, ties  │
                         └────────────┬────────────┘
                                      │
                                      └──── feedback to world/agent
```

This diagram is conceptual. The final implementation may change the order or combine modules.

### Responsibility boundaries

- **World model:** authoritative game facts and current simulation state.
- **Event history:** records what happened and its causal links.
- **Agent memory and beliefs:** what an individual experienced, learned, inferred, or currently believes.
- **Personality/value model:** stable or slowly changing behavioral dispositions.
- **Cognitive controller:** determines what kinds of processing are available or warranted in a situation.
- **HFSM:** organizes behavior into domains such as survival, trade, combat, social interaction, and rest.
- **Decision trees:** evaluate contextual conditions and branch toward candidate behavior.
- **Bytecode VM:** executes bounded evolved programs that score, select, or parameterize candidate behaviors.
- **Dialogue system:** converts structured communicative intent into text and parses player input into structured intent.
- **Audit/telemetry:** records decision traces, contributing signals, costs, and outcomes.

Avoid allowing the graph, HFSM, decision trees, and bytecode VM to become competing independent authorities. A useful initial division is: graph and agent state provide signals; HFSM selects the active domain; trees/programs evaluate candidate behavior; an action interface validates and commits the result.

## 4. Personality and value dimensions

### 4.1 Dark Tetrad

The Dark Tetrad comprises four distinct constructs commonly described as:

- **Machiavellianism:** strategic manipulation and cynical self-interest.
- **Narcissism:** grandiosity, entitlement, and admiration-seeking.
- **Psychopathy:** callousness, low remorse, and impulsivity-related tendencies.
- **Sadism:** enjoyment of others' suffering.

For a game simulation, these can inspire behavioral dimensions. They should not be treated as a complete or definitive model of personality, nor as a single “evil” score.

### 4.2 Light Triad

The Light Triad, proposed by Scott Barry Kaufman and colleagues, consists of:

- **Kantianism:** treating people as ends in themselves, not merely as tools.
- **Humanism:** valuing the dignity and worth of individuals.
- **Faith in humanity:** believing in the fundamental goodness of people.

It is not a mathematically exact inverse of the Dark Tetrad (or Dark Triad). An agent can show both dark and light tendencies in different contexts.

### 4.3 Additional potential dimensions

Depending on the desired simulation, useful independent parameters might include:

- Empathy and sensitivity to suffering.
- Honesty / aversion to deception.
- Altruism and willingness to sacrifice resources.
- Loyalty to individuals or groups.
- Fairness and reciprocity.
- Self-control and resistance to immediate impulses.
- Moral rigidity versus willingness to compromise.

These are design parameters, not a claim that a definitive, validated set of inverse traits exists. Avoid duplicating constructs without considering their overlap.

### 4.4 Separate traits, state, and disposition

Do not conflate:

| Category | Example | Typical time scale |
|---|---|---|
| Personality trait | Machiavellianism | Relatively stable |
| Current state | Hunger, panic, fatigue | Can change rapidly |
| Relationship disposition | Trust in a specific person | Changes through experience |
| Belief | “Mara stole my ammunition” | Changes with evidence |
| Goal | Find food or protect a sibling | Changes with priorities |
| Capability | Planning depth or available memory | Depends on agent design and conditions |

Traits should bias behavior, not dictate it. A manipulative agent might cooperate when cooperation best serves its goals. An empathetic agent might refuse a request if complying would endanger someone else.

## 5. Spiral Dynamics as a value-orientation inspiration

Spiral Dynamics, associated with Don Beck and Christopher Cowan and drawing on Clare W. Graves's developmental ideas, uses color-coded value systems. In common presentations, the colors are Beige, Purple, Red, Blue, Orange, Green, Yellow, and Turquoise.

| Color | Simplified design interpretation |
|---|---|
| Beige | Immediate survival and biological needs |
| Purple | Kinship, belonging, tradition, protection through the group |
| Red | Power, assertion, autonomy, immediate gratification |
| Blue | Order, duty, rules, discipline, stable codes |
| Orange | Achievement, strategy, competition, innovation |
| Green | Community, inclusion, empathy, shared welfare |
| Yellow | Systems thinking, flexibility, pragmatic integration |
| Turquoise | Holistic interconnection and whole-system concerns |

These are simplified descriptions of the model, not rigid personality classes or scientifically established levels of consciousness. Spiral Dynamics has contested empirical status; use it as a **design vocabulary**, then test the resulting behaviors in the simulation.

### Recommended use in the agent model

Treat these as weighted value orientations or interpretive tendencies, not mutually exclusive HFSM states. An agent might have strong Purple and Blue influences, moderate Orange, and weak Green. Context determines which orientations matter for a particular decision.

Example: an NPC finds food owned by another survivor.

- Purple-oriented priorities may emphasize group obligations and kinship.
- Red-oriented priorities may emphasize taking what can be seized.
- Blue-oriented priorities may emphasize rules or duty.
- Orange-oriented priorities may emphasize calculated benefit and risk.
- Green-oriented priorities may emphasize suffering and fair resolution.
- Yellow-oriented priorities may weigh interdependent needs and long-term system effects.

These are possible tendencies, not deterministic rules. An agent can combine orientations or act against its usual priorities.

### Keep the dimensions independent

A value orientation should not replace Dark Tetrad/Light Triad dimensions. Two achievement-oriented NPCs can act differently because one is manipulative and the other empathetic. Two compassionate NPCs may disagree because one prioritizes family loyalty and the other impartial fairness.

## 6. Cognition: capabilities and modes, not a moral ladder

A proposed cognitive model can draw inspiration from cognitive science, global workspace theory, metacognition, and hierarchical control. It should be presented as a game-engine abstraction, not as a validated ladder of consciousness or evidence of subjective experience.

Possible processing capabilities:

1. **Reactive:** stimulus-response, reflexes, simple triggers.
2. **Stateful and goal-directed:** needs, persistent state, memory, goal selection.
3. **Deliberative:** planning, prediction, comparison of alternatives.
4. **Metacognitive:** uncertainty monitoring, evaluation of one's own decisions, self-audit.
5. **Reflective/narrative:** autobiographical memory, identity over time, reconsideration of beliefs and long-term goals.

These capabilities need not be a single integer. An agent may have good planning but poor self-monitoring, or strong autobiographical memory but limited forecasting.

### Dynamic computation

Use a cognitive controller to allocate work according to urgency, uncertainty, importance, and available budget:

- Fast path: reflexes, habits, simple rules.
- Slow path: planning, simulation of alternatives, memory retrieval, self-audit.
- Reflection: triggered by major outcomes, contradictions, trauma, or significant relationship changes.

Cognition may consume simulated time, attention, or a computational budget. Evolution could optimize not only which action to take, but when deeper reasoning is worth its cost.

Avoid equating intelligence, metacognition, morality, and phenomenal consciousness. A simulated self-model does not establish subjective experience.

## 7. HFSM, decision trees, weighted graph, and bytecode

The initial proposed hybrid:

- **HFSM:** organizes behavioral domains (survival, trade, combat, social, rest).
- **Decision trees:** evaluate local conditions within a domain.
- **Weighted graph/circuit:** represents influences among traits, contextual signals, intermediate evaluations, and candidate behaviors.
- **Evolved bytecode VM:** executes candidate strategies or evaluates/parameterizes actions.
- **Action interface:** checks preconditions, permissions, and world rules before committing an action.

### Weighted graph versus ring

A ring may be useful for cyclical activation or a compact experimental model, but a directed weighted graph is generally more flexible when one trait influences multiple behaviors and one behavior depends on several traits. These need not be mutually exclusive: the architecture could include a graph with cyclic connections.

Keep the graph's meaning explicit. Distinguish at least:
- influence weights;
- activation values;
- conditions or gates;
- transitions;
- outputs/candidate actions.

Do not let the topology become an opaque substitute for well-defined semantics.

### Bytecode safety and reproducibility

Evolved programs should run in a restricted VM:
- No arbitrary native memory access.
- No unrestricted filesystem, network, or host calls.
- Bounded instruction count and memory.
- Validated operands and types.
- Deterministic random seeds where reproducibility matters.
- A small, versioned instruction set.
- Traceable execution and fitness results.
- Invalid programs rejected or safely terminated.

Initially evolve programs over a small action vocabulary and a repeatable simulation. Do not start by evolving unrestricted natural language.

## 8. Evolutionary computation and tiered fitness

Candidate techniques to investigate:

- **Genetic algorithms:** evolve parameters, rule sequences, or representations.
- **Genetic programming:** evolve trees or executable program structures.
- **NEAT:** evolve neural-network topology and weights for suitable tasks.
- **Novelty search:** reward behavioral difference from existing strategies.
- **Quality-diversity methods:** maintain a varied population of competent strategies rather than a single dominant strategy.

### Tiered evaluation

A candidate evaluation can separate:

1. **Validity and hard constraints:** program executes safely; actions obey simulation rules.
2. **Internal consistency:** behavior is coherent with the agent's traits, beliefs, commitments, and memory.
3. **Personal objectives:** survival, status, resources, revenge, loyalty, or other goals.
4. **Social consequences:** trust, reputation, cooperation, and relationship changes.
5. **Long-term adaptation:** strategy improves across repeated situations.
6. **Behavioral diversity:** avoid every agent converging on one policy.

A cruel NPC need not be rewarded for kindness. Its behavior can be consistent with cruelty or domination while still being penalized for self-defeating outcomes. Conversely, do not automatically reward a nominally “good” behavior if it violates the agent's established commitments or context.

The evaluation design should guard against reward hacking. Test agents across multiple scenarios and seeds; track multiple metrics rather than only one scalar. Consider Pareto or quality-diversity approaches when objectives conflict.

### Personality as parameters versus evolving traits

A useful initial experiment is to keep traits fixed during an episode or generation and evolve the strategy used under those traits. This helps distinguish behavior caused by personality from behavior caused by learned policy.

Later, trait changes could be modeled separately through development, experience, or heritable variation. This is an open design decision, not a requirement that traits never change.

## 9. PEG-based dialogue and player input

Use a structured pipeline:

```text
Player text
   → PEG/parser
   → parsed intent and entities
   → agent/world interpretation
   → candidate response or action
   → policy evaluation
   → dialogue act
   → PEG-based surface realization
   → emitted text
```

The parser should identify what the player is attempting to communicate; it should not itself decide what the character believes or does.

Example input:

> “Tell the trader I'll pay him back when we reach the refugee camp.”

A parse might identify a speech act (promise), target (trader), condition (arrival at camp), and commitment (repayment). The agent's capabilities, goals, honesty, relationship, and context influence whether it makes the promise, refuses, qualifies it, or attempts deception.

The player character should share the same underlying model as NPCs. Personality influences default responses but should not silently remove player agency. The “text-parser back door” is an alternative interface to the same intent/action system, not a separate privileged AI.

### Dialogue acts before prose

Have the behavioral system choose structured intent—ask, promise, threaten, bargain, refuse, warn, deceive, apologize, and so on—then have the dialogue layer realize it in language.

This makes evolved behavior easier to evaluate than evolving raw sentences directly. Grammar rules and lexical choices can vary with speaker personality, knowledge, social relationship, and conversational context.

## 10. History and emergent narrative: inspiration from Dwarf Fortress

A central design idea is that the world should generate stories through simulation rather than depend entirely on authored branches. Dwarf Fortress is a useful reference for persistent world history, agents, relationships, and consequential events.

Separate three layers:

### A. World-history graph — what happened

Record authoritative events such as battles, migrations, deaths, discoveries, rescues, betrayals, trades, settlements, and disasters.

### B. Agent memories and beliefs — what an individual knows or believes

An agent may have witnessed an event, heard a rumor, read a record, inferred a motive, forgotten details, or formed a false belief. Do not grant every agent global knowledge of every event.

### C. Present behavior — how history affects choices

Memories and beliefs influence trust, resentment, fear, loyalty, reputation, dialogue, alliances, revenge, and planning. Actions produce new events, which feed back into history.

Example:
1. Mara rescues Elias from an attack.
2. They share supplies and travel together.
3. Ammunition goes missing.
4. Elias suspects Mara, whether or not she is guilty.
5. Elias's trust changes; he may hide supplies or confront her.
6. The confrontation creates new memories and possibly new events.

Different agents may know different parts of the story and interpret the same event differently. Dialogue can transmit, distort, conceal, or create social knowledge.

### Suggested event schema

```cpp
struct HistoricalEvent {
    EventId id;
    WorldTime timestamp;
    EventType type;
    EntityId primary_actor;
    std::vector<EntityId> participants;
    LocationId location;
    std::vector<EventId> causes;
    EventPayload payload;
};
```

This is illustrative; exact types and serialization are implementation decisions. Events should have stable IDs and enough structured data to support causal queries, memory formation, and history presentation. Avoid storing every derived relationship score as an independent historical fact.

## 11. Directed social-relationship graph

Use a directed graph because A's attitude toward B need not match B's attitude toward A. Each edge stores independent relationship dimensions; a summary score can be derived when useful.

Possible starting state:

```cpp
struct RelationshipState {
    float liking;       // e.g. normalized to [-1, 1]
    float trust;        // e.g. normalized to [-1, 1]
    float attraction;   // e.g. normalized to [-1, 1]
    float fear;
    float respect;
    float resentment;

    EventId last_interaction;
};
```

This is a sketch, not a final data model. Attraction may need subtypes (romantic, sexual, aesthetic, etc.) if relevant to the game. Relationship dimensions should not be assumed to be mutually exclusive or interchangeable.

### Composite relationship score

For summaries, sorting, or visualization, a context-dependent score could be:

\[
R_{A,B}=w_L L_{A,B}+w_T T_{A,B}+w_A A_{A,B}
\]

where \(L\) is liking, \(T\) is trust, \(A\) is attraction, and the weights depend on the use case. The weights may be normalized if a bounded score is required.

Do not use this composite as the sole decision input. For example, attraction might matter in romance but be nearly irrelevant to whether someone should be trusted with ammunition. Keep the underlying dimensions available.

### Relationship updates should be evidence-based

Avoid rules like “every friendly conversation adds five trust points.” Instead:
- record the interaction as an event;
- determine what each participant observed;
- interpret it through personality, values, beliefs, and prior relationship;
- update relevant dimensions;
- preserve a trace to the evidence behind the change.

An agent may become distrustful because of a false accusation. Relationship state should reflect the agent's perspective, not only objective world truth.

## 12. Explainability and debugging

The simulation should answer questions such as:
- Why did this NPC choose this action?
- Which traits and contextual signals influenced the choice?
- Which memories or beliefs were relevant?
- Why does this NPC trust or distrust another?
- Which historical events caused the relationship to change?
- What does this NPC know, and how did it learn it?
- Which program and instruction trace produced the behavior?
- How much simulated time or VM budget did reasoning consume?

Store decision traces in a developer-facing diagnostic system. Use reproducible seeds and replayable event logs where feasible. This will be crucial when evolutionary training produces unexpected behavior.

## 13. Suggested implementation sequence

### Phase 1 — Small deterministic world
Implement a tiny world with a few agents, needs, resources, and simple events. Add reproducible simulation runs.

### Phase 2 — Hand-authored agent behavior
Add personality parameters, a small HFSM, and decision trees. Verify that the behavior is understandable before introducing evolution.

### Phase 3 — Event and memory model
Create stable event IDs, world history, per-agent memories, beliefs, and basic information transmission.

### Phase 4 — Relationship graph
Implement directed, multidimensional relationship edges and evidence-based updates. Add developer inspection tools.

### Phase 5 — Bounded bytecode VM
Define a small instruction set, validation, instruction limits, and execution traces. Add a safe action interface.

### Phase 6 — Evolutionary training
Evolve programs against repeatable scenarios. Track goal performance, consistency, diversity, failure modes, and resource cost.

### Phase 7 — PEG dialogue
Parse player intent into structured representations and realize agent-selected dialogue acts as text. Keep parsing, decision-making, and realization separate.

### Phase 8 — Cognitive depth and adaptive reasoning
Add planning, metacognitive audits, and reflective memory retrieval with explicit computational budgets.

### Phase 9 — World-scale simulation
Test whether events, memories, relationships, and agent actions produce coherent long-running stories. Only then integrate with a larger CDDA-like world.

## 14. Design risks and mitigations

| Risk | Mitigation |
|---|---|
| Too many overlapping personality dimensions | Define each trait operationally; test correlations and remove redundant dimensions |
| All evolved agents converge on one strategy | Novelty search, quality-diversity methods, multiple scenarios and objectives |
| Opaque behavior graph | Define node/edge semantics and expose activation and contribution traces |
| Evolution exploits the fitness function | Adversarial tests, multiple metrics, scenario variation, human review |
| NPCs know things they never learned | Separate world truth from individual memory and belief |
| Dialogue contradicts world state | Generate from structured facts, beliefs, and commitments |
| High CPU cost | Bounded VM; trigger deeper cognition selectively; profile before scaling |
| Personality becomes a morality score | Keep traits independent and allow context-dependent combinations |
| History grows without bound | Use retention, summaries, indexing, and archival policies while preserving causal references |
| Player input bypasses the agent model | Route parsed intent through the same action validation and decision pipeline |

## 15. Recommended reading and reference material

The resources below are grouped by what they contribute. Books and theoretical models should be treated as sources of ideas; not every psychological or developmental claim is an established scientific result.

### Creative coding and complex systems

1. **Daniel Shiffman — *The Nature of Code***  
   Free online book: https://natureofcode.com/  
   A hands-on introduction to vectors, forces, oscillation, particle systems, autonomous agents, cellular automata, fractals, evolutionary computing, and neural networks. Useful for learning how local rules produce complex behavior.

2. **Gary William Flake — *The Computational Beauty of Nature***  
   MIT Press: https://mitpress.mit.edu/  
   Connects computation with complex systems, emergence, artificial life, and natural phenomena. Useful for the conceptual foundations behind emergent simulation.

3. **Cinder Creative Coding Cookbook**  
   Packt publisher page: https://www.packtpub.com/en-us/product/cinder-creative-coding-cookbook-9781849518703  
   Practical C++ creative-coding examples, including interactive graphics and simulation-oriented work. It is framework-specific and older, so verify compatibility with current tooling.

4. **Mastering openFrameworks: Creative Coding Demystified**  
   Packt book information: https://subscription.packtpub.com/book/programming/9781849518048/pref07/pref07/preface  
   A C++ creative-coding resource with examples involving graphics, simulation, and interactive media. Useful for implementation ideas, though tied to openFrameworks.

### Evolutionary computation and procedural generation

5. **A. E. Eiben and J. E. Smith — *Introduction to Evolutionary Computing***  
   Springer: https://link.springer.com/  
   A textbook introduction to evolutionary algorithms, representations, selection, variation, and fitness design. Relevant to evolving behavior programs.

6. **Procedural Content Generation in Games**  
   Free online book: https://pcgbook.com/  
   Covers procedural content-generation approaches, including grammars, constructive methods, search-based generation, and evaluation. Relevant to generating world content and narrative situations.

### Game AI

7. **Mat Buckland — *Programming Game AI by Example***  
   Publisher: https://www.jblearning.com/  
   Practical C++ game-AI material, including state machines, steering, and decision-making. Useful for the first hand-authored HFSM/decision-tree prototype.

8. **Dwarf Fortress**  
   Official site: https://www.bay12games.com/dwarves/  
   A reference point for simulation-driven worlds, generated histories, agents, and stories emerging from events and relationships. Study the design ideas rather than assuming its internal implementation matches this proposed architecture.

9. **Cataclysm: Dark Days Ahead (CDDA)**  
   Project site: https://cataclysmdda.org/  
   A survival-simulation reference for an intended target environment. Useful for thinking about needs, world events, NPC behavior, and integration constraints.

10. **LLM Fortress**  
    Repository: https://github.com/kttalley/llm-fortress  
    A comparative project exploring simulation, agent personality, relationships, behavior traces, and AI-assisted dialogue. Its architecture differs from the proposed PEG/HFSM/bytecode design, but may offer useful comparison points.

### Personality and value systems

11. **Kaufman et al. — “The Light vs. Dark Triad of Personality”**  
    Open-access paper: https://pmc.ncbi.nlm.nih.gov/articles/PMC6423069/  
    Introduces the Light Triad (Kantianism, Humanism, Faith in Humanity) and discusses how it relates to the Dark Triad. Important caution: the Light Triad is not a perfect inverse, and the Dark Tetrad adds sadism.

12. **Don Edward Beck and Christopher C. Cowan — *Spiral Dynamics***  
    Publisher/book information should be checked through current booksellers or library catalogs; an introductory overview is available through the Spiral Dynamics literature and training ecosystem.  
    Provides the color-coded value-system model used here as a design inspiration. Its developmental claims have contested empirical status; use the colors as a creative vocabulary rather than validated agent classes.

13. **Ken Wilber — *Integral Psychology***  
    Publisher/book information: https://www.shambhala.com/  
    A broader integral framework that discusses developmental lines and stages, including color-coded models. Relevant if exploring how values, cognition, and other capacities could be represented as distinct dimensions.

14. **David R. Hawkins — consciousness-scale writings**  
    Publisher: https://www.hayhouse.com/  
    An alternative popular framework for ranked states of consciousness. Its measurement claims should be treated critically and not as an established scientific scale. Included as a possible source of the color/level idea, not as a recommended scientific foundation.

### Parsing Expression Grammars

15. **Bryan Ford — “Parsing Expression Grammars: A Recognition-Based Syntactic Foundation”**  
    Paper: https://bford.info/pub/lang/peg/  
    The foundational PEG paper. Useful for understanding PEG semantics and designing a parser for structured player input or dialogue syntax.

## 16. Open design questions

Resolve these experimentally rather than prematurely:

1. Is the weighted graph a general directed graph, a ring, or a graph with cyclic substructures?
2. Does the graph score candidate actions, activate intermediate concepts, or control transitions?
3. Does the HFSM choose candidate actions, or does it only establish the current behavioral domain?
4. Does bytecode choose actions, score them, or generate parameters for a separately validated action?
5. Which traits are fixed per character, which change through experience, and which can evolve across generations?
6. Are cognitive levels fixed capabilities, dynamically activated modes, or evolvable capacities?
7. How are memories compressed, forgotten, contradicted, or revised?
8. How does an agent distinguish direct observation, testimony, rumor, and inference?
9. How should romance, attraction, friendship, loyalty, and trust be represented without collapsing them into one score?
10. Which fitness objectives are hard constraints, which are soft preferences, and which are diversity measures?
11. How should the parser handle ambiguity, unsupported intentions, deception, and malformed input?
12. What event and relationship data should be persisted, and what can be derived or cached?

## 17. Working design summary

The proposed system is a **simulation-driven, evolution-capable agent framework**:

- Personality and value orientations bias interpretation and behavior.
- Cognitive capabilities determine how agents process information and when deeper reasoning is used.
- HFSMs organize behavioral domains.
- Decision trees and evolved bytecode evaluate contextual choices.
- PEGs handle structured language input and dialogue realization.
- Historical events record what happened.
- Agent-specific memories and beliefs represent what individuals know or think happened.
- Directed relationship edges record multidimensional attitudes toward other agents.
- Actions change the world, create events, and feed back into memory, relationships, and future behavior.
- Evolution optimizes strategies within bounded, observable, repeatable simulations.

The central design principle is to keep these mechanisms distinct but connected. Their interactions—not a single all-powerful AI algorithm—are the intended source of complex, emergent behavior.
