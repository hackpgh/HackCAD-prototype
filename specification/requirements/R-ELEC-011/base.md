---
id: R-ELEC-011
title: Board to 3D
status: active
version: 0.2.0
rev: 0
page: REQ.ELEC
slot: reqs
order: 11
source: [F-ELEC-2.C7, F-ELEC-2.AC6, SRC-15#p8, SRC-19#p11]
requires: [R-ELEC-008]
constrained_by: [A-ELEC-1, A-EVAL-1, A-KERN-1, A-UI-1]
design: [SCR-ELEC-02.E16, SCR-ELEC-02.S8]
hash: 66d9541cdaa6
pins: [specification@0.21.3]
---

C1: A-ELEC-1 MUST describe any board (drawn, linked, proto or reference) in one common form: outline, thickness, holes, and per component its body, position, side, height, ports and whether it runs warm.
C2: A-EVAL-1 MUST build from that form one solid for the board with its mounting and drill holes cut, and one body per component.
C3: A-EVAL-1 MUST use the library part's own 3D body, or a box of its outline and height when it has none.
C4: A-EVAL-1 MUST give a component without a known height a flat 1 mm box and report it as having no height.
C5: A-EVAL-1 MUST rebuild the board's solid after the board is edited, keeping the names of its holes, faces and ports so that joints, sketches and openings on them survive.
C6: A-UI-1 MUST list the parts without a height after Board to 3D and accept a typed height for each.
V1: The night light board becomes one board solid and 6 component bodies.
<!-- file: TC-1.md -->
---
id: TC-1
title: Solid and bodies
verifies: [C1, C2, C3]
---

GoogleTest.
Given a 70 × 50 × 1.6 mm board with four 3 mm mounting holes and no parts, then the volume is 5,554.8 ± 0.5 mm³.
Given the night light board, then there is 1 board solid with 40 drilled holes and 6 component bodies; a part on the bottom lies below the board.
And the common form of a typed reference board of the same size has the same outline and holes.
<!-- file: TC-2.md -->
---
id: TC-2
title: Names survive an edit
verifies: [C5]
---

GoogleTest.
Given a joint on mounting hole 2 and a sketch on the board's top face, when the board is widened by 10 mm and hole 2 moved by 5 mm, then both still resolve and the joint has moved by 5 mm.
<!-- file: TC-3.md -->
---
id: TC-3
title: Missing height (S6 step 8)
verifies: [C4, C6]
---

Qt Test.
Given a board with a part that has no height, when Board to 3D is clicked, then the list names that part and its body is 1 mm high.
When 8 is typed, then the body is 8 mm high and the list is empty.
<!-- file: prose.md -->
**Requirement.** Board to 3D turns a board into a part of the project: one solid for the board with its holes, and one body for each component at its real height, on the right side.

This works the same for every kind of board: drawn here, linked from KiCad, a proto board, or a reference board described by measurements. All of them are first put in one common form (outline, thickness, holes, components with height, ports and whether they run warm). Enclosures use that same form.

A component uses its library model, or a box of its size. If its height is not known, it becomes a flat 1 mm box and is listed so that the member can type the height. After the board is edited, its solid follows, and joints, sketches and openings on its holes and ports stay attached.

**Rationale.** The case is designed around these bodies, so every opening comes from real parts (SRC-19#p11). One common form means the enclosure tools are written once. The 1 mm height is assumed. The source's handheld has 17 bodies, which depends on its library parts; the test uses the smaller night light.

**Verification.** Core tests check volumes, body counts and naming after an edit; a shell test types a missing height.
