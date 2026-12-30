---
id: F-MACH-3
title: Hole wizard with thread standards
status: active
version: 0.2.0
rev: 0
page: FEAT.MACH
slot: features
order: 3
source: [SRC-15#p8, SRC-15#p20, SRC-15#p26, SRC-16#p24, SRC-20#p11]
requires: [F-FEAT-5, F-DRW-3]
hash: 018e2afc964a
pins: [definition@0.12.1]
---

G1: Which drill to use before tapping M5, or how wide a hole a 1/4 in bolt needs, is knowledge from a wall chart.
C1: Must: tapped holes are chosen by thread, UNC, UNF or metric, and the app gives the tap drill (MC-3).
C2: Must: clearance holes, counterbores and countersinks take their sizes from the screw they are for (MC-3).
C3: Must: every such hole can be listed and called out on a drawing without further input (MC-3).
AC1: Choosing M5 × 0.8 gives a 4.2 mm tap drill, and 1/4-20 UNC a 0.201 in one (UC-1) (SRC-16#p24, UC-15 step 2).
AC2: A countersink for a #10 flat head is made at 82°, and one for a metric flat head at 90° (UC-1) (SRC-20#p21, step 19).
AC3: Changing the screw size changes all sizes of the hole (UC-1).
AC4: A hole made this way appears in the hole table with its thread (UC-1) (SRC-16#p24, UC-15 step 4).
<!-- file: prose.md -->
**Problem.** Drill too small and the tap breaks; too large and the thread strips. The right number is on a chart by the drill press, not in the design.

**Change.** The hole tool has the charts built in. Pick the thread, or the screw that goes through, and the drill, counterbore and countersink sizes are filled in and shown. Metric, UNC and UNF threads are covered. The drawing then knows everything about the hole.
<!-- file: usecases/UC-1.md -->
---
id: UC-1
title: Make holes for real screws
---

**Actor:** a member drilling a plate. **Precondition:** a flat face exists.

**Goal:** holes that take the screws they have.

**Outcome:** holes with the standard sizes, ready for drawing and CNC.
