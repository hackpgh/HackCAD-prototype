---
id: R-WOOD-014.CR-1
target: R-WOOD-014
kind: correction
version: pending
date: 2026-12-27
issue: "#79"
summary: "as built (#79): the turning profile and its 1:1 template"
from: 080d1d2fab1d
to: 8daac512da92
---

## Clauses

@ C2 edit
~ A-DRW-1 MUST tile the drawing over pages of Letter or Tabloid with a 1/2 in margin and a 1/2 in overlap, with matching cross marks and "page 1 of 2" on every [-page.-]{+page; it MUST refuse a part that is wider than the paper, naming the larger paper when that is wide enough.+}
@ C3 edit
~ A-DRW-1 MUST print on every page a check square of 1 in, or 25 mm in millimetre documents, with the words "This square is 1 [-in".-]{+in", or "This square is 25 mm".+}

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,4 @@
 **Requirement.** The template is the whole profile at full size, with its centre line and a numbered mark at each station, and a table with every station's distance from the top and its diameter. It is spread over Letter or Tabloid pages with a 1/2 in margin. Pages overlap by 1/2 in and have cross marks for taping them together. Every page has a square marked "This square is 1 in" (25 mm in metric projects). Before the print window opens, a reminder asks the member to choose Actual size and to measure the square afterwards. The PDF is the same drawing.
+
+**As built (#79).** The template opens from the Drawing toolbar, which shows Turning template while the project has a turned part. The pages lie across, so that the leg runs from page to page; its length decides how many there are, and the leg of 18 1/4 in needs two on both papers. Stations are the points with a diameter, numbered from the top; the square top has no row of its own. The drawing shows the turned shape, not cuts that were made after it, such as mortises. Only Letter and Tabloid can be chosen, also in a project in millimetres. The reminder has Continue and Cancel. Letter is 8 1/2 by 11 in and Tabloid 11 by 17 in (ANSI/ASME Y14.1, sizes A and B).
 
```
