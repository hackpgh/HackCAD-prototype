---
id: R-FEAT-029
title: Engrave scales and the router-table fence scale
status: active
version: 0.2.0
rev: 0
page: REQ.FEAT
slot: reqs
order: 29
requires: [R-FEAT-028]
source: [F-FEAT-11.AC4, F-FEAT-11.C3, F-FEAT-11.C4]
constrained_by: [A-EVAL-1, A-UI-1, M-FEAT-1]
design: [SCR-MODEL-14.E6, SCR-MODEL-14.E7, SCR-MODEL-14.E8]
hash: 9cd5c5d0ed54
pins: [specification@0.21.3]
---

C1: A-EVAL-1 MUST make a scale from a zero point, a direction, a length, a tick spacing and a number spacing, with a tick at zero and at every spacing up to and including the length.
C2: A-EVAL-1 MUST place each tick from the zero point directly, so that errors do not add up, within 0.001 mm.
C3: A-EVAL-1 MUST make ticks at whole numbers longer than half ones and those longer than the rest, and place the numbers beside the long ticks.
C4: A-EVAL-1 MUST make the fence scale as two rules from front to back, one at each end of the fence, 7 1/2 in long, with a tick every 1/4 in, a number every inch and 0.02 in deep.
C5: A-EVAL-1 MUST put the fence scale's zero at the centre of the clicked bit opening and its numbers upright for a reader at the front, and follow the opening when it moves.
C6: A-EVAL-1 MUST add a left-right rule only when it is switched on.
V1: The ticks of the router table are measured from the bit.
<!-- file: TC-1.md -->
---
id: TC-1
title: Fence scale
verifies: [C1, C2, C4, C5]
---

GoogleTest.

**Given** the router table top with a bit opening.

**When** Fence scale is chosen and the opening clicked; then the opening is moved by 1 in to the back.

**Then** there are two rules with 31 ticks and the numbers 0 to 7 each; the tick for 7 1/2 lies 190.500 mm (± 0.001) behind the bit centre; the depth is 0.508 mm; tops of the numbers point to the back; everything moves by 1 in.
<!-- file: TC-2.md -->
---
id: TC-2
title: Metric scale and left-right rule
verifies: [C3, C6]
---

GoogleTest.

**Given** a 300 mm bar and the router table.

**When** a 300 mm scale with ticks every 1 mm and numbers every 10 mm is made; Left-right rule is switched on and off.

**Then** there are 301 ticks and 31 numbers; ticks at 10 mm are longer than those at 5, and these longer than the others; the rule appears and disappears.
<!-- file: prose.md -->
**Requirement.** A scale is made from a zero point, a direction, a length, a distance between ticks and one between numbers. Whole units have the longest ticks, halves shorter ones, the rest the shortest. Every tick is placed from zero, so small errors do not add up. The Fence scale preset for router tables is ready to use: the member clicks the bit opening and gets two rules from front to back, one at each end of the fence. They are 7 1/2 in long with a tick every 1/4 in, a number every inch and 0.02 in deep. Zero is the centre of the bit, and the numbers are upright for someone standing at the front. A rule from left to right can be added. The scales follow the opening when it is moved.

**Rationale.** Members built this scale in the wrong direction, so that it showed nothing useful (UF-31 in SRC-18#p34, SRC-20#p12).

**Verification.** Positions of ticks and the reading direction.
