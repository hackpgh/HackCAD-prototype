---
id: R-FEAT-023
title: Size a hole from the part and a named fit
status: active
version: 0.19.13
rev: 1
page: REQ.FEAT
slot: reqs
order: 23
requires: [R-FEAT-016]
source: [F-FEAT-8.AC2, F-FEAT-8.AC4, F-FEAT-8.AC5, F-FEAT-8.C2]
constrained_by: [A-PRM-1, A-PROF-1, A-EVAL-1, A-UI-1, M-FEAT-1, A-DOC-1]
design: [SCR-MODEL-09.E1, SCR-MODEL-09.E2, SCR-MODEL-09.E3, SCR-MODEL-09.E7, SCR-MODEL-09.S1, SCR-MODEL-09.S2, SCR-MODEL-09.I1]
hash: 8cfd22e3f918
pins: [specification@0.19.16]
refs: [A-DOC-1, A-EVAL-1, A-PRM-1, A-PROF-1, A-UI-1]
---

C1: A-PRM-1 MUST size a hole or a socket from the part that goes in, enlarged per side by printer.clear for Clearance, printer.run for Running and printer.slip for Slip.
C2: A-PRM-1 MUST size a Press fit as the part's diameter or width minus printer.press.
C3: A-PROF-1 MUST hold printer.run beside the other gaps of a printer, 0.22 mm per side by default.
C4: A-DOC-1 MUST store the name of the fit and the reference to the part, never the resulting number.
C5: A-EVAL-1 MUST rebuild every use of a fit when the part, the printer or a gap changes.
C6: A-PRM-1 MUST use the gaps of the project's machine instead of the printer's in a machining project that has a machine, and before either the gaps of the part's material where it has them.
C7: A-PRM-1 MUST use the built-in defaults when no printer is chosen, and A-UI-1 MUST then show "Built-in default · Choose a printer".
C8: A-UI-1 MUST show the part's size, the gap with its name and where it comes from, and the resulting size as a sum ("Ø10 + 0.2 per side = Ø10.4").
V1: A bearing bore and three sliding holes are measured for two printers.
