---
id: R-ASM-006
title: Joint suggestions, automatic fixed joints and Make it move
status: active
version: pending
rev: 1
page: REQ.ASM
slot: reqs
order: 6
source: [F-ASM-2.AC2, F-ASM-2.C2, F-ASM-2.C4, F-ASM-2.C5]
constrained_by: [A-ASM-1, A-LIB-1]
design: [SCR-ASM-01.E5, SCR-ASM-01.E7, SCR-ASM-01.E3, SCR-ASM-01.I1, SCR-ASM-01.I3]
requires: [R-ASM-005]
hash: 7d6c61233dfd
pins: [specification@0.21.3]
refs: [A-ASM-1, A-UI-1]
---

C1: A-ASM-1 MUST look for matches between the connectors of a library part dropped on a placed part (shaft axes, hole patterns, faces) and the flat face under the pointer with the holes of which the rim is within 20 px of it.
C2: A-ASM-1 MUST order suggestions by the number of matching holes, then the matching shaft diameter, then the nearest face.
C3: A-ASM-1 MUST add each suggestion turned by 90 degrees about its axis where the part allows it.
C4: A-UI-1 MUST preview the first suggestion, accept it with Enter, go to the next with Tab, and leave the part where it is with Escape.
C5: A-ASM-1 MUST cut missing holes into the host only on acceptance and only in Footprint mode, in the same undo step as the joint.
C6: A-ASM-1 MUST add a fixed joint marked "added automatically" between two parts in contact when neither has a joint to the other and one would otherwise be loose, while Assembly is shown, and leave out references, hidden parts, parts that share volume and parts whose automatic joint was deleted.
C7: A-ASM-1 MUST remove the automatic joint when the member adds one of their own for the part that it holds, or moves that part.
C8: A-UI-1 MUST offer Make it move on every part in Model, place the part when it is not placed yet, and open Assembly with the Joint panel and the part already picked as the moving part.
V1: A NEMA 17 dropped on a bracket is seated with one key press.
