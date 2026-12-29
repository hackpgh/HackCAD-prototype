---
id: R-ASM-006
title: Joint suggestions, automatic fixed joints and Make it move
status: active
version: 0.2.0
rev: 0
page: REQ.ASM
slot: reqs
order: 6
source: [F-ASM-2.AC2, F-ASM-2.C2, F-ASM-2.C4, F-ASM-2.C5]
constrained_by: [A-ASM-1, A-LIB-1]
design: [SCR-ASM-01.E5, SCR-ASM-01.E7, SCR-ASM-01.E3, SCR-ASM-01.I1, SCR-ASM-01.I3]
requires: [R-ASM-005]
hash: bee3a1048439
pins: [specification@0.21.3]
---

C1: A-ASM-1 MUST look for matches between the dropped part's connectors (shaft axes, hole patterns, faces) and geometry within 20 px of the pointer.
C2: A-ASM-1 MUST order suggestions by the number of matching holes, then the matching shaft diameter, then the nearest face.
C3: A-ASM-1 MUST add each suggestion turned by 90 degrees about its axis where the part allows it.
C4: A-UI-1 MUST preview the first suggestion, accept it with Enter, go to the next with Tab, and leave the part where it is with Escape.
C5: A-ASM-1 MUST cut missing holes into the host only on acceptance and only in Footprint mode, in the same undo step as the joint.
C6: A-ASM-1 MUST add a fixed joint marked "added automatically" between two parts in contact when neither has a joint to the other and one would otherwise be loose.
C7: A-ASM-1 MUST remove the automatic joint when the member adds one of their own between the two parts.
C8: A-UI-1 MUST offer Make it move on every part in Model, and open Assembly with the Joint panel and the part already picked as the moving part.
V1: A NEMA 17 dropped on a bracket is seated with one key press.
<!-- file: TC-1.md -->
---
id: TC-1
title: A motor on a bracket
verifies: [C1, C2, C3, C5]
---

**Runner.** GoogleTest (core)

**Given** a NEMA 17 in Footprint mode and a bracket with a 22 mm bore but no screw holes.

**When** it is dropped 5 px from the bore, and the second suggestion is taken.

**Then** the suggestions are the flange on the face with the shaft in the bore, at 0, 90, 180 and 270 degrees; on acceptance four holes on a 31 mm square are cut, and one undo removes the joint and the holes.
<!-- file: TC-2.md -->
---
id: TC-2
title: Keys
verifies: [C4]
---

**Runner.** Qt Test (shell)

**Given** the same drop.

**When** Tab, Enter; and in a second drop Escape.

**Then** the motor is joined turned by 90 degrees; after Escape it stays where it was dropped without a joint.
<!-- file: TC-3.md -->
---
id: TC-3
title: Parts that touch
verifies: [C6, C7]
---

**Runner.** GoogleTest (core)

**Given** a pod standing on a cabinet without joints, and a pod 5 mm above it.

**When** the assembly is opened.

**Then** the first gets one fixed joint marked as automatic, the second none; adding a slider between them removes the automatic one.
<!-- file: TC-4.md -->
---
id: TC-4
title: Make it move
verifies: [C8]
---

**Runner.** Qt Test (shell)

**Given** the carriage selected in Model.

**When** Make it move is clicked.

**Then** the Assembly tab opens with the Joint panel, and Carriage is the moving part.
<!-- file: prose.md -->
**Requirement.** A part dropped near something that fits is shown in place with one key to accept. Parts that simply touch are held together. From the Model workspace, Make it move leads straight to the joint.

- The assembly solver must look for matches between the dropped part's connectors (shaft axes, hole patterns, faces) and geometry within 20 px of the pointer.
- The assembly solver must order suggestions by the number of matching holes, then the matching shaft diameter, then the nearest face, and must add each suggestion turned by 90 degrees about its axis where the part allows it.
- The app window must preview the first suggestion, accept it with Enter, go to the next with Tab, and leave the part where it is with Escape.
- The assembly solver must cut missing holes into the host only on acceptance and only in Footprint mode, in the same undo step as the joint.
- The assembly solver must add a fixed joint marked "added automatically" between two parts in contact when neither has a joint to the other and one would otherwise be loose, and must remove the automatic joint when the member adds one of their own between the two parts.
- The app window must offer Make it move on every part in Model, and open Assembly with the Joint panel and the part already picked as the moving part.

**Rationale.** Members rarely place a part by numbers (SRC-16#p14), and look for joints in Model (UF-17). The distance of 20 px and the order are assumed.

**Verification.** GoogleTest for the order; Qt Test for keys and for Make it move. A NEMA 17 dropped on a bracket is seated with one key press.
