---
id: R-CAM-009.CR-1
target: R-CAM-009
kind: correction
version: pending
date: 2026-12-30
issue: "#92"
summary: "as built (#92): one operation for each step of the history, an outline that waits for the other side, the published or typed depth of a pass, own offsets in place of Clipper2, fewer tabs where four do not fit, and the controls of the panel and the setup list"
from: 4c9adbc7abbe
to: 4ad5dd52b16c
---

## Clauses

@ C2 edit
~ A-CAM-1 MUST order new operations as pin holes, facing, pockets,{+ openings,+} holes, countersinks, engraving and the outline, with the outline always last in the [-job.-]{+job; it MUST NOT add the outline while the only setup leaves shapes for the other side.+}
@ C10 edit
~ A-REND-1 MUST draw cutting moves as solid lines and moves above the stock as dotted lines, with only the selected operation at full [-strength.-]{+strength, or all of them while no operation is selected.+}

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -3,3 +3,3 @@
 - The toolpath engine must create one operation for each machining feature that can be reached from the setup's side, taking the shape, the depth and the side from the feature.
-- The toolpath engine must order new operations as pin holes, facing, pockets, holes, countersinks, engraving and the outline, with the outline always last in the job.
+- The toolpath engine must order new operations as pin holes, facing, pockets, openings, holes, countersinks, engraving and the outline, with the outline always last in the job; while the only setup leaves shapes for the other side, the outline waits for that side.
 - The toolpath engine must refuse a manual order that puts the outline before another operation of the same side, or anything before the pin holes.
@@ -8,3 +8,3 @@
 - The toolpath engine must limit the depth to the stock's thickness, and must end a through cut 0.5 mm below the stock.
-- The viewport must draw cutting moves as solid lines and moves above the stock as dotted lines, with only the selected operation at full strength.
+- The viewport must draw cutting moves as solid lines and moves above the stock as dotted lines, with only the selected operation at full strength, or all of them while no operation is selected.
 
@@ -12,2 +12,4 @@
 
+**As built (#92).** One step of the history gives one operation, so a pattern of slots is one pocket. Holes, countersinks and engraving get their operation and wait for their toolpath (#93). No facing is proposed: the model does not say that a blank is uneven.
+
 **Verification.** GoogleTest uses the router table model and edits it. The router table top gives five operations for setup A without any entry by the member.
```
