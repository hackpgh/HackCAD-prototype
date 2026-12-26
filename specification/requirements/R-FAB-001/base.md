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
pins: [specification@0.21.1]
---

C1: A-DOC-1 MUST store exactly one process on every body: print, cut, laser, cnc, cast, bought or ref.
C2: A-PROF-1 MUST give the process of new bodies per project type: cut for Woodworking, print for 3D print and Electronics, cnc for Machining.
C3: A-DOC-1 MUST give a library part inserted as Part the process of its library entry (bought when it has none), and one inserted as Reference the process ref.
C4: A-DOC-1 MUST change the process of all selected bodies as one undoable step, and keep it through rebuilds, saving and a change of project type.
C5: A-DOC-1 MUST give the bodies of a split or a pattern the process of the body they came from.
C6: A-UI-1 MUST show the process beside each body in the model tree as an icon and a word in the colours print blue, cut amber, laser red, CNC orange, cast slate, bought pink, ref grey, and open the choice of seven on a click.
V1: Bodies made in every way have the expected process, and changes are undone as one step.
<!-- file: TC-1.md -->
---
id: TC-1
title: Where the process comes from
verifies: [C1, C2, C3]
---

GoogleTest.

**Given** new projects of the four types, and in one of them an M3 screw inserted as Part, and a mill inserted as Reference,
**when** a box is extruded in each,
**then** the boxes are cut, print, print and cnc, and the others bought and ref.
<!-- file: TC-2.md -->
---
id: TC-2
title: Changes and copies
verifies: [C4, C5]
---

GoogleTest.

**Given** three print bodies,
**when** all are set to laser in one action, one is split and one patterned to 4, the project type changes, and the document is saved and reopened,
**then** every resulting body is laser; undoing the first action alone in a fresh copy returns all three to print.
<!-- file: TC-3.md -->
---
id: TC-3
title: The chip
verifies: [C6]
---

Qt Test.

**Given** a tree with one body of each process,
**when** the test reads the chips and picks cut on the print body,
**then** the seven chips have the words and colours of the requirement, and the accessible name of the changed one is "Process: cut".
<!-- file: prose.md -->
**Requirement.** Every body is made in exactly one way: print, cut, laser, CNC, cast, bought or ref (reference only). New bodies start with the usual one for the project type: cut for woodworking, print for 3D print and electronics, CNC for machining. A library part is bought unless its entry says otherwise; a part inserted as a reference is ref. Pieces of a split body and copies in a pattern keep the process. The member clicks the chip beside a body to change it, for several bodies at once if they are selected, and can undo it in one step. The chip shows an icon and a word, and a colour: print blue, cut amber, laser red, CNC orange, cast slate, bought pink, ref grey.

**Rationale.** One project mixes shops (SRC-15#p46), so the process belongs to the part and not to the project. Names and colours are from SRC-18#p29. The starting process for electronics projects is assumed, because their own bodies are mostly printed cases.

**Verification.** GoogleTest for the rules, Qt Test for the chip.
