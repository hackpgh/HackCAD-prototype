---
id: F-ELEC-5.CR-1
target: F-ELEC-5
kind: correction
version: pending
date: 2027-01-01
issue: "#122"
summary: "as built (#122): four switches of a D-pad share one cross, a display is centred by its outline, the direction turns when the opening was drawn by itself, and the sample gets its name when it is saved"
from: e37be6a430ce
to: b72e3aad21a4
---

## Clauses

@ AC5 edit
~ The handheld's front shell gets {+openings for its +}11 [-control openings,-]{+controls,+} each 0.4 mm larger than its [-cap,-]{+cap;+} [-including-]{+the+} [-a-]{+four+} [-cross-]{+switches+} [-for-]{+of+} the D-pad{+ share one cross+} (UC-2) (SRC-19#p17, step 14).
@ AC8 edit
~ A display positioned from the case's screen window is centred on that window {+by its outline +}and stays centred when the window moves (UC-3) (SRC-28#p19).
@ AC9 edit
~ The direction of drive can be [-reversed,-]{+reversed when the opening was drawn by itself,+} and a choice that would make the case and the part drive each other is refused with a reason (UC-3) (SRC-28#p19).
@ AC10 edit
~ The handheld sample opens as a [-copy-]{+copy, which gets its name when it is saved,+} with its controls placed, its pins mapped, its board routed and its case fitted (UC-4) (SRC-19#p27).

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -5 +5,3 @@
 It also works the other way round. A screen or button can be placed from an opening that already exists in the case. HackCAD always shows which side drives the other, and it refuses loops.
+
+A wrong case is noticed only after hours of printing, so HackCAD says what it checked and what the member has to measure.
```
