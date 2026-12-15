---
id: R-SKT-004
title: A 200-entity sketch solves within one frame
status: active
version: 0.2.0
rev: 0
page: REQ.SKT
slot: reqs
order: 4
source: [F-SKT-3.C3, F-SKT-2.C3]
constrained_by: [A-BLD-1, A-SOLV-1]
requires: [R-SKT-003]
hash: 3aa9e6d1b64b
---

C1: A-SOLV-1 MUST complete a drag step of a 200-entity sketch in under 16 ms at the 95th percentile on the hardware floor.
C2: A-BLD-1 MUST fail the build when the sketch benchmark's median is more than 10% slower than its recorded baseline.
V1: The benchmark prints its median and 95th percentile and compares them with the budget and the baseline.
<!-- file: TC-1.md -->
---
id: TC-1
title: Solve time for 200 entities
verifies: [C1]
---

Framework: GoogleTest.

**Given** the fixture `sketch-200`, with 200 entities and 320 constraints, 12 of its degrees of freedom open.

**When** a point is dragged through 300 steps of 1 mm.

**Then** the 95th percentile of the step time is under 16 ms on the CI reference runner.
<!-- file: TC-2.md -->
---
id: TC-2
title: A slower solver fails CI
verifies: [C2]
---

Framework: GoogleTest.

**Given** a baseline file with a median of 8.0 ms.

**When** the comparison script reads a run with a median of 8.9 ms, and then one with 8.7 ms.

**Then** the first exits with an error naming the benchmark and +11%; the second passes.
<!-- file: TC-M1.md -->
---
id: TC-M1
title: Dragging feels immediate on the floor hardware
verifies: [C1]
---

Manual check at HackPGH.

**Given** the oldest supported HackPGH lab computer with the `sketch-200` project open.

**When** a member drags a corner of the outline around for 10 seconds.

**Then** the outline stays under the cursor with no visible lag, and the frame counter stays at or above 60 fps.
<!-- file: prose.md -->
**Requirement.** Dragging in a sketch with 200 entities takes less than 16 ms per step, so it keeps up with a 60 fps screen. This holds on the slowest supported computer: 8 GB of memory, integrated graphics, about five years old. It is measured as the 95th percentile of the steps (the percentile is assumed; the source says "under 16 ms"). A benchmark runs in CI, and a change that makes it more than 10% slower fails the build.

**Rationale.** SRC-15's performance table sets the 16 ms, and SRC-29 sets the 10% rule. A sketch that lags behind the mouse feels broken to a newcomer.

**Verification.** The benchmark prints its median and 95th percentile and compares them with the budget and the baseline.

- TC-1 (GoogleTest): Solve time for 200 entities.
- TC-2 (GoogleTest): A slower solver fails CI.
- TC-M1 (manual): Dragging feels immediate on the floor hardware.
