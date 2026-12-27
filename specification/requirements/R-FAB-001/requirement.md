---
id: R-FAB-001
title: A process on every body
status: active
version: 0.21.3
rev: 2
page: REQ.FAB
slot: reqs
order: 1
source: [F-FAB-1.C1, F-FAB-1.C4, F-FAB-1.AC1, F-FAB-1.AC4, F-FAB-1.AC5]
constrained_by: [A-DOC-1, A-PROF-1, A-UI-1, M-BODY-1]
design: [SCR-WOOD-09.E1, SCR-WOOD-09.E2, SCR-WOOD-09.E3, SCR-WOOD-09.S1, SCR-WOOD-09.S2, SCR-WOOD-09.S4, SCR-WOOD-09.I1, SCR-WOOD-09.I2, SCR-WOOD-09.A1]
hash: d80fb49b236e
pins: [specification@0.21.1]
refs: [A-DOC-1, A-PROF-1, A-UI-1]
---

C1: A-DOC-1 MUST store exactly one process on every body: print, cut, laser, cnc, cast, bought or ref.
C2: A-PROF-1 MUST give the process of new bodies per project type: cut for Woodworking, print for 3D print and Electronics, cnc for Machining.
C3: A-DOC-1 MUST give a library part inserted as Part the process of its library entry: bought when the entry says so or names no process, except for a member's own part, which then has the process of C2; one inserted as Footprint bought; and one inserted as Reference, and a reference file, ref.
C4: A-DOC-1 MUST change the process of all selected bodies as one undoable step, and keep it through rebuilds, saving and a change of project type, for which it writes down the process of each body that the new type would change; a body inserted as Reference or Footprint MUST keep its process, which only Insert as changes, and is left out when others are changed.
C5: A-DOC-1 MUST give the bodies of a split, a pattern or a mirror the process of the body they came from, until the member chooses another for one of them.
C6: A-UI-1 MUST show the process beside each body in the model tree as an icon and a word in the colours print blue, cut amber, laser red, CNC orange, cast slate, bought pink, ref grey, and open the choice of seven on a click; the same chip stands in the properties of a selected body.
C7: A-UI-1 MUST list, while a process is chosen above the model tree, only the bodies made that way with their parts, and all of them again with "Show all".
V1: Bodies made in every way have the expected process, and changes are undone as one step.
