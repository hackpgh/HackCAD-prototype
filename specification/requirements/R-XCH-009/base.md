---
id: R-XCH-009
title: Drawing sheets to PDF
status: active
version: 0.2.0
rev: 0
page: REQ.XCH
slot: reqs
order: 9
source: [F-XCH-4.AC1, F-XCH-4.AC2, F-XCH-4.AC5, F-XCH-4.C6, SRC-15#p52, SRC-15#p59, SRC-16#p18]
constrained_by: [A-XCH-1, A-DRW-1]
design: [DLG-EXPORT-03, UC-EXPORT-04]
hash: efe1de47823c
pins: [specification@0.20.9]
---

C1: A-XCH-1 MUST write a PDF from a sheet's vector drawing, with no page content turned into an image other than pictures.
C2: A-XCH-1 MUST make each page exactly the sheet's size (A4, A3, Letter or Tabloid, upright or sideways) and draw at the sheet's scale, within 0.1 mm over 100 mm.
C3: A-XCH-1 MUST write one page per sheet, in order, into one file.
C4: A-XCH-1 MUST embed every font it uses, so that the text can be searched and looks the same without the font installed.
C5: A-XCH-1 MUST draw dimensions in the Standard style, whatever the member's setting is.
C6: A-XCH-1 MUST set the file to print at actual size in viewers that respect this setting.
C7: A-XCH-1 MUST use a solid line for visible edges and a dashed one for hidden edges, with line widths in mm that do not depend on the scale.
V1: A 100 mm reference line measures 100 mm in the parsed PDF.
<!-- file: TC-1.md -->
---
id: TC-1
title: True scale
verifies: [C1, C2, C3]
---

GoogleTest and a PDF parser in CI.

**Given** a Letter sheet at 1:1 with a 100 mm line, and a Tabloid sheet, sideways, at 1:4 with a 508 mm edge.
**When** both are exported into one file and parsed.
**Then** the file has two pages of 215.9 × 279.4 mm and 431.8 × 279.4 mm; the line is 100 ± 0.1 mm; the edge is 127 ± 0.1 mm; and the pages hold vector paths and no full-page image.
<!-- file: TC-2.md -->
---
id: TC-2
title: Text, style and lines
verifies: [C4, C5, C6, C7]
---

GoogleTest and a PDF parser in CI.

**Given** a sheet with the note "Ø22 H7", two equal radii of 6 driven by the parameter `r_corner`, and a hidden edge, with the member's style set to Guided; at 1:1 and 1:4.
**When** it is exported and parsed.
**Then** every font is embedded and the text "Ø22 H7" is found; the radius label is "2X R6" and `r_corner` is not found; the print scaling preference is "none"; the hidden edge has a dash pattern; and the line widths are the same at both scales.
<!-- file: TC-M1.md -->
---
id: TC-M1
title: With a ruler
verifies: [C2, C6]
---

Manual, once per release.

**Given** the Letter page from TC-1.
**When** it is printed at actual size and the line is measured.
**Then** it is 100 ± 0.5 mm long.
<!-- file: prose.md -->
**Requirement.** Drawing sheets export as PDF with true vector lines. Each page has exactly the size of the sheet: A4, A3, Letter or Tabloid, upright or sideways. Sizes are true to the sheet's scale within 0.1 mm over 100 mm (tolerance assumed). All sheets go into one file in order. Fonts are embedded, so the text is searchable and looks the same everywhere. Dimensions always use the plain Standard style, even for a member who works in the Guided style. The file asks the viewer to print at actual size. Visible edges are solid and hidden ones dashed, with line widths that do not change with the scale.

**Rationale.** Members measure printed plans with a ruler (SRC-15#p52).

**Verification.** CI parses the PDF and measures it; a person measures a print.
