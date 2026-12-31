---
id: R-CAM-011
title: Outline cuts with holding tabs
status: active
version: 0.2.0
rev: 0
page: REQ.CAM
slot: reqs
order: 11
source: [F-CAM-2.AC2, F-CAM-2.C2]
constrained_by: [A-CAM-1]
design: [SCR-CAM-02.E7]
requires: [R-CAM-010]
hash: 246949b8dfe5
pins: [specification@0.21.4]
---

C1: A-CAM-1 MUST cut outside the line for an outer outline and inside for an opening, offset by the tool's radius, with no more than 0.02 mm cut into the part.
C2: A-CAM-1 MUST add tabs by default to every through cut that would release a piece: four tabs, 6 mm wide and 2 mm high, spaced evenly and kept out of corners.
C3: A-CAM-1 MUST lift the tool over each tab so that its full width and height remain, measured after the tool's radius has been taken into account.
C4: A-CAM-1 MUST warn when tabs are turned off on a cut that releases a piece.
C5: A-CAM-1 MUST keep the warning on the operation and on the setup sheet.
C6: A-CAM-1 MUST refuse tabs higher than the stock or so wide that they touch each other.
C7: A-CAM-1 MUST lead in and out of the cut along a ramp of at most 3 degrees that stays outside the part.
V1: After the outline the part is joined to the blank by four tabs of the stated size.
<!-- file: TC-1.md -->
---
id: TC-1
title: The table top's outline
verifies: [C1, C2, C3]
---

**Runner.** GoogleTest (core)

**Given** a 508 x 355.6 mm outline in 19.05 mm stock with a 6.35 mm bit.

**When** the path is made with the defaults.

**Then** the cut runs 3.175 mm outside the line, and four tabs, each at least 6 mm wide and 2 mm high, are left.
<!-- file: TC-2.md -->
---
id: TC-2
title: No tabs
verifies: [C4, C5]
---

**Runner.** GoogleTest (core)

**Given** the same outline.

**When** tabs are turned off.

**Then** a warning that the part will come loose is on the operation and in the setup sheet's data.
<!-- file: TC-3.md -->
---
id: TC-3
title: Impossible tabs
verifies: [C6]
---

**Runner.** GoogleTest (core)

**Given** a 40 mm round outline in 3 mm stock.

**When** tabs 4 mm high, and then 12 tabs 15 mm wide, are set.

**Then** both are refused with the reason.
<!-- file: TC-4.md -->
---
id: TC-4
title: Inside and the way in
verifies: [C1, C7]
---

**Runner.** GoogleTest (core)

**Given** a 38.1 mm round opening.

**When** the path is made.

**Then** the opening measures 38.1 mm within 0.02 mm, and the lead-in is over the waste, at 3 degrees or less.
<!-- file: prose.md -->
**Requirement.** An outline cut releases the part, so tabs keep it attached to the blank until the member cuts them by hand.

- The toolpath engine must cut outside the line for an outer outline and inside for an opening, offset by the tool's radius, with no more than 0.02 mm cut into the part.
- The toolpath engine must add tabs by default to every through cut that would release a piece: four tabs, 6 mm wide and 2 mm high, spaced evenly and kept out of corners.
- The toolpath engine must lift the tool over each tab so that its full width and height remain, measured after the tool's radius has been taken into account.
- The toolpath engine must warn when tabs are turned off on a cut that releases a piece, and must keep the warning on the operation and on the setup sheet.
- The toolpath engine must refuse tabs higher than the stock or so wide that they touch each other.
- The toolpath engine must lead in and out of the cut along a ramp of at most 3 degrees that stays outside the part.

**Rationale.** A part that comes loose can be thrown by the bit. The four 6 x 2 mm tabs are assumed for sheet goods up to 19 mm.

**Verification.** GoogleTest measures the remaining stock after the cut. After the outline the part is joined to the blank by four tabs of the stated size.
