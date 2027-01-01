---
id: R-ELEC-030
title: Handheld sample project
status: active
version: 0.2.0
rev: 0
page: REQ.ELEC
slot: reqs
order: 30
source: [F-ELEC-5.C7, F-ELEC-5.AC10, SRC-15#p28, SRC-19#p27]
requires: [R-ELEC-013, R-ELEC-027, R-ELEC-028, R-ELEC-029]
constrained_by: [A-LIB-1, A-PRM-1, A-UI-1]
hash: 81e666d46000
pins: [specification@0.21.4]
---

C1: A-LIB-1 MUST ship a Handheld sample in the start screen's gallery with a controller board, a front and back shell, caps, a display and a battery pocket.
C2: A-LIB-1 MUST ship it with every control placed and pin-mapped, the board routed with 0 errors and 0 unrouted, and 0 collisions in the assembly.
C3: A-PRM-1 MUST drive the board outline and the case outline from the same parameters for face style (Switch-like or Deck-like), screen size and control positions.
C4: A-UI-1 MUST open the sample as an independent copy that the member names and saves.
V1: Making the face 10 mm wider in a copy widens both board and case by 10 mm, and nothing fails to rebuild.
<!-- file: TC-1.md -->
---
id: TC-1
title: Clean and parametric
verifies: [C1, C2, C3]
---

GoogleTest.
Given the shipped sample, then the design check gives 0 errors and 0 unrouted, every control has a pin, and the interference check gives 0 collisions.
When the face width is raised by 10 mm, then the board and both shells are 10 mm wider and every feature rebuilds.
When the face style is changed, then every feature rebuilds.
<!-- file: TC-2.md -->
---
id: TC-2
title: Open as a copy
verifies: [C4]
---

Qt Test.
Given the start screen, when Handheld is clicked in the gallery and the name "my-handheld" is given, then a project with that name opens; after a change is saved, opening the sample again shows it unchanged.
<!-- file: prose.md -->
**Requirement.** The start screen's gallery has a finished Handheld project: a controller board that is pin-mapped and routed, a front and back shell, caps, a display and a battery pocket. A member opens it as a copy and changes it.

Its parameters are the face style (Switch-like or Deck-like), the screen size and the positions of the controls. The outlines of board and case both follow them, so making the face 10 mm wider makes both 10 mm wider. The sample as shipped has no design errors, nothing unrouted and no collisions. After a change that moves controls, some traces may need routing again, and the design check says so.

**Rationale.** Most members will not build a handheld from an empty project; the tutorial's review calls this sample the biggest single win (SRC-19#p27).

**Verification.** A core test rebuilds the sample with changed parameters in CI. A shell test opens it from the gallery.
