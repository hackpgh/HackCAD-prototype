---
id: R-WOOD-019
title: Printed plan set
status: active
version: 0.2.0
rev: 0
page: REQ.WOOD
slot: reqs
order: 19
source: [F-WOOD-7.C6, F-WOOD-7.C7, F-WOOD-7.AC4, F-WOOD-7.AC5, F-WOOD-7.AC6]
constrained_by: [A-DRW-1, A-UI-1, A-XCH-1, A-DOC-1, M-DRW-1]
design: [DLG-WOOD-03.E1, DLG-WOOD-03.E2, DLG-WOOD-03.E3, DLG-WOOD-03.E4, DLG-WOOD-03.E5, DLG-WOOD-03.S1, DLG-WOOD-03.S2, DLG-WOOD-03.I1, DLG-WOOD-03.I2, DLG-WOOD-03.I3, DLG-WOOD-03.A1]
requires: [R-WOOD-012, R-WOOD-014, R-WOOD-016, R-WOOD-018, R-DRW-005]
hash: 5b91f4764757
pins: [specification@0.21.3]
---

C1: A-DRW-1 MUST make these sheets in this order: Overall with front, side and top views and the outer sizes; Exploded with numbered parts in build order; one per distinct cut part with its dimensions and quantity; Joinery details with one enlarged view per kind of joint; Cut list; and Sheet layout when there are sheet parts.
C2: A-DRW-1 MUST write dimensions as fractions to 1/32 in in inch documents.
C3: A-DRW-1 MUST support Letter and Tabloid, and continue a table on another page when it is longer than one.
C4: A-DRW-1 MUST offer a 1:1 template, tiled as in R-WOOD-014, for each part with a curved edge, and refer to it on the part's sheet.
C5: A-XCH-1 MUST write all chosen sheets into one PDF with "Sheet n of m" on each.
C6: A-DOC-1 MUST store the choice and order of the sheets, and A-DRW-1 redraws them from the model each time.
C7: A-UI-1 MUST let the member leave out sheets and change their order, show how many pages the result has, and warn when Test fit has open reports without stopping the export.
V1: The coffee table's chosen four sheets and a bookshelf's full set have the right content, count and scale.
<!-- file: TC-1.md -->
---
id: TC-1
title: A bookshelf's full set
verifies: [C1, C2, C3, C5]
---

GoogleTest.

**Given** a bookshelf with two equal sides and three equal shelves in 3/4 in plywood, joined with dadoes, on Letter,
**when** all sheets are exported,
**then** the PDF has 7 pages of 612 × 792 pt or turned, "Sheet 1 of 7" to "7 of 7": overall, exploded, side (quantity 2), shelf (quantity 3), joinery with one dado, cut list, sheet layout; the shelf's dimension reads 24 1/2.
<!-- file: TC-2.md -->
---
id: TC-2
title: The coffee table's four sheets
verifies: [C4, C6]
---

GoogleTest.

**Given** the coffee table with only Overall, Exploded, Leg and Joinery details chosen, saved and reopened,
**when** exported, and again after top_l becomes 48,
**then** there are four pages both times, the leg's page refers to the 1:1 template, and the overall length reads 44 and then 48.
<!-- file: TC-3.md -->
---
id: TC-3
title: The window
verifies: [C7]
---

Qt Test.

**Given** a project with an open gap in Test fit,
**when** the Plan set opens, Cut list is unticked and Exploded dragged to the front,
**then** the amber line names 1 place, the page count drops by one, Exploded is first, and Export PDF still works.
<!-- file: prose.md -->
**Requirement.** Plan set puts everything for the shop in one PDF, on Letter or Tabloid:

1. **Overall:** front, side and top, with the outer sizes.
2. **Exploded:** parts numbered in build order.
3. **One sheet per part** that is cut, with its dimensions and how many to make. Equal parts share a sheet.
4. **Joinery details:** each kind of joint, enlarged.
5. **Cut list.**
6. **Sheet layout,** when plywood or another sheet is used.

Dimensions are fractions to 1/32 in. Parts with curves can have a full-size template, spread over pages. The member can leave sheets out or change their order, and the choice is remembered. The sheets are drawn from the model each time. If Test fit still has open reports, the window says so, but the plans can be exported.

**Rationale.** The contents combine SRC-15#p6 (overview, a page per part, cut list, templates) with the coffee table's set of four sheets (SRC-26#p18): overall, exploded, leg and joinery. The four are the full set with the rest left out.

**Verification.** GoogleTest on the PDF's pages and texts; Qt Test for the window.
