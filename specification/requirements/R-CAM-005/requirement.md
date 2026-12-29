---
id: R-CAM-005
title: Tool library and the space's bits
status: active
version: pending
rev: 1
page: REQ.CAM
slot: reqs
order: 5
source: [F-CAM-3.C1, F-CAM-3.C2]
constrained_by: [A-PROF-1, A-LIB-1, A-CAM-1]
design: [SCR-CAM-06.E1, SCR-CAM-06.E2, SCR-CAM-06.E3, SCR-CAM-06.S1, SCR-CAM-06.S2]
requires: [R-CAM-001]
hash: f773a469e2e3
pins: [specification@0.21.3]
refs: [A-PROF-1, A-UI-1]
---

C1: A-PROF-1 MUST hold for each tool: type (flat, ball, bull nose, V-bit, tapered ball, drill, countersink, surfacing, tap), flute style (upcut, downcut, compression, straight), diameter, tip angle or corner radius where the type has one, cutting length, reach below the holder, shank diameter, flutes, chip load, depth per pass and spindle speed per material, shop name, drawer, and whether the bit is there.
C2: A-PROF-1 MUST refuse a tool with a diameter, a cutting length or a flute count that is not greater than zero, a cutting length greater than the reach, or an included angle outside 10 to 170 degrees, naming the field.
C3: A-PROF-1 MUST keep inch and metric sizes as entered.
C4: A-PROF-1 MUST convert sizes without rounding for calculation.
C5: A-PROF-1 MUST mark each tool as owned by the space or not.
C6: A-PROF-1 MUST keep working from the last copy when the space library's folder cannot be reached.
C7: A-UI-1 MUST show owned tools first with their shop name and drawer, filtered by type and size.
C8: A-PROF-1 MUST bring a starter set of bits from the published data of their makers, each with the source and the day it was read for its sizes and for its speeds, and MUST NOT show any of them as a bit that the space has.
C9: A-PROF-1 MUST let a member save, change and remove a bit in the space's library or in the member's own, a bit of the member coming before one of the space and that before the starter set, and a bit of the starter set that is saved keeping its ID.
C10: A-PROF-1 MUST leave out, not fill in, a chip load, a depth per pass or a spindle speed that no source gives, and MUST say so where it is asked for.
V1: A bit with impossible geometry cannot be saved, and the space's bits are found with the network drive unplugged.
