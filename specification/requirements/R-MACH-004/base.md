---
id: R-MACH-004
title: Threads and tap drills
status: active
version: 0.2.0
rev: 0
page: REQ.MACH
slot: reqs
order: 4
source: [F-MACH-3.C1, F-MACH-3.C3, F-MACH-3.AC1, F-MACH-3.AC3, F-MACH-3.AC4]
constrained_by: [A-EVAL-1, A-LIB-1, A-UI-1, A-DRW-1]
design: [SCR-MACH-03.E1, SCR-MACH-03.E2, SCR-MACH-03.E3, SCR-MACH-03.E4, SCR-MACH-03.E5, SCR-MACH-03.S1, SCR-MACH-03.S2, SCR-MACH-03.I1, UXR-MACH-001, SCR-MACH-03.I2, SCR-MACH-03.A1]
requires: [R-DRW-008, R-DRW-009]
hash: 41b0b8edeb34
pins: [specification@0.21.3]
---

C1: A-LIB-1 MUST hold the threads M2, M2.5, M3, M4, M5, M6, M8, M10 and M12 coarse, UNC and UNF #4, #6, #8, #10, 1/4, 5/16, 3/8 and 1/2 in, each with major diameter, pitch, tap drill and the standard it comes from.
C2: A-EVAL-1 MUST drill a tapped hole at the tap drill's diameter, and for a blind hole three pitches deeper than the thread.
C3: A-EVAL-1 MUST store on the hole the thread's name, its depth and the drill, for the drawing and the CNC job.
C4: A-EVAL-1 MUST accept a drill size typed by the member between the thread's minor and major diameter, and mark it as their own.
C5: A-EVAL-1 MUST resize every hole of the feature when the thread changes, and keep a member's own drill size only when C4 allows it for the new thread, refusing the change otherwise.
C6: A-UI-1 MUST warn when the drill of a blind hole would leave less than 1 mm of material or break through, and offer a through hole.
C7: A-UI-1 MUST offer Metric first in millimetre documents and UNC first in inch documents.
C8: A-DRW-1 MUST list such a hole in the hole table and its callout by its thread.
V1: Threads give the check values' drills and depths, changes reach every hole, and the drawing names the thread.
<!-- file: TC-1.md -->
---
id: TC-1
title: Check values
verifies: [C1, C2]
---

GoogleTest.

**Given** the table above,
**when** a 10 mm (or 1/2 in) deep blind hole is made for each thread,
**then** pitch and drill match exactly, and the drilled depth is the thread's plus three pitches: 11.5 for M3, 12.4 for M5, and 0.65 in for 1/4-20.
<!-- file: TC-2.md -->
---
id: TC-2
title: Changing the thread
verifies: [C3, C4, C5]
---

GoogleTest.

**Given** four M5 holes in one feature, and one M5 hole with its own drill of 4.3,
**when** both become M6,
**then** the four have 5.0 mm drills and the thread name M6×1; the other change is refused, because 4.3 is smaller than M6's minor diameter, and that hole stays M5.
<!-- file: TC-3.md -->
---
id: TC-3
title: Warning and order
verifies: [C6, C7]
---

Qt Test.

**Given** a plate 12 mm thick in a millimetre document, and an inch document,
**when** Tapped M5, 10 deep, is chosen in the first and the tool opened in the second,
**then** the warning "The drill comes out the other side" offers a through hole, and the second starts with UNC.
<!-- file: TC-4.md -->
---
id: TC-4
title: On the drawing
verifies: [C8]
---

GoogleTest.

**Given** a 20 mm plate with one M5 hole, 10 deep, and one 1/4-20 through hole,
**when** the hole table and callouts are made,
**then** the rows read M5×0.8 with depth 10 and 1/4-20 UNC with THRU.
<!-- file: prose.md -->
**Requirement.** Pick Metric, UNC or UNF and a size, and the tap drill is filled in. Covered are M2 to M12 coarse, and #4 to 1/2 in in UNC and UNF. A blind hole is drilled three pitches deeper than its thread, so the tap has room: M5, 10 mm deep, gets a 4.2 mm hole 12.4 mm deep. The hole keeps its thread's name for the hole table, the callout and the CNC job. Changing the thread changes every hole of the group. Members can type their own drill size, between the thread's inner and outer diameter; it is marked as theirs, and a new thread it does not suit is refused. If the drill would come through the other side, or leave less than 1 mm, the panel says so and offers a through hole.

Check values:

| Thread | Pitch | Tap drill |
|---|---|---|
| M3 | 0.5 mm | 2.5 mm |
| M4 | 0.7 mm | 3.3 mm |
| M5 | 0.8 mm | 4.2 mm |
| M6 | 1 mm | 5.0 mm |
| M8 | 1.25 mm | 6.8 mm |
| #10-24 UNC | 24 per inch | 0.1495 in (#25) |
| 1/4-20 UNC | 20 per inch | 0.201 in (#7) |
| 1/4-28 UNF | 28 per inch | 0.213 in (#3) |
| 3/8-16 UNC | 16 per inch | 0.3125 in (5/16) |

**Rationale.** Diameters and pitches come from ISO 261 and ISO 262 (metric) and ASME B1.1 (UNC and UNF). Tap drills come from the common charts for about 75 % thread; they are recommendations and not part of those standards. All other sizes are **to verify against the standard** and a maker's tap chart when the data file is written. The range of sizes, three pitches and 1 mm are assumed.

**Verification.** GoogleTest on the check values; Qt Test for the panel.
