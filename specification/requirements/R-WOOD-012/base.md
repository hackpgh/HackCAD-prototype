---
id: R-WOOD-012
title: Build order in an exploded view
status: active
version: 0.2.0
rev: 0
page: REQ.WOOD
slot: reqs
order: 12
source: [F-WOOD-8.C2, F-WOOD-8.AC4]
constrained_by: [A-WOOD-1, A-DOC-1, A-REND-1, A-UI-1]
design: [SCR-WOOD-04.E3, SCR-WOOD-04.E4, SCR-WOOD-04.E5, SCR-WOOD-04.S3, SCR-WOOD-04.I3, SCR-WOOD-04.A1]
requires: [R-WOOD-005]
hash: 3b02b1fea756
pins: [specification@0.20.9]
---

C1: A-WOOD-1 MUST propose a build order that begins with the part that has the most joints and adds one part per step, each joined to a part already placed, in the order the joints were made.
C2: A-WOOD-1 MUST move each part away along the direction in which its joint comes apart, by half of the model's longest side at full explosion, and further for parts added later along the same direction so that none overlap.
C3: A-DOC-1 MUST store a changed order in the document, drop deleted parts from it, and add new parts at the end.
C4: A-WOOD-1 MUST warn about an order in which a part cannot be moved in because parts already placed block its direction, naming them.
C5: A-REND-1 MUST play the order at 1 s per step, and jump from step to step without movement when the system asks for reduced motion.
C6: A-UI-1 MUST offer the slider, Play, the numbered list with dragging, and the arrow keys for single steps, and change no part's position in the model.
V1: A bookshelf plays in a possible order, an impossible one is reported, and the model is unchanged.
<!-- file: TC-1.md -->
---
id: TC-1
title: A bookshelf
verifies: [C1, C2]
---

GoogleTest.

**Given** two sides 36 in high with three shelves in dadoes, joints made left side first, from the bottom up,
**when** the order is proposed and the view fully exploded,
**then** step 1 is the left side, then the three shelves from the bottom, then the right side; shelves move along their length, and no two parts overlap.
<!-- file: TC-2.md -->
---
id: TC-2
title: Own order and a blocked part
verifies: [C3, C4]
---

GoogleTest.

**Given** a drawer bottom held in grooves on all four sides of its box,
**when** the order places the four sides first and the bottom last, and the project is saved and reopened,
**then** the order is kept and a warning names the sides that block the bottom; with the bottom before the last side there is no warning.
<!-- file: TC-3.md -->
---
id: TC-3
title: Playing it
verifies: [C5, C6]
---

Qt Test.

**Given** the bookshelf,
**when** the test presses Space, waits for the end, steps back with the left arrow, and repeats with reduced motion on,
**then** five steps took 5 s ± 0.5, the list marked each step, reduced motion shows no in-between positions, and all parts are where they were.
<!-- file: prose.md -->
**Requirement.** The exploded view pulls the parts apart along the directions in which their joints come apart, and plays them back together one at a time. It starts with the part that has the most joints and adds neighbours in the order the joints were made. The member can drag the list into another order, which is kept in the project. If a part could not be put in because others already block its way, HackCAD says which ones. A slider goes from together to apart; Space plays, a second per step; the arrow keys step. With reduced motion turned on in the system, steps change without movement. None of this moves the parts in the model.

**Rationale.** Members rehearse the glue-up (SRC-15#p6). The rule for the first order and the distances are assumed.

**Verification.** GoogleTest for the order and directions, Qt Test for the controls.
