---
title: Joinery
---

# Joinery

How two parts of wood get a joint that changes both, as the code on `main` is built (#76). It implements R-WOOD-005 (dado, rabbet, box joint),
R-WOOD-006 (mortise and tenon, dowels, pocket holes) and, but for the cut list, R-WOOD-007 (parts that got longer), on the screen SCR-WOOD-03. The
step is one of the features of M-FEAT-1 that A-EVAL-1 works out. Parts of the right thickness come from
[Cutting parts from stock](stock-cuts.md).

## What a member can do

1. **Select two parts that touch**, one of them with an end or an edge, and choose **Joinery** in the toolbar or in the search. Without a selection the
   tool asks for two clicks.
2. **Pick the joint.** Six cards show the kinds; one that does not fit is grey and says why. In the view, orange shows the wood that a part gains
   and dashed lines what is cut out. "Swap" exchanges the parts.
3. **Change the sizes**, if needed. Each field takes a formula.
4. **Tick "Apply to all 8 places like this"** for a frame, and press Enter or OK. One Undo removes them all.
5. **See which parts got longer.** The panel says "8 joints · 4 parts got longer", and each of those parts is marked in the view with a note such as
   "+1 in tenon, 2 ends", until the next click or tool.

A joint opened again in the history shows the same panel; a change can go to all joints that were made with it.

| Joint | Starts with | Second part |
|---|---|---|
| Dado | A groove 1/4 in deep, as wide as the other part is thick | Gets longer by the depth |
| Rabbet | A step at the end, half the thickness deep | Gets longer to fill it |
| Box joint | The largest odd number of equal fingers that are not narrower than the thinner part is thick | Gets longer by the fingers |
| Mortise and tenon | A tenon a third of the thickness, 1 in long, shoulders 1/4 in | Gets longer by the tenon |
| Dowels | 3/8 in holes, 1 in deep in both, 1 in from the edges, at most 6 in apart | Keeps its length |
| Pocket holes | At 15°, spaced as dowels, with a screw for the thickness | Keeps its length; the screws are a bought body |

In a part that is too thin for them, the depth of a dado and of a dowel hole and the length of a tenon start smaller. A size that somebody types is never changed without a
word: it is refused, with the wood that must remain (1/16 in under a groove, 1/8 in around a tenon or a hole).

## How the parts fit together

```mermaid
flowchart TD
  pick["two parts, the kind, sizes<br/><small>joint_mode, joint_panel</small>"] -->|"joint_preview, on another thread"| layout["where it goes and how large it is<br/><small>core/features/joint.cpp</small>"]
  layout --> ghost["ghost, sizes, reasons<br/><small>joint_ghost, joint_panel</small>"]
  pick -->|"add_joint, edit_joint"| step["step joint, one for each pair"]
  step --> halves["a half on each part, and the screws<br/><small>core/eval/model_joints.cpp</small>"]
  layout --> halves
  layout --> views["views joints and stock_cuts<br/><small>note, full length, hardware</small>"]
  views --> told["what got longer<br/><small>longer_parts</small>"]
```

| File | What it does |
|---|---|
| `src/core/features/joint.h` | Where two parts meet, the layout of each kind in boxes and round bars, the refusals |
| `src/core/eval/model_joints.h` | The step `joint`: one half on each part, and the body of the screws |
| `src/core/joints/joints.h` | The commands `add_joint` and `edit_joint`, the views `joints` and `joint_preview`, the search for pairs that are alike, the notes |
| `src/shell/joint_mode.h` | The tool: picking, asking the core, Enter |
| `src/shell/joint_panel.h` | The cards, the parts with "Swap", the sizes, the outcome |
| `src/shell/joint_ghost.h` | The ghost from the pieces of `joint_preview` |
| `src/shell/longer_parts.h` | The line and the notes after joints were made |

## Two parts that wait for each other

Each half of a joint is laid out from **both parts as they were before the joint**, as a lip on two bodies is, so neither half needs the other's
result. A frame makes this harder: every leg and every rail waits for a neighbour that is itself waiting. The evaluator therefore goes on with a
body as soon as the **step** it waits for is built, not only when the whole other body is (`Run::waits_` in `evaluator.cpp`). There is no ring, because
a step only names steps of features before its own.

The parts may lie in different parts of the project. The step then stands in the later one, and steps that are added to the earlier part afterwards are
computed before the joint.

## Words in the view

The sizes of the ghost and the notes such as "+1 in tenon" look for a free place on or beside their part: they keep off each other, the cards
over the view and a side panel that is open over a narrow window (`lyingOver` in `place_beside.h`, `addLabel` in `stock_cuts.h`). They are placed
again when a card appears, moves or closes.

## What is kept, and where

- **On the step:** the two bodies, the kind, the sizes that somebody set or that the joint started with, the gap, and `group`, the ID of the first joint made with it.
- **Not kept:** sizes that follow from a thickness, such as the width of a groove, the depth of a rabbet and the thickness of a tenon. A stock that is
  measured again changes the joint.
- **Worked out when read:** the notes and the full lengths. The view `joints` has every joint with its hardware (what, how many, length, diameter) and,
  under `parts`, the note and the length to cut of each part that got longer; `stock_cuts` has the same note beside the finished size. The cut list
  (#81) reads these and does not work them out again.

**Pairs that are alike** have the same stock, the same size of contact and meet in the same way, also mirrored. Pairs that are joined already are left
out. Every pair gets its own step, so one can be changed or removed alone.

## Where the numbers come from

| Value | Source, checked on 2026-12-26 | Result |
|---|---|---|
| Pocket holes at 15° | Wikipedia, "Pocket-hole joinery" | Confirmed as the usual angle |
| Tenon a third of the thickness | Wikipedia, "Mortise and tenon" | Confirmed as the common rule |
| Screws: 1 in for 1/2 in boards, 1 1/4 for 3/4, 1 1/2 up to 1 1/2, 2 1/2 for 1 1/2 | Kreg, manuals of the jigs 310, 520PRO and 720 | Confirmed; for boards a little under 1/2 in Kreg may want 3/4 in screws |
| Dowels 3/8 in | Dowelmax, purchasing guide | A common size |
| Depth of a dowel 1 in, 1 in from the edges, at most 6 in apart; dado 1/4 in; tenon 1 in with 1/4 in shoulders; 1/16 and 1/8 in of wood that must remain | None found | Assumed from shop practice |
| Pocket 3/8 in, its pilot hole 9/64 in, the drawn screw | None found | Assumed: compare them with the bit of your jig |

## Tests

`tests/core/joint_test.cpp` has a case for each test case of the requirements: volumes, lengths, contact without overlap, refusals, the table with eight
joints, mortises that meet, dowels in line, the angle of the pockets, a changed thickness, undo and saving. `tests/shell/viewport_joinery_test.cpp`
drives the tool with the mouse and with the keys alone, at 100 % and at 200 %. The screen is compared with its clauses in five states by
`tests/shell/screens/wood_joinery.cpp`.

## Joints that other tools make

The tools Cabinet and Drawers add their joints with the same step, so each can be opened and changed here
([Cabinets, drawers and panels from boards](cabinets.md)). What the panels of the four tools share is in `previewed_mode.h`.

## Known limits

- **No cut list yet** (#81). The note and the full length are ready in the views; so far the note is only shown in the view, after the joint is made.
- **Nothing moves a part.** Parts must be drawn where they meet; there is no command yet that moves or turns a body.
- **Straight ends only.** The end that goes in must be a plain rectangle, flat on a flat face. No mitres, no angled or round parts.
- **One joint for a pair**, and rounded mortises, as a router leaves them, are not drawn.
- **Mortises that meet** are a warning, not a refusal: shorten the tenons, or mitre their ends by hand.
- **A formula that comes to 0** is refused for the gap and the shoulder; a typed 0 is fine.
- **Parts that no longer fit after a change** are found by [Test fit](test-fit.md), which also repairs them; the joint itself only says that its parts do not meet.
- **Reasons stay in English.** Why a joint is refused, the warning and the notes on the parts are sentences the core finishes, so a translation of the
  window does not reach them yet (see [Languages and keys](languages-and-keys.md)).
- **Not tried in the shop:** nobody has made a joint from these sizes yet.
- **Clauses without an automated test** are queued as #375.

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2026-12-26 | The page: joints between two parts, and what got longer (#76) |
| 2 | 2026-12-27 | Joints made by Cabinet and Drawers (#77) |
| 3 | 2026-12-27 | What does not fit is found and repaired by Test fit (#78) |
| 4 | 2026-12-27 | Queued work named (audit, #371) |
| 5 | 2026-12-27 | The two joint commands finish in one function (refactor, #374) |
