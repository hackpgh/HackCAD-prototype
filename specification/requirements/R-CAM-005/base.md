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
pins: [specification@0.21.3]
---

C1: A-PROF-1 MUST hold for each tool: type (flat, ball, bull nose, V-bit, tapered ball, drill, countersink, surfacing, tap), flute style (upcut, downcut, compression, straight), diameter, tip angle or corner radius where the type has one, cutting length, reach below the holder, shank diameter, flutes, chip load per material, shop name and drawer.
C2: A-PROF-1 MUST refuse a tool with a diameter, a cutting length or a flute count that is not greater than zero, a cutting length greater than the reach, or an included angle outside 10 to 170 degrees, naming the field.
C3: A-PROF-1 MUST keep inch and metric sizes as entered.
C4: A-PROF-1 MUST convert sizes without rounding for calculation.
C5: A-PROF-1 MUST mark each tool as owned by the space or not.
C6: A-PROF-1 MUST keep working from the last copy when the space library's folder cannot be reached.
C7: A-UI-1 MUST show owned tools first with their shop name and drawer, filtered by type and size.
V1: A bit with impossible geometry cannot be saved, and the space's bits are found with the network drive unplugged.
<!-- file: TC-1.md -->
---
id: TC-1
title: Inch sizes are exact
verifies: [C1, C3, C4]
---

**Runner.** GoogleTest (core)

**Given** a tool "1/4 in flat upcut", drawer B3, 2 flutes.

**When** it is saved and reopened.

**Then** the size reads 1/4 in and the calculation uses 6.35 mm exactly.
<!-- file: TC-2.md -->
---
id: TC-2
title: Impossible bits are refused
verifies: [C2]
---

**Runner.** GoogleTest (core)

**Given** tools with diameter 0, cutting length 30 mm on a reach of 25 mm, 0 flutes, and a V-bit of 175 degrees.

**When** each is saved.

**Then** each is refused and the field is named.
<!-- file: TC-3.md -->
---
id: TC-3
title: Working offline
verifies: [C5, C6, C7]
---

**Runner.** Qt Test (shell)

**Given** a space library with 12 bits that has been read once.

**When** its folder becomes unreachable and the tool library is opened.

**Then** the 12 bits are listed first with drawers, marked with the date of the copy.
<!-- file: prose.md -->
**Requirement.** Bits are stored with the geometry that the checks need, and with the name and drawer that a member needs to find them. The space's own bits are kept apart from the built-in list.

- The profile store must hold for each tool: type (flat, ball, bull nose, V-bit, tapered ball, drill, countersink, surfacing, tap), flute style (upcut, downcut, compression, straight), diameter, tip angle or corner radius where the type has one, cutting length, reach below the holder, shank diameter, flutes, chip load per material, shop name and drawer.
- The profile store must refuse a tool with a diameter, a cutting length or a flute count that is not greater than zero, a cutting length greater than the reach, or an included angle outside 10 to 170 degrees, naming the field.
- The profile store must keep inch and metric sizes as entered, and must convert sizes without rounding for calculation.
- The profile store must mark each tool as owned by the space or not, and must keep working from the last copy when the space library's folder cannot be reached.
- The app window must show owned tools first with their shop name and drawer, filtered by type and size.

**Rationale.** The collision checks are only as good as the bit's reach and cutting length, so impossible values must be refused at the source. Shop names let a member match the bit in the drawer (SRC-15#p55).

**Verification.** GoogleTest covers validation and the offline copy; Qt Test covers the list. A bit with impossible geometry cannot be saved, and the space's bits are found with the network drive unplugged.
