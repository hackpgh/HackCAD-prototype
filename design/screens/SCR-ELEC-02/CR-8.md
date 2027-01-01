---
id: SCR-ELEC-02.CR-8
target: SCR-ELEC-02
kind: correction
version: pending
date: 2026-12-31
issue: "#117"
summary: "as built (#117): linking a KiCad or STEP file works, from the card in Add board and from the suggestion above 50 connections; the refusals, the panel, the banner and the states after an undone reload and for a file on another computer as they are shown"
pins: [definition@0.12.4]
from: 2aa667067318
to: bdc06f093ba0
---

## Clauses

@ E20 edit
~ KiCad suggestion | boards over 50 connections | "This board has 64 connections. KiCad is a better tool for it." with Link a KiCad file and Not now, in the panel; Not now is kept with the board. Link a KiCad file [-is-]{+opens+} [-disabled,-]{+DLG-ELEC-01+} [-as-]{+with+} [-linking-]{+that card picked; the board that+} is [-not-]{+drawn+} [-built yet (#117)-]{+stays+}
@ S7 edit
~ state linked board: the board comes from KiCad → every editing tool is disabled, and the panel of SCR-ELEC-04 is [-shown.-]{+shown;+} [-Not-]{+Board,+} [-built-]{+Design+} [-yet-]{+check+} [-(#117)-]{+and Board to 3D stay enabled+}

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -8,2 +8,2 @@
 
-The picture also shows what later issues add: jumpers, overlaps, gaps, the case and KiCad.
+The picture also shows what later issues add: jumpers, overlaps, gaps and the case.
```
