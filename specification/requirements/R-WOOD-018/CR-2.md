---
id: R-WOOD-018.CR-2
target: R-WOOD-018
kind: revision
version: pending
date: 2026-12-30
issue: "#418"
summary: "as built (#418): one count for every list: the cut list, lumber order, sheet layout, plan set, print quantities and export by process count each part as often as it is placed in Assembly, and name the drawn parts that are not placed"
from: dff41249e114
to: ed74c5b3fefb
---

## Clauses

@ C1 edit
~ A-WOOD-1 MUST place every sheet part, in its [-quantity,-]{+quantity in the cut list,+} on as few sheets of its stock as it finds, with at least the saw's kerf between parts and no part over the edge.
@ C9 edit
~ A-UI-1 MUST mark the layout as out of date when a part, its name,{+ how often it is placed,+} the kerf or Keep grain direction changes, and compute it again on Optimise or when it is opened.
@ C11 insert after C10
+ A-UI-1 MUST name beside the layout the drawn parts that are not placed in Assembly while others are, and that the layout therefore leaves out.

## Files

```diff
--- /dev/null
+++ b/TC-6.md
@@ -0,0 +1,13 @@
+---
+id: TC-6
+title: Lays out every placing
+verifies: [C1, C9, C11]
+---
+
+**Runner.** GoogleTest (core)
+
+**Given** a part from a sheet, laid out once, and a second drawn part.
+
+**When** the first part is placed several times in Assembly and nothing else changes.
+
+**Then** the old layout is out of date, the new one has a board for each placing, and the second part is named as not placed.
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** The parts are arranged on real sheets, usually 48 × 96 in, with the width of the saw's cut between them: that of the saw chosen for the parts, or 1/8 in, or what the member types. Their grain follows the sheet's grain while "Keep grain direction" is on; otherwise they may be turned. Every layout can be cut on a table saw, with cuts that go right across the piece in hand, and the first three cuts are numbered. Parts that are not rectangular count as their surrounding rectangle. Each sheet shows how much of it is used, for example "81 % used". A part too large for a sheet is listed and the rest is laid out. The result is the same every time, takes at most 5 seconds for 60 parts, and prints one page per sheet with names, sizes and grain. If a part or a setting changes, the layout is drawn paler and marked as out of date until Optimise is clicked or the tab is opened again.
+**Requirement.** The parts, each in its quantity in the cut list, are arranged on real sheets, usually 48 × 96 in, with the width of the saw's cut between them: that of the saw chosen for the parts, or 1/8 in, or what the member types. Their grain follows the sheet's grain while "Keep grain direction" is on; otherwise they may be turned. Every layout can be cut on a table saw, with cuts that go right across the piece in hand, and the first three cuts are numbered. Parts that are not rectangular count as their surrounding rectangle. Each sheet shows how much of it is used, for example "81 % used". A part too large for a sheet is listed and the rest is laid out. The result is the same every time, takes at most 5 seconds for 60 parts, and prints one page per sheet with names, sizes and grain. A drawn part that is not placed in Assembly while others are is left out and named. If a part, how often it is placed or a setting changes, the layout is drawn paler and marked as out of date until Optimise is clicked or the tab is opened again.
 
```
