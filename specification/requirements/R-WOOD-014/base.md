---
id: R-WOOD-014
title: Full-size turning template
status: active
version: 0.2.0
rev: 0
page: REQ.WOOD
slot: reqs
order: 14
source: [F-WOOD-5.C4, F-WOOD-5.C5, F-WOOD-5.AC3, F-WOOD-5.AC4]
constrained_by: [A-DRW-1, A-UI-1, M-DRW-1]
design: [DLG-WOOD-02.E1, DLG-WOOD-02.E2, DLG-WOOD-02.E3, DLG-WOOD-02.E4, DLG-WOOD-02.E5, DLG-WOOD-02.S1, DLG-WOOD-02.I2, DLG-WOOD-02.A1, DLG-WOOD-02.I1]
requires: [R-WOOD-013, R-DRW-001]
hash: 080d1d2fab1d
pins: [specification@0.21.3]
---

C1: A-DRW-1 MUST draw the full profile at 1:1 with its centre line, a mark and number at every station, and the square part where there is one.
C2: A-DRW-1 MUST tile the drawing over pages of Letter or Tabloid with a 1/2 in margin and a 1/2 in overlap, with matching cross marks and "page 1 of 2" on every page.
C3: A-DRW-1 MUST print on every page a check square of 1 in, or 25 mm in millimetre documents, with the words "This square is 1 in".
C4: A-DRW-1 MUST print a table with each station's number, distance from the top and diameter.
C5: A-UI-1 MUST show the reminder to choose Actual size before the system's print window opens, every time.
C6: A-DRW-1 MUST use the same drawing for the PDF and for printing.
V1: The leg's template has two Letter pages, true lengths in the PDF, and a square that measures 1 in on paper.
<!-- file: TC-1.md -->
---
id: TC-1
title: Pages and lengths
verifies: [C1, C2, C3, C6]
---

GoogleTest.

**Given** the leg of R-WOOD-013.TC-1 on Letter,
**when** the template is saved as a PDF,
**then** it has 2 pages; page 1 shows 0 to 10 in and page 2 from 9 1/2 in; the distance between the marks at 5 1/2 and 7 1/2 is 144 pt ± 0.1; each page has a square with sides of 72 pt.
<!-- file: TC-2.md -->
---
id: TC-2
title: Station table
verifies: [C4]
---

GoogleTest.

**Given** the same leg,
**when** the table is read,
**then** it has five rows with the stations and diameters as fractions, the second being 2 · 6 1/2 · Ø1 1/2.
<!-- file: TC-3.md -->
---
id: TC-3
title: The reminder
verifies: [C5]
---

Qt Test.

**Given** the template window,
**when** Print is clicked twice in a row, continuing each time,
**then** the reminder with "Actual size" comes both times, before the print window.
<!-- file: TC-M1.md -->
---
id: TC-M1
title: On paper
verifies: [C3]
---

Manual, with an ordinary office printer.

Print the template at Actual size. The square must measure 1 in ± 1/64 both ways, and the taped template 18 1/4 in ± 1/16. Print again with Fit to page: the square must be visibly smaller.
<!-- file: prose.md -->
**Requirement.** The template is the whole profile at full size, with its centre line and a numbered mark at each station, and a table with every station's distance from the top and its diameter. It is spread over Letter or Tabloid pages with a 1/2 in margin. Pages overlap by 1/2 in and have cross marks for taping them together. Every page has a square marked "This square is 1 in" (25 mm in metric projects). Before the print window opens, a reminder asks the member to choose Actual size and to measure the square afterwards. The PDF is the same drawing.

**Rationale.** A leg of 18 1/4 in needs two Letter pages, as in SRC-26#p8. A printer that fits the page shrinks by a few percent, which ruins a template (UF-54). Margin and overlap are assumed.

**Verification.** GoogleTest measures the PDF; a manual check measures paper.
