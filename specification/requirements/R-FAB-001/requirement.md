---
id: R-FAB-001
title: A process on every body
status: active
version: 0.2.0
rev: 0
page: REQ.FAB
slot: reqs
order: 1
source: [F-FAB-1.C1, F-FAB-1.AC1]
constrained_by: [A-DOC-1, A-PROF-1, A-UI-1, M-BODY-1]
design: [SCR-WOOD-09.E1, SCR-WOOD-09.E2, SCR-WOOD-09.S1, SCR-WOOD-09.I1, SCR-WOOD-09.I2, SCR-WOOD-09.A1]
hash: 16a8839aff6b
pins: [specification@0.10.28]
---

C1: A-DOC-1 MUST store exactly one process on every body: print, cut, laser, cnc, cast, bought or ref.
C2: A-PROF-1 MUST give the process of new bodies per project type: cut for Woodworking, print for 3D print and Electronics, cnc for Machining.
C3: A-DOC-1 MUST give a library part inserted as Part the process of its library entry (bought when it has none), and one inserted as Reference the process ref.
C4: A-DOC-1 MUST change the process of all selected bodies as one undoable step, and keep it through rebuilds, saving and a change of project type.
C5: A-DOC-1 MUST give the bodies of a split or a pattern the process of the body they came from.
C6: A-UI-1 MUST show the process beside each body in the model tree as an icon and a word in the colours print blue, cut amber, laser red, CNC orange, cast slate, bought pink, ref grey, and open the choice of seven on a click.
V1: Bodies made in every way have the expected process, and changes are undone as one step.
