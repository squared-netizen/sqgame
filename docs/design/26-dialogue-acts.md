# 26. Dialogue acts and PEG text

Status: accepted 2026-12-22 (group acceptance, see README). Review entry 26 in the plan's Sprint 1.

Talk as acts: agents choose what to communicate (ask, promise, threaten,
refuse, warn, deceive, apologise), grammars turn the act into words in the
speaker's style, and the player's typed text is parsed into the same acts.

## 1. Jesse's vision

> Agents get a few dialog options based on their personality and the
> situation. but if the agent or the player doesnt like the options or
> would rather cut their own path they get a "type your own answer" text
> edit on the bottom. I was thinking about using shaded tab like
> completion so the box isnt completely mysterious. adding a little
> discoverability, but it can be turned off by the campaign writer for
> specific game styles. so you have to figure it out. Howwver. we need
> standars verbs like cdda uses. (Sprint 11 note)

His agent notes: player text parsed by a PEG into intent; an agent picks
an act; a PEG grammar realises it in that speaker's style; the parser
identifies intent and never decides what the character believes or does.

## 2. What exists

**Interactive fiction parsers** (Inform, general knowledge): verb-noun
grammars, loved for freedom and hated for "guess the verb", which is the
problem Jesse's shaded completion answers. **Façade and Versu** (general
knowledge): natural-language input mapped to a small set of discourse
acts, praised for ambition, criticised when misreads broke scenes.
**sqedit's PEG engine** (the plan): grammars for C, C++, INI and JSON
already; entry 26 decides whether it moves into squared.

## 3. Responsibilities

The act vocabulary (fixed in the engine, like verbs, 29); generating a few
options from the agent model (21) for the player; parsing typed text into
acts with completion; realising acts as text through grammars that vary
with personality, relationship and knowledge; the campaign switch for
completion.

Concealed failure (Jesse, 2026-12-22): for skills whose definition hides
failure, such as interrogation, the player gets a result, not a score;
a failed interrogation produces an answer that may be false, with no sign
that the check failed.

It must never let the parser decide the outcome, or let an agent say what
it cannot know (23).

## 4. Data

```text
DialogueAct  kind, speaker, listener, topic (entity, event, item),
             content (claim, condition, offer), stance
Grammar      PEG rules per universe; style variables from the speaker
Completion   the grammar's next valid words, ranked by the situation
```

## 5. Inputs and outputs

Takes acts from 21 and text from the HUD; gives acts to 21 and 23 and text
to the log (18).

## 6. Equivalence classes and transitions

Parse result: understood (one act), ambiguous (ask which), unsupported
(an act the engine lacks, said in character), malformed. Act outcome:
accepted, refused, countered.

## 7. Boundaries

21 chooses and judges acts; 23 carries what is said into beliefs; 24
changes ties from evidence; 12 holds authored lines.

## 8. How the editor controls it

Grammars and word lists are edited in the Code editor with sqedit's PEG
tooling; the debug console shows the parse tree and chosen act.

## 9. Tests that prove it

Each act kind parses from a set of sample sentences; ambiguous input asks;
the same act realised by two speakers with different traits gives
different words; completion offers only words the grammar accepts.

## 10. Proposal

Acts before prose, a fixed act vocabulary, sqedit's PEG engine moved into
squared, completion on by default and switchable per campaign.

## 11. Open questions

1. Settled in part 2026-12-22. Asked whether the PEG engine moves into
   squared, is copied into sqgame, or is written new, Jesse answered:
   "Move it into squared, or have squared vender the repo. We can build
   ontop of it if needed." Read "vender" as vendor. So squared holds the
   engine and sqgame builds on it. Asked to move it or vendor sqedit's
   copy, he picked "Move it" (the option's label): the engine's code
   moves into squared, and sqedit and sqgame both use it from there.

## 12. End goal and extension options

Needed as above. Extension: universes add grammars and word lists; more
act kinds are engine changes.

## Sources

- Jesse's agent notes, section 9, and his Sprint 11 note in the plan.
- Inform, Façade and Versu: general knowledge.
