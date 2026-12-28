---
id: R-WOOD-018.CR-1
target: R-WOOD-018
kind: correction
version: pending
date: 2026-12-27
issue: "#81"
summary: "as built (#81): the kerf is that of the widest saw of the parts, or 1/8 in, until it is set; a changed name or setting makes the layout out of date too; a fixed amount of work, so every computer finds the same layout"
from: ba699bb366ce
to: dff41249e114
---

## Clauses

@ C9 edit
~ A-UI-1 MUST mark the layout as out of date when a [-part-]{+part, its name, the kerf or Keep grain direction+} changes, and compute it again on Optimise or when it is opened.
@ C10 insert after C9
+ A-WOOD-1 MUST take the widest kerf of the saws whose settings the parts carry, or 1/8 in, until the member sets a kerf from 0 to 1 in.

## Files

```diff
--- /dev/null
+++ b/TC-5.md
@@ -0,0 +1,11 @@
+---
+id: TC-5
+title: The kerf of the saw
+verifies: [C10]
+---
+
+GoogleTest.
+
+**Given** parts without a saw, then one cut with a saw of 1.8 mm, then one of 4 mm,
+**when** the kerf is read each time, and then set to 2.4 mm,
+**then** it is 1/8 in, 1.8 mm, 4 mm and then 2.4 mm.
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** The parts are arranged on real sheets, usually 48 × 96 in, with the width of the saw's cut (1/8 in) between them. Their grain follows the sheet's grain while "Keep grain direction" is on; otherwise they may be turned. Every layout can be cut on a table saw, with cuts that go right across the piece in hand, and the first three cuts are numbered. Parts that are not rectangular count as their surrounding rectangle. Each sheet shows how much of it is used, for example "81 % used". A part too large for a sheet is listed and the rest is laid out. The result is the same every time, takes at most 5 seconds for 60 parts, and prints one page per sheet with names, sizes and grain. If a part changes, the layout is marked as out of date.
+**Requirement.** The parts are arranged on real sheets, usually 48 × 96 in, with the width of the saw's cut between them: that of the saw chosen for the parts, or 1/8 in, or what the member types. Their grain follows the sheet's grain while "Keep grain direction" is on; otherwise they may be turned. Every layout can be cut on a table saw, with cuts that go right across the piece in hand, and the first three cuts are numbered. Parts that are not rectangular count as their surrounding rectangle. Each sheet shows how much of it is used, for example "81 % used". A part too large for a sheet is listed and the rest is laid out. The result is the same every time, takes at most 5 seconds for 60 parts, and prints one page per sheet with names, sizes and grain. If a part or a setting changes, the layout is drawn paler and marked as out of date until Optimise is clicked or the tab is opened again.
 
@@ -4,2 +4,4 @@
 
+**As built (#81).** The layout is worked out in the background by the view `sheet_layout`; meanwhile Optimise reads Cancel. It tries many orders of the parts within a fixed amount of work, not a fixed time, so that every computer finds the same layout. It is a good layout, not proven to be the best one. A page is Letter, or A4 in a project in millimetres, laid sideways. The kerf of 1/8 in agrees with a common 10 in blade (Freud P410: 0.126 in).
+
 **Verification.** GoogleTest with exact fits; every result is checked for distance, edges, grain and cuts.
```
