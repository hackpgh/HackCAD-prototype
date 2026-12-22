---
id: R-CAM-005
title: Tool library and the space's bits
status: active
version: 0.2.0
rev: 0
page: REQ.CAM
slot: reqs
order: 5
source: [F-CAM-3.C1, F-CAM-3.C2]
constrained_by: [A-PROF-1, A-LIB-1, A-CAM-1]
design: [SCR-CAM-06.E1, SCR-CAM-06.E2, SCR-CAM-06.E3, SCR-CAM-06.S1, SCR-CAM-06.S2]
requires: [R-CAM-001]
hash: 073e3a4dc297
pins: [specification@0.20.18]
---

C1: A-PROF-1 MUST hold for each tool: type (flat, ball, bull nose, V-bit, tapered ball, drill, countersink, surfacing, tap), flute style (upcut, downcut, compression, straight), diameter, tip angle or corner radius where the type has one, cutting length, reach below the holder, shank diameter, flutes, chip load per material, shop name and drawer.
C2: A-PROF-1 MUST refuse a tool with a diameter, a cutting length or a flute count that is not greater than zero, a cutting length greater than the reach, or an included angle outside 10 to 170 degrees, naming the field.
C3: A-PROF-1 MUST keep inch and metric sizes as entered.
C4: A-PROF-1 MUST convert sizes without rounding for calculation.
C5: A-PROF-1 MUST mark each tool as owned by the space or not.
C6: A-PROF-1 MUST keep working from the last copy when the space library's folder cannot be reached.
C7: A-UI-1 MUST show owned tools first with their shop name and drawer, filtered by type and size.
V1: A bit with impossible geometry cannot be saved, and the space's bits are found with the network drive unplugged.
