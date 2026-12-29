---
id: R-DRW-010.CR-1
target: R-DRW-010
kind: correction
version: pending
date: 2026-12-28
issue: "#87"
summary: "as built (#87): what gets no symbol and that the tool says so, which frames are refused, the diameter sign for every axis, and the standard named on the sheet"
from: b5cba1ab4e65
to: 213257497527
---

## Clauses

@ C4 edit
~ A-DRW-1 MUST draw the surface finish symbol with its Ra value once on each face marked as machined, in a view where that face is seen [-edge-on.-]{+edge-on as a line or a circle; a marked face that no view of the sheet shows so gets none.+}
@ C6 insert after C5
+ A-UI-1 MUST say, while the tool Finish symbol is on, how many marked faces of the drawn part have no symbol on the sheet.
@ C7 insert after C6
+ A-DRW-1 MUST name in small text on a sheet with finish symbols the standard they follow, "Finish symbols: ISO 1302:2002, Ra in µm".

## Files

```diff
--- /dev/null
+++ b/TC-3.md
@@ -0,0 +1,11 @@
+---
+id: TC-3
+title: A marked face without a symbol
+verifies: [C6, C7]
+---
+
+GoogleTest and Qt Test.
+
+**Given** a plate with its bottom and its top marked as machined, and a sheet with a top view only,
+**when** the test starts the tool Finish symbol, then makes the same sheet with a front view,
+**then** the first sheet has no symbol and the hint bar counts the marked faces without one; the second has the symbols and the small text "Finish symbols: ISO 1302:2002, Ra in µm".
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** A shop drawing says in its title block how exact the part must be where nothing else is written: "Unless stated: ±0.1 mm, angles ±0.5°", or ±0.005 in for inch drawings. The member can change it for a sheet. Dimensions with their own tolerance or fit keep it. Each face marked as machined carries the finish symbol with its roughness, such as Ra 3.2, once, in a view that shows the face from the side. Removing the mark removes the symbol.
+**Requirement.** A shop drawing says in its title block how exact the part must be where nothing else is written: "Unless stated: ±0.1 mm, angles ±0.5°", or ±0.005 in for inch drawings. The member can change it for a sheet. Dimensions with their own tolerance or fit keep it. Each face marked as machined carries the finish symbol with its roughness, such as Ra 3.2, once, in a view that shows the face from the side. Removing the mark removes the symbol. A cone, a ball or a slanted face is not a line or a circle in any view, so it gets no symbol; the tool Finish symbol says how many marked faces are without one. Small text on the sheet names the standard of the symbols, so that the shop knows how to read them.
 
```
