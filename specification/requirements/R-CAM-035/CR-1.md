---
id: R-CAM-035.CR-1
target: R-CAM-035
kind: revision
version: pending
date: 2026-12-31
issue: "#100"
summary: Copper comes from files, nets are pieces of copper, a crossing outline is refused, and which gaps still count as wide enough, as built (#100)
from: 3230cc079277
to: 306e581d9994
---

## Clauses

@ meta.design
- [SCR-CAM-05.E1, SCR-CAM-05.E3, SCR-CAM-05.E4, SCR-CAM-05.S1, SCR-CAM-05.A1]
+ [DLG-CAM-07.E1, DLG-CAM-07.E2, DLG-CAM-07.E3, DLG-CAM-07.S1, SCR-CAM-05.E1, SCR-CAM-05.E3, SCR-CAM-05.E4, SCR-CAM-05.S1, SCR-CAM-05.A1]
@ C1 edit
~ A-CAM-1 MUST accept copper, hole and outline layers[- from a board, or-] from imported SVG or DXF files assigned to those [-roles.-]{+roles, and SHOULD accept them from a board of the project.+}
@ C2 edit
~ A-CAM-1 MUST [-report-]{+refuse+} an {+outline that is +}open [-outline-]{+or crosses itself, and report it+} by layer and place.
@ C6 edit
~ A-CAM-1 MUST mark every gap between different nets that is narrower than one [-pass,-]{+pass by more than 0.005 mm,+} with both [-widths.-]{+widths; each separate piece of copper counts as a net.+}

## Files

```diff
--- a/TC-2.md
+++ b/TC-2.md
@@ -8,3 +8,3 @@
 
-**Given** the board's copper from the board itself, as SVG and as DXF.
+**Given** the board's copper as SVG and as DXF, each in millimetres and in inches.
 
@@ -12,2 +12,2 @@
 
-**Then** the three paths are equal within 0.01 mm, every net is separated, and no trace is narrower by more than 0.02 mm.
+**Then** the four paths are equal within 0.01 mm, every net is separated, and no trace is narrower by more than 0.02 mm.
--- a/TC-4.md
+++ b/TC-4.md
@@ -8,3 +8,3 @@
 
-**Given** an outline layer with a 0.3 mm gap, and depths of 0.01 and 0.8 mm.
+**Given** an outline layer with a 0.3 mm gap, one that crosses itself, and depths of 0.01 and 0.8 mm.
 
@@ -12,2 +12,2 @@
 
-**Then** the layer and the place are named, and both depths are refused.
+**Then** the layer and the place are named for each, and both depths are refused.
--- a/prose.md
+++ b/prose.md
@@ -2,3 +2,3 @@
 
-- The toolpath engine must accept copper, hole and outline layers from a board, or from imported SVG or DXF files assigned to those roles, and must report an open outline by layer and place.
+- The toolpath engine must accept copper, hole and outline layers from imported SVG or DXF files assigned to those roles, should accept them from a board of the project, and must refuse an outline that is open or crosses itself and report it by layer and place.
 - The toolpath engine must work out the width of one pass as tip width + 2 x depth x tan(angle / 2).
@@ -6,3 +6,3 @@
 - The toolpath engine must not remove copper that belongs to a trace or pad by more than 0.02 mm.
-- The toolpath engine must mark every gap between different nets that is narrower than one pass, with both widths, must leave such a gap uncut, and must treat it as a finding that blocks posting.
+- The toolpath engine must mark every gap between different nets that is narrower than one pass by more than 0.005 mm, with both widths, must count each separate piece of copper as a net, must leave such a gap uncut, and must treat it as a finding that blocks posting.
 - The toolpath engine must offer an owned bit, or a smaller depth down to the copper's thickness plus 0.03 mm, that would fit the narrowest gap, if there is one.
@@ -10,4 +10,4 @@
 
-**Rationale.** An uncut gap is a short circuit, so it has to block posting (SRC-16#p26). **Assumed:** 3 passes, 50% overlap, the depth limits, and a tip of 0.1 mm for the night light's 30° V-bit; its source gives no tip width (SRC-21#p2).
+**Rationale.** An uncut gap is a short circuit, so it has to block posting (SRC-16#p26). **Assumed:** 3 passes, 50% overlap, the depth limits, and a tip of 0.1 mm for the night light's 30° V-bit; its source gives no tip width (SRC-21#p2). As built (#100), the layers come from files; a board of the project follows with #125. A file does not name its nets, so a trace that is broken by mistake counts as two. A gap that is at most 0.005 mm narrower than the pass is cut, and each side loses less than that; the value is assumed. With an overlap under 50%, thin threads of copper can stay between passes. The simulation checks the finished moves against the copper once more.
 
-**Verification.** GoogleTest works out widths by formula and floods the copper after the cut to look for connections. After isolation, every net is separated from its neighbours in the simulation, or the gap is named.
+**Verification.** GoogleTest works out widths by formula and floods the copper after the cut to look for connections, also on random copper on both sides, on a raster that shares nothing with the calculation. After isolation, every net is separated from its neighbours in the simulation, or the gap is named.
```
