---
id: F-WOOD-8
title: Test fit and exploded build order
status: active
version: 0.2.0
rev: 0
page: FEAT.WOOD
slot: features
order: 8
source: [SRC-15#p6, SRC-15#p11, SRC-15#p19, SRC-16#p20, SRC-26#p14]
requires: [F-WOOD-3]
hash: ad02100fdf92
---

G1: A gap or a clash found in the shop costs a sheet of plywood; on screen it costs nothing.
C1: Must: the parts are checked for gaps in their joints and for overlaps, with sizes (WW-4).
C2: Must: the build order can be stepped through in an exploded view (WW-4).
AC1: A bookshelf with a shelf 1/16 in too short reports that gap at that joint, and repairing it clears the report (UC-1) (SRC-16#p20, UC-11 branch).
AC2: Two parts that occupy the same space are reported with the size of the overlap (UC-1) (SRC-15#p11, UC-11 step 5).
AC3: A joint as designed, dry and without gaps, gives no report (UC-1).
AC4: The exploded view shows the parts coming together one step at a time, in an order the member can change (UC-2) (SRC-15#p11, UC-11 step 5).
N1: Checking bought hardware and moving parts in an assembly belongs to F-ASM-3 and F-MOT-2.
<!-- file: prose.md -->
**Problem.** Parts that look right on screen can be a sixteenth short, and glue does not wait while you work out which side goes on first.

**Change.** Test fit looks at every joint and every pair of parts and reports gaps and overlaps with their size and place. It runs by itself after each joint, and offers to fix what it finds. The exploded view plays the build order step by step, so the member can try the glue-up before opening the bottle.
<!-- file: usecases/UC-1.md -->
---
id: UC-1
title: Check that the joints fit
---

**Actor:** a woodworker before cutting. **Precondition:** at least two parts are joined.

**Goal:** find gaps and clashes while they are free to fix.

**Outcome:** a clean report, or a list of places with sizes.
<!-- file: usecases/UC-2.md -->
---
id: UC-2
title: Rehearse the build
---

**Actor:** the same woodworker. **Precondition:** the parts are joined.

**Goal:** know the order in which parts go together.

**Outcome:** an order that can be played, changed and printed.
