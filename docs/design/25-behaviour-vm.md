# 25. The behaviour VM and evolution

Status: accepted 2026-12-22 (group acceptance, see README). Review entry 25 in the plan's Sprint 1.

A small, bounded bytecode machine that could score or parameterise an
agent's candidate acts cheaply, with programs trained offline. Jesse
called it "not a hard option but was an idea about how to efficiently
implement a mind" (Sprint 10 note).

## 1. Jesse's vision

His agent notes: evolved bytecode with a small, versioned instruction set,
instruction and memory limits, no host access, traces; evolution judged in
tiers (validity, consistency with the agent, goals, social results,
adaptation, diversity). Replay is set aside (2026-12-20), so seeds are a
testing aid, not a goal.

## 2. What exists

Genetic programming and evolved controllers (general knowledge): proven in
research, rare in shipped games because evolved programs are hard to read
and tune. Utility AI (21) does the same scoring by hand-written curves.
squared has no VM today; Lua is in squared's sandbox for small hooks.

## 3. Responsibilities

If accepted: the instruction set, a validator, the interpreter with
per-turn instruction limits, traces, and the offline training harness run
from sqIDE against saved scenarios. Programs ship as universe data.

It must never commit an act (21's action interface does) or touch the
host.

## 4. Data

Program (version, bytecode, constants), limits per tier, trace (the
instructions run and the values that decided).

## 5. Inputs and outputs

Takes a candidate list and the agent's signals from 21; returns scores or
parameters; writes traces for 19.

## 6. Equivalence classes and transitions

Program state: invalid, valid, trained, shipped. Run result: finished,
cut off at the limit (falls back to the default scorer).

## 7. Boundaries

21 owns decisions; this is one optional scorer inside a domain.

## 8. How the editor controls it

Training runs started from sqIDE; programs inspected with traces.

## 9. Tests that prove it

The validator rejects malformed programs; no program exceeds its limit;
a cut-off falls back cleanly; a trained program beats the default scorer
on its scenario set.

## 10. Proposal

Keep it as the plan has it: optional, after the hand-written controller
(21) works, decided by a Sprint 10 experiment against utility scoring.

## 11. Open questions

None now; it waits for Sprint 10.

## 12. End goal and extension options

If accepted: as above. Otherwise the controller's utility scoring stands.

## Sources

- Jesse's agent notes, sections 7 and 8.
