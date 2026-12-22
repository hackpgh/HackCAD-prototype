---
id: R-XCH-011
title: Write SVG files
status: active
version: 0.2.0
rev: 0
page: REQ.XCH
slot: reqs
order: 11
source: [F-XCH-4.AC1, F-XCH-4.C1, F-XCH-4.C3, SRC-15#p52, SRC-16#p19]
constrained_by: [A-XCH-1]
design: [DLG-EXPORT-02.E1, DLG-EXPORT-02.E4]
hash: e6f05fe499ed
pins: [specification@0.20.9]
---

C1: A-XCH-1 MUST write SVG 1.1 with `width` and `height` in mm on the root element and a `viewBox` in which one unit is one millimetre.
C2: A-XCH-1 MUST write arcs and circles as arcs and circles, and other curves as cubic curves within 0.01 mm.
C3: A-XCH-1 MUST give each contour the stroke colour of its operation (cut, score or engrave) from the export profile, and put each operation in a group with its name as the ID.
C4: A-XCH-1 MUST write cut and score lines with no fill and the hairline width of the profile, and engraved areas filled.
C5: A-XCH-1 MUST write each closed contour as one closed path.
C6: A-XCH-1 MUST use a margin of 0 around the drawing and no text that depends on an installed font.
V1: A standard SVG parser measures the same size as the model.
<!-- file: TC-1.md -->
---
id: TC-1
title: Size and shape
verifies: [C1, C2, C5, C6]
---

GoogleTest, core, and an SVG parser in CI.

**Given** the 100 × 60 mm plate with 5 mm corner radii and two 6 mm holes, and the engraved word LEFT.
**When** its face is exported.
**Then** the root has `width="100mm"`, `height="60mm"` and `viewBox="0 0 100 60"`; there are two circles of radius 3; the outline is one closed path with four arcs; and there is no `‹text›` element.
<!-- file: TC-2.md -->
---
id: TC-2
title: Operations
verifies: [C3, C4]
---

GoogleTest, core.

**Given** the plate with the outline as Cut, one line as Score and the word as Engrave, using the "HackPGH laser" profile.
**When** it is exported.
**Then** there are three groups with the IDs `CUT`, `SCORE` and `ENGRAVE`; their colours are the profile's; cut and score have `fill="none"` and the profile's width; and the word is filled.
<!-- file: prose.md -->
**Requirement.** SVG files state their size in millimetres, and one drawing unit is one millimetre, so laser software opens them at true size. Arcs and circles stay arcs and circles; other curves are accurate to 0.01 mm. Each operation (cut, score or engrave) has its own stroke colour and its own named group. Cut and score lines are hairlines with no fill; engraved areas are filled. Every closed outline is one closed path. There is no margin, and letters are written as outlines, so no font is needed.

**Rationale.** Laser software maps colours to power and speed, and many programs assume 72 or 96 units per inch when the size is missing (SRC-15#p52).

**Verification.** GoogleTest with an SVG parser.
