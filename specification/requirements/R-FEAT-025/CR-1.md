---
id: R-FEAT-025.CR-1
target: R-FEAT-025
kind: correction
version: 0.19.13
date: 2026-12-20
issue: "#45"
summary: "as built (#45): Fit panel with a fit drop-down, the gap section in the panel, Test fit as OK and five gap buttons; the Part it holds field of Extrude makes a socket; held parts are bodies made before; milled corners get reliefs; test pieces in a part of their own with the gap on a tab; values saved to the project's printer"
from: 6b9bbd151908
to: 811c1fac5b5d
---

## Clauses

@ C1 edit
~ A-UI-1 MUST [-open-]{+show in the panel+} a {+magnified +}section [-across-]{+of the part, the wall and+} the gap when a fit is chosen, scaled so that the gap is at least 20 px wide, with the gap and the scale as [-text.-]{+text ("gap 0.2 mm per side · drawn 50:1").+}
@ C2 edit
~ A-EVAL-1 MUST make [-a-]{+the+} test [-piece-]{+pieces+} for a fit as a [-separate-]{+new+} project [-part:-]{+part of their own, "Test fit · <fit>":+} a ring 5 mm high with a 3 mm wall for a round part, and a 5 mm high frame {+with a 5 mm wall +}for another shape.
@ C3 edit
~ A-EVAL-1 MUST make five test pieces, at the current gap and at 0.05 and 0.10 mm less and more, each with its [-value-]{+gap+} [-engraved.-]{+engraved on a tab below it.+}
@ C4 edit
~ A-PROF-1 MUST save the value the member picks to the [-printer,-]{+project's printer (or machine),+} marked [-"Test-]{+as+} [-fit"-]{+a test fit+} with the date, and A-PRM-1 MUST update every use of that fit in the open project.
@ C6 edit
~ A-UI-1 MUST say in the hint bar how many places were [-updated.-]{+updated ("Saved 0.25 mm · 6 places updated").+}

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -8,6 +8,6 @@
 
-**Given** the bin's foot in its cell.
+**Given** a Ø8 pin standing in a block.
 
-**When** Clearance is chosen.
+**When** the Fit tool picks the pin with Slip, and then Press is chosen.
 
-**Then** the section opens by itself, the gap is at least 20 px wide, and "0.25 mm" and the scale are readable as text.
+**Then** the section is open, the gap is at least 20 px wide for both, and "0.2 mm" and the scale are readable as text.
```
