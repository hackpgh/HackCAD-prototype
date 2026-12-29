---
id: R-MACH-004
title: Threads and tap drills
status: active
version: pending
rev: 1
page: REQ.MACH
slot: reqs
order: 4
source: [F-MACH-3.C1, F-MACH-3.C3, F-MACH-3.AC1, F-MACH-3.AC3, F-MACH-3.AC4]
constrained_by: [A-EVAL-1, A-LIB-1, A-UI-1, A-DRW-1]
design: [SCR-MACH-03.E1, SCR-MACH-03.E2, SCR-MACH-03.E3, SCR-MACH-03.E4, SCR-MACH-03.E5, SCR-MACH-03.S1, SCR-MACH-03.S2, SCR-MACH-03.I1, UXR-MACH-001, SCR-MACH-03.I2, SCR-MACH-03.A1]
requires: [R-DRW-008, R-DRW-009]
hash: 16d1a881694f
pins: [specification@0.21.3]
refs: [A-DRW-1, A-EVAL-1, A-LIB-1, A-UI-1]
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
