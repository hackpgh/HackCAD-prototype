---
id: R-ELEC-012
title: Route assist
status: active
version: 0.2.0
rev: 0
page: REQ.ELEC
slot: reqs
order: 12
source: [F-ELEC-2.C4, F-ELEC-2.AC4, SRC-15#p28, SRC-19#p10]
requires: [R-ELEC-010]
constrained_by: [A-ELEC-2, A-UI-1]
design: [SCR-ELEC-02.E7, SCR-ELEC-02.S4, SCR-ELEC-02.I5, UXR-ELEC-003]
hash: 984fa0c73bfe
pins: [specification@0.21.4]
---

C1: A-ELEC-2 MUST route every open connection of one chosen net on the board's copper layers at the board's rules, on a grid of 0.1 mm or finer.
C2: A-ELEC-2 MUST push unlocked traces of other nets aside where that makes room, keeping them connected and within the rules.
C3: A-ELEC-2 MUST NOT move parts, pads, vias placed by hand or locked traces.
C4: A-ELEC-2 MUST use vias only on two-layer boards and prefer a path without them when it is at most 1.5 times as long.
C5: A-ELEC-2 MUST leave the board unchanged and return the nets in the way when it cannot route a connection of the chosen net.
C6: A-ELEC-2 MUST return the same result for the same board and the same net.
C7: A-ELEC-2 MUST finish one net of a 220 × 88 mm two-layer board with 22 connections within 1 s, and stop within 100 ms when cancelled.
C8: A-UI-1 MUST add the result as one undo step with unlocked traces, or name the nets in the way and offer Make jumper.
V1: Assisting a net between two traces 1.2 mm apart pushes them apart and leaves 0 design errors.
<!-- file: TC-1.md -->
---
id: TC-1
title: Push aside, and stay away from locked traces
verifies: [C1, C2, C3, C6]
---

GoogleTest.
Given a one-layer board at 0.6 / 0.4 mm with two unlocked parallel traces whose centres are 1.2 mm apart and a net that must pass between them, when it is assisted, then it is routed, each trace has moved, the design check has 0 errors, and a second run on the original board gives an identical result.
Given the same board with one of the traces locked, then the locked trace has not moved and only the other one has.
<!-- file: TC-2.md -->
---
id: TC-2
title: No path, and vias
verifies: [C4, C5]
---

GoogleTest.
Given a one-layer board where a locked trace of net GND from edge to edge separates two pads of net SDA, when SDA is assisted, then the result names GND and the board is byte-identical to before.
Given the same board with two layers, then SDA is routed with two vias.
Given a two-layer board with a path on the same side that is 1.4 times the shortest, then no via is used.
<!-- file: TC-3.md -->
---
id: TC-3
title: Speed and cancel
verifies: [C7]
---

GoogleTest.
Given a generated 220 × 88 mm two-layer board with 22 connections of which 21 are routed, when the last net is assisted, then it takes under 1 s (release build, median of 10); when cancel is requested during a run, then it returns within 100 ms with no change.
<!-- file: TC-4.md -->
---
id: TC-4
title: Assist on screen (S6 step 7)
verifies: [C8]
---

Qt Test.
Given the handheld controller board with 22 airwires, when each net is selected and Assist is clicked, then the result line ends at "0 errors · 0 unrouted", and one undo brings back the airwires of the last net only.
Given a net without a path, then the hint bar names the nets in the way and Make jumper is offered.
<!-- file: prose.md -->
**Requirement.** The member picks a net and presses Assist. HackCAD routes that one net at the board's rules. If traces of other nets are in the way, it pushes them aside as long as they stay connected and keep their clearance. It never moves parts, hand-placed vias or locked traces.

On a two-layer board it may change sides through a via, but it prefers a path without one unless that is more than 1.5 times as long. The same board and net always give the same result. One net on a board like the handheld's (220 × 88 mm, 22 connections) takes at most 1 s and can be cancelled.

If there is no path, the board stays exactly as it was and the message names the nets in the way, with Make jumper as the next step. A successful route is one undo step, and its bends can be moved afterwards.

**Rationale.** Routing 22 connections by hand was rated a high-severity problem for novices (UF-56, SRC-19#p27). The same push-aside routine is used later for live traces. The grid, the 1.5 factor and the times are assumed.

**Verification.** Core tests route through a narrow gap, against a locked wall, and time a generated board. A shell test does step 7 of the handheld tutorial.
