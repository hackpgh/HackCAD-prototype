---
id: R-HIST-010
title: Explain a failed step and offer fixes that work
status: active
version: 0.2.0
rev: 0
page: REQ.HIST
slot: reqs
order: 10
requires: [R-HIST-003, R-HIST-006]
source: [F-HIST-2.AC6, F-HIST-2.AC4, F-HIST-2.AC7]
constrained_by: [A-HELP-1, A-EVAL-1, A-KERN-1, A-UI-1]
design: [DLG-MODEL-01.E1, DLG-MODEL-01.E2, DLG-MODEL-01.E3, DLG-MODEL-01.E4, DLG-MODEL-01.E5, DLG-MODEL-01.E6, DLG-MODEL-01.S1, DLG-MODEL-01.S6, DLG-MODEL-01.I1, DLG-MODEL-01.I3, UXR-MODEL-002.C2]
hash: e637946a56d6
pins: [specification@0.21.3]
---

C1: A-HELP-1 MUST turn every error code of a step into one sentence that names the step and one that gives the cause with the measured values in the project's units.
C2: A-EVAL-1 MUST look for the largest working value when a single size (radius, distance, wall, depth) is too large, by testing at most 8 values in the background within 2 s.
C3: A-EVAL-1 MUST round the value found down to the display precision of the project and build the step with it once before it is offered.
C4: A-HELP-1 MUST offer, in this order, the working value or another repair for the code, Edit, Suppress and Undo last change.
C5: A-HELP-1 MUST offer a chamfer in place of a fillet that cannot be built at any size.
C6: A-HELP-1 MUST fall back to "This step could not be built" with Edit, Suppress and Undo for a code without a text, and write the kernel's message to the log only.
C7: A-UI-1 MUST show the card beside the step without blocking the window, and move to the next failed step when a fix makes another one fail.
V1: Every error code has a text, and every offered value builds.
<!-- file: TC-1.md -->
---
id: TC-1
title: A value that works
verifies: [C2, C3, C4]
---

GoogleTest.

**Given** a 40 × 30 × 20 mm box, shelled to 3 mm with an open top, and a fillet of 5 mm on an outer vertical edge that the kernel adapter in the test refuses above 1.57 mm.

**When** the repair list is requested.

**Then** within 2 s and 8 trials it begins with a value from 1.40 to 1.57 mm that has no more than two decimals; building with it succeeds; Edit, Suppress and Undo follow.
<!-- file: TC-2.md -->
---
id: TC-2
title: Every code has words
verifies: [C1, C6]
---

GoogleTest over the list of codes.

**Given** each error code with sample values, in a millimetre and in an inch project, and one unknown code.

**When** the texts are made.

**Then** each has a step name, a cause of one sentence and no words such as BRep, TopoDS or exception; lengths read "5 mm" and "0.197 in"; the unknown code gives "This step could not be built".
<!-- file: TC-3.md -->
---
id: TC-3
title: Chamfer instead
verifies: [C5]
---

GoogleTest.

**Given** a fillet on an edge that the adapter refuses at every size.

**When** the repair list is requested and its first entry applied.

**Then** the first entry is a chamfer on the same edges, and the step builds as a chamfer.
<!-- file: TC-4.md -->
---
id: TC-4
title: The card in the app
verifies: [C7]
---

Qt Test.

**Given** the box of TC-1 with a later hole that fails as soon as the fillet builds.

**When** Fix is clicked, the suggested value applied.

**Then** the viewport can be orbited while the card is open; afterwards the fillet is no longer red and the card shows the hole.
<!-- file: prose.md -->
**Requirement.** A click on a red step opens a card that says what failed and why in two short sentences with real numbers: "Fillet 2 could not be built. The radius 5 mm is larger than the 3 mm wall beside this edge." The first button is a fix. When a single size is too large, HackCAD looks in the background for the largest one that works, with at most 8 trials in 2 s (assumed). It rounds that value down to what the project displays, builds the step with it once, and only then offers "Try 1.5 mm". If the search ends without a value, that button is left out. For a fillet that works at no size it offers a chamfer. Edit, Suppress and Undo last change always follow. Kernel messages go to the log, never to the member; an unknown error has a plain general text. The card does not block the window, and it moves on if the fix makes a later step fail.

**Rationale.** Fillets and booleans fail often in this kernel, and members gave up on FreeCAD over messages that explain nothing (SRC-15#p61, SRC-16#p11, SRC-16#p14). A suggestion that then fails itself would destroy trust, so it is always tested first.

**Verification.** A test goes through all error codes; another checks suggested values on a set of failing fillets and shells.
