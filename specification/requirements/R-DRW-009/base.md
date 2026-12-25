---
id: R-DRW-009
title: Hole and thread callouts
status: active
version: 0.2.0
rev: 0
page: REQ.DRW
slot: reqs
order: 9
source: [F-DRW-3.C3, F-DRW-3.AC2, F-DRW-3.AC3]
constrained_by: [A-DRW-1, M-DRW-1]
design: [SCR-DRAW-01.E4]
requires: [R-DRW-004]
hash: 3229f2d5b45e
---

C1: A-DRW-1 MUST write the callout of a hole from its hole feature: count, diameter or thread, depth, then the second line for a counterbore or countersink.
C2: A-DRW-1 MUST use the symbols ⌀ diameter, ↧ depth, ⌴ counterbore and ⌵ countersink, and embed them in the sheet's font.
C3: A-DRW-1 MUST name metric threads as M5×0.8, and inch threads as 1/4-20 UNC or 1/4-28 UNF, followed by the thread's depth.
C4: A-DRW-1 MUST draw the thread itself in the simplified way: a thin circle of three quarters at the major diameter from above, and thin lines along the thread from the side.
C5: A-DRW-1 MUST join equal holes of one pattern or one feature into a single callout with a count, 4X.
V1: The text and drawing of each hole type match the expected callout, and change with the hole.
<!-- file: TC-1.md -->
---
id: TC-1
title: Text of each hole type
verifies: [C1, C2, C3, C5]
---

GoogleTest.

**Given** holes as in the examples above, with the pilot and head of the countersink given as 0.19 in and 0.385 in,
**when** their callouts are made,
**then** the texts are exactly those in the table, the last one in a three-decimal inch document.
<!-- file: TC-2.md -->
---
id: TC-2
title: Callouts follow the hole
verifies: [C1, C5]
---

GoogleTest.

**Given** a pattern of four M5 holes 10 deep with the callout `4X M5×0.8 ↧10`,
**when** the pattern becomes 6 holes of M6, 12 deep,
**then** the callout reads `6X M6×1 ↧12`.
<!-- file: TC-3.md -->
---
id: TC-3
title: Threads are drawn simplified
verifies: [C4]
---

GoogleTest.

**Given** an M5 tapped hole 10 deep,
**when** top view and section are drawn,
**then** the top view has a full circle at the drill diameter and a 270° ± 5° thin arc at Ø5, and the section has two thin lines 10 long, 5 apart.
<!-- file: prose.md -->
**Requirement.** A callout is written from the hole itself, so it cannot be mistyped. Examples:

| Hole | Callout |
|---|---|
| Four plain through holes of 6 mm | `4X ⌀6 THRU` |
| Tapped M5, 10 deep | `M5×0.8 ↧10` |
| 1/4-20 through | `1/4-20 UNC THRU` |
| ⌀6.6 with a ⌀11 counterbore 6 deep | `⌀6.6 THRU` then `⌴⌀11 ↧6` |
| ⌀0.190 in with an 82° countersink for a #10 flat head | `⌀0.190 THRU` then `⌵⌀0.385 × 82°` |

Equal holes share one callout with a count. Threads are drawn the simplified way: a thin three-quarter circle from above and thin lines from the side. The symbols ⌀ ↧ ⌴ ⌵ travel inside the exported file, so they print anywhere.

**Rationale.** Machinists read these without a legend. The notation is that of ASME Y14.5 and ISO 6410 for threads.

**Verification.** GoogleTest compares text; a capture covers the symbols.
