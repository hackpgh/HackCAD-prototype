---
id: R-CAM-035.CR-4
target: R-CAM-035
kind: correction
version: pending
date: 2026-12-31
issue: 125
summary: "As built (#125): a board of the project gives the same copper as its exported files, and the test compares both again"
from: 62f2e8ad446d
to: 0a3bc013ca40
---

## Clauses

(none)

## Files

```diff
--- a/TC-2.md
+++ b/TC-2.md
@@ -8,3 +8,3 @@
 
-**Given** the board's copper as SVG and as DXF, each in millimetres and in inches.
+**Given** the night light as a board of the project, and its copper as SVG and as DXF, each in millimetres and in inches.
 
@@ -12,2 +12,2 @@
 
-**Then** the four paths are equal within 0.01 mm, every net is separated, and no trace is narrower by more than 0.02 mm.
+**Then** the paths of all five are equal within 0.01 mm, every net is separated, and no trace is narrower by more than 0.02 mm.
--- a/prose.md
+++ b/prose.md
@@ -15,3 +15,3 @@
 
-**Rationale.** An uncut gap is a short circuit, so it has to block posting (SRC-16#p26). **Assumed:** 3 passes, 50% overlap, the depth limits, and a tip of 0.1 mm for the night light's 30° V-bit; its source gives no tip width (SRC-21#p2). As built (#100), the layers come from files; a board of the project follows with #125. A file does not name its nets, so a trace that is broken by mistake counts as two. A gap that is at most 0.005 mm narrower than the pass is cut, and each side loses less than that; the value is assumed. With an overlap under 50%, thin threads of copper can stay between passes. The simulation checks the finished moves against the copper once more.
+**Rationale.** An uncut gap is a short circuit, so it has to block posting (SRC-16#p26). **Assumed:** 3 passes, 50% overlap, the depth limits, and a tip of 0.1 mm for the night light's 30° V-bit; its source gives no tip width (SRC-21#p2). The layers come from files (#100) or from a board of the project (#125), which gives the same copper. A file does not name its nets, so a trace that is broken by mistake counts as two. A gap that is at most 0.005 mm narrower than the pass is cut, and each side loses less than that; the value is assumed. With an overlap under 50%, thin threads of copper can stay between passes. The simulation checks the finished moves against the copper once more.
 
```
