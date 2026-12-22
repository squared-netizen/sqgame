# 23. Memories, beliefs and how news spreads

Status: accepted 2026-12-22 (group acceptance, see README). Review entry 23 in the plan's Sprint 1.

What each agent saw, heard, was told or worked out; what they believe,
rightly or wrongly; and how news travels from person to person and, out of
the bubble, as rumours.

## 1. Jesse's vision

His agent notes: memories and beliefs kept apart from world history; an
agent may have witnessed, heard a rumour, read a record, inferred, forgotten
or formed a false belief; dialogue can transmit, distort, conceal or create
knowledge. Open question 8 of his notes: how an agent tells direct
observation from testimony, rumour and inference.

## 2. What exists

**Dwarf Fortress:** news and rumours reach the fortress through visitors
and the liaison. **S.T.A.L.K.E.R.:** news generated when a character sees
an event or its results. **Talk of the Town** (James Ryan): characters
hold beliefs about each other that spread, mutate and decay as they talk,
the best-known research model of gossip in a simulated town (general
knowledge; not read for this note).

## 3. Responsibilities

Per agent: memories (references to events with how they were learned and
how sure), beliefs (claims about entities that may be false), forgetting
and compression by capacity tier (21), and spreading: when agents talk,
which beliefs pass, with what distortion. Out of the bubble: rumours as
aggregate news that reach places over time (28, 31).

It must never read the world's truth for an agent's choices where a
belief should be used.

## 4. Data

```text
Memory    event id, source (saw, heard from, read, inferred), certainty,
          salience, turn learned
Belief    subject, claim, certainty, sources (memories)
Rumour    claim, origin place, spread, distortion, age
```

## 5. Inputs and outputs

Takes what 14 says an agent saw and heard, and what 26 passes in talk;
gives the agent model (21) beliefs and memories; gives 24 the evidence an
agent holds.

## 6. Equivalence classes and transitions

Source: witnessed, told, rumoured, read, inferred. Certainty bands.
Memory state: fresh, fading, compressed, forgotten. Transitions by time,
salience and capacity.

## 7. Boundaries

22 holds the truth; this holds perspectives; 24 changes ties from them;
26 carries them in talk; 31 surfaces drama results as rumours.

## 8. How the editor controls it

The agent inspector lists an agent's memories and beliefs with sources;
the debug console can plant a belief or a rumour.

## 9. Tests that prove it

An agent who did not witness an event does not remember it as witnessed;
a false belief drives behaviour (see 21's test); memories stay within the
tier's budget; a rumour reaches a town at the rate its rule says.

## 10. Proposal

Memories as references to history with source and certainty, beliefs as
claims with sources, compression by tier, rumours as aggregates out of the
bubble.

## 11. Open questions

None for Jesse beyond those already in the plan.

## 12. End goal and extension options

Needed as above. Extension: deception (an agent planting a false belief
on purpose) as a dialogue act.

## Sources

- Jesse's agent notes, sections 10 and 16.
- [Inside the AI of S.T.A.L.K.E.R. (Game Developer interview)](https://www.gamedeveloper.com/game-platforms/interview-inside-the-ai-of-i-s-t-a-l-k-e-r-i-).
- Talk of the Town: general knowledge.
