---
id: R-FEAT-017
title: Show or model threads
status: active
version: 0.2.0
rev: 0
page: REQ.FEAT
slot: reqs
order: 17
requires: [R-FEAT-016]
source: [F-FEAT-5.AC3]
constrained_by: [A-EVAL-1, A-KERN-1, A-REND-1, A-LIB-1, A-PROF-1, M-FEAT-1, A-UI-1]
design: [SCR-MODEL-08.E6, SCR-MODEL-08.S4]
hash: 2be5472df4dc
pins: [specification@0.12.6]
---

C1: A-EVAL-1 MUST record a thread (standard, size, pitch, depth, hand) on a tapped hole or a round shaft without changing the solid when it is Shown only, which is the default.
C2: A-REND-1 MUST draw a thread that is Shown only as a texture over its depth, and A-EVAL-1 MUST supply its data to drawings and toolpaths.
C3: A-EVAL-1 MUST cut the real 60° helical profile when the thread is Modelled, widened on both flanks by half the printer's clearance value.
C4: A-EVAL-1 MUST keep a modelled thread closed and valid for pitches from 0.4 to 4 mm and lengths up to 20 turns.
C5: A-UI-1 MUST warn in amber when the pitch is less than twice the printer's nozzle width, and suggest a heat-set insert.
V1: An M8 thread is modelled, checked for closedness, and its pitch measured.
<!-- file: TC-1.md -->
---
id: TC-1
title: Shown only
verifies: [C1, C2]
---

GoogleTest.

**Given** a block with an M5 tapped hole, 10 deep.

**When** it is evaluated.

**Then** the solid has only the Ø4.2 bore; the thread data read M5 × 0.8, depth 10, right hand.
<!-- file: TC-2.md -->
---
id: TC-2
title: Modelled
verifies: [C3, C4]
---

GoogleTest.

**Given** a Ø8 shaft of 20 mm with an M8 × 1.25 thread and printer.clear = 0.25, and an M20 × 2.5 nut thread of 16 mm.

**When** both are modelled.

**Then** both solids are closed and valid; on a section the crests are 1.25 mm apart (± 0.005) and the flanks have moved by 0.125 mm.
<!-- file: TC-3.md -->
---
id: TC-3
title: Too fine to print
verifies: [C5]
---

Qt Test.

**Given** a printer with a 0.4 mm nozzle.

**When** M3 (pitch 0.5) and then M8 (pitch 1.25) are set to Modelled.

**Then** the warning is shown for M3 and not for M8.
<!-- file: prose.md -->
**Requirement.** A thread is normally only recorded and drawn as a texture: the model stays light, and drawings and CAM know that the hole is tapped. "Modelled" cuts the real 60° helix, for parts that are printed with their thread, and widens it by the printer's clearance, half on each flank. Modelled threads work for pitches of 0.4 to 4 mm and up to 20 turns (assumed limits). If the pitch is less than twice the nozzle width, HackCAD warns that the thread may not print and suggests a heat-set insert. Both kinds are also available on round shafts.

**Rationale.** A modelled thread makes hundreds of faces and slows everything that follows, so it is a choice and not the default (SRC-15#p16, SRC-16#p24).

**Verification.** Solid checks and measurements on a section.
