---
id: R-VIEW-015.CR-3
target: R-VIEW-015
kind: correction
version: 0.10.1
date: 2026-12-15
issue: "#168"
summary: "audit (#168): items brought in line with what is built; R-VIEW-015 gains C11 (size of the row, F-VIEW-1.AC13) and TC-3, R-SKT-012 TC-8 for C8"
from: 4480935c43de
to: 7cc49bc57a61
---

## Clauses

@ meta.source
- [F-VIEW-1.C2, F-VIEW-1.AC7, F-VIEW-1.AC8, SRC-35, SRC-36]
+ [F-VIEW-1.C2, F-VIEW-1.C9, F-VIEW-1.AC7, F-VIEW-1.AC8, F-VIEW-1.AC13, F-VIEW-1.AC14, SRC-35, SRC-36]
@ C11 insert after C10
+ A-UI-1 MUST keep the row, without the view cube or the axis widget, within 10 % of the width and 5 % of the height of the 3D view in a window of 1280 × 800 at 100 % scale.

## Files

```diff
--- /dev/null
+++ b/TC-3.md
@@ -0,0 +1,11 @@
+---
+id: TC-3
+title: The row is small in a small window
+verifies: [C11]
+---
+
+Qt Test, shell (`viewport_buttons_test`; the test is not written yet, see the issue filed in the audit #168).
+
+**Given** a project with a box in a window of 1280 × 800 at 100 % scale, the view cube showing, then the axis widget.
+**When** the bounds of the four buttons are read together with the size of the 3D view.
+**Then** the row is at most 10 % of the width and 5 % of the height of the 3D view (102 × 24 px against about 1200 × 700 px), with the cube and with the axes.
--- a/prose.md
+++ b/prose.md
@@ -6,2 +6,4 @@
 
+C11 is the size of the row as built: four buttons of 24 px with 2 px between them are 102 × 24 px at 100 %. Below 1440 px the side panels become rails, so the 3D view of a 1280 × 800 window is about 1200 px wide and the row takes about 8.5 % of it; its height is a little over 3 % of the view.
+
 **Verification.** Qt Test reads positions, sizes, names and tooltips, and the contrast from a rendered picture.
```
