# Verbs notes

Jesse's notes on the verbs spec, word for word, then what we took from
them. Spec: [../specs/verbs.md](../specs/verbs.md).

## 2026-12-23, 10:06 PM

> no bumping. I disliked that mechanic in cdda. ir got me in trouble
> serval time. All actions are deliberate with the exception of movement.
> A move or bump onto a stairwell should move the one up or down a
> stairwell, or door.
>
> An activity can incur the point debit, but it should be able to be
> canceled like cdda.
>
> An act has an AP cost whether successful or not. the action economy
> determines what can be done per turn.
>
> Also the 'x' ans 'X' commands in cdda. x being inspect X being look
> around cornners. I loved these commands. Great ideas. Getting an
> explanation about what something is, is extremely useful. A sprite of a
> creature is only so descriptive. Plus they leave room for some fun.

## What we took

- No bump-to-act: moving into a hostile, a seat or a neutral being is
  blocked; attacks and boarding are their own deliberate acts.
- Moving onto stairs takes the stairs, and crossing grids through an
  opening is movement.
- "or door": answered "Only open doorways" (10:09 PM). A move walks
  through an open doorway; a closed door blocks until opened on purpose.
- Every act that runs costs its points, success or failure. An act whose
  check refuses it never runs, so it costs nothing (ours).
- Activities that run past a turn are cancellable, as in CDDA.
- Debt: answered "Only activities" (10:10 PM). A short act needs its full
  cost now; an act costing more than a whole budget counts as an activity
  (ours).
- `inspect` ('x') and `peek` ('X') verbs added.
