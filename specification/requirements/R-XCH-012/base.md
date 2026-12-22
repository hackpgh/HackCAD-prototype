---
id: R-XCH-012
title: Check outlines and allow for the cut
status: active
version: 0.2.0
rev: 0
page: REQ.XCH
slot: reqs
order: 12
source: [F-XCH-4.AC3, F-XCH-4.C4, SRC-15#p52, SRC-16#p19]
constrained_by: [A-XCH-1, A-UI-1]
design: [DLG-EXPORT-02.E6, DLG-EXPORT-02.E7, DLG-EXPORT-02.S1, DLG-EXPORT-02.S2, DLG-EXPORT-02.S3, DLG-EXPORT-02.S4, DLG-EXPORT-02.S5, FL-EXPORT-02]
requires: [R-XCH-010, R-XCH-011]
hash: 20e615820d3e
pins: [specification@0.20.9]
---

C1: A-XCH-1 MUST join ends that are at most 0.001 mm apart into one contour, without a message, before every DXF and SVG export.
C2: A-XCH-1 MUST report the number of closed and open contours, and the position and size of each gap, before writing.
C3: A-UI-1 MUST offer "Join", which closes gaps under 0.01 mm at once and asks about each larger one.
C4: A-UI-1 MUST export open contours only after the member has confirmed it.
C5: A-XCH-1 MUST move cut contours by half the kerf: outlines outward and holes inward; score and engrave lines MUST NOT move.
C6: A-XCH-1 MUST report a contour that vanishes or crosses itself because of the kerf, and not export until it is changed or left out.
C7: A-XCH-1 MUST report contours that cross or lie on top of each other.
C8: A-DOC-1 MUST NOT change the model because of "Join" or the kerf.
V1: The exported hole for a 6 mm pin with a 0.2 mm kerf measures 5.8 mm.
<!-- file: TC-1.md -->
---
id: TC-1
title: Gaps
verifies: [C1, C2, C3, C4, C8]
---

GoogleTest, core; the questions are checked with Qt Test.

**Given** four 50 mm squares, with gaps at one corner of 0.0008, 0.008 and 0.4 mm, and none.
**When** they are checked; "Join" is clicked and the question about 0.4 mm is answered "Leave it"; and export is tried without and with the confirmation.
**Then** the check reports 2 closed and 2 open with the gaps 0.008 and 0.4 mm; after Join 3 are closed; the export waits until the confirmation; and the sketch is unchanged.
<!-- file: TC-2.md -->
---
id: TC-2
title: Kerf
verifies: [C5]
---

GoogleTest, core.

**Given** a 100 × 60 mm rectangle with a 6 mm hole and an engraved line, and a kerf of 0.2 mm.
**When** it is exported.
**Then** the outline measures 100.2 × 60.2 mm, the hole 5.8 mm, and the line is unmoved.
<!-- file: TC-3.md -->
---
id: TC-3
title: Outlines that cannot be cut
verifies: [C6, C7]
---

GoogleTest, core.

**Given** a part with a 0.15 mm wide slot and a kerf of 0.2 mm; and a sketch with two identical circles on top of each other.
**When** each is exported.
**Then** the first is refused, naming the slot and 0.15 mm, and succeeds once the slot is left out; the second reports one duplicate.
<!-- file: prose.md -->
**Requirement.** Before a DXF or SVG file is written, the outlines are checked. Ends at most 0.001 mm apart are joined silently, because that is rounding noise. The check then counts closed and open outlines and shows each gap with its size. "Join" closes gaps under 0.01 mm at once and asks about larger ones. Open lines are exported only after the member confirms. If a kerf (the width of the cut) is given, cut lines move by half of it: outlines outward and holes inward, so that the part comes out at its drawn size. Score and engrave lines do not move. An outline that vanishes or crosses itself because of the kerf must be changed or left out first. Lines that cross or lie on top of each other are reported too, since they would be cut twice. The model itself never changes.

The sources give two limits, 0.001 mm (SRC-15#p52) and 0.01 mm (SRC-16#p19). They apply to different things: the first to silent joining, the second to the Join button.

**Rationale.** An open outline is usually discovered at the laser, after the sheet is ruined.

**Verification.** GoogleTest on prepared outlines, Qt Test on the sheet.
