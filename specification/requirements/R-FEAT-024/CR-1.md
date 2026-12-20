---
id: R-FEAT-024.CR-1
target: R-FEAT-024
kind: correction
version: 0.19.13
date: 2026-12-20
issue: "#45"
summary: "as built (#45): Fit panel with a fit drop-down, the gap section in the panel, Test fit as OK and five gap buttons; the Part it holds field of Extrude makes a socket; held parts are bodies made before; milled corners get reliefs; test pieces in a part of their own with the gap on a tab; values saved to the project's printer"
from: 7b29acff4100
to: b3f23de0ce50
---

## Clauses

@ C1 edit
~ A-EVAL-1 MUST cut a pocket with the outline of the picked {+part, a body made before the socket in the same +}part{+ or an earlier one,+} where it crosses the picked face, enlarged by the fit on every side, to the given [-depth.-]{+depth (the Distance of Extrude, shown as Depth).+}
@ C4 replace
- A-EVAL-1 MUST keep corners of the pocket sharp for printed parts and at least as round as the tool's radius for milled ones.
+ A-EVAL-1 MUST keep corners of the pocket sharp for printed parts, and for milled ones (a machining project whose machine names a tool) cut a relief into each inner corner of the pocket, a circle of the tool's radius reaching 0.01 mm past the corner, so that a square part clears it.
@ C5 edit
~ A-EVAL-1 MUST [-return-]{+refuse+} [-an-]{+the+} [-error-]{+socket+} when the part does not cross the face's [-plane,-]{+plane ("The part does not reach this face."),+} or{+ when+} the pocket leaves a wall thinner than 0.4 mm, [-and name-]{+naming+} the [-place.-]{+place and the wall ("The wall at (x, y, z) is 0.2 mm; …").+}

## Files

```diff
--- a/TC-3.md
+++ b/TC-3.md
@@ -12,2 +12,2 @@
 
-**Then** the milled pocket has corners of 1.5875 mm radius that the bar clears; the other two are refused with the wall's place and with "The part does not reach this face".
+**Then** the milled pocket has a relief of 1.5875 mm radius in each corner, so the bar clears it; the other two are refused with the wall's place and with "The part does not reach this face".
```
