---
id: R-CAM-015.CR-1
target: R-CAM-015
kind: correction
version: pending
date: 2026-12-30
issue: "#93"
summary: "as built (#93): the bit stays 0.5 mm off a wall, no way deeper than the cutting length, a warning for a thick pass, no path when the bit cannot come from beside the blank, and clamps are not known yet"
from: af6bd9eb147a
to: 81550b8d0c0f
---

## Clauses

@ C1 edit
~ A-CAM-1 MUST cover the whole chosen face with passes that overlap by at least 10% of the tool's diameter and run past its edges by half of the diameter, unless a neighbouring wall [-or a clamp -]is in the way.
@ C2 edit
~ A-CAM-1 MUST remove exactly the allowance, in the number of passes or the depth per pass that the member [-chose.-]{+chose, MUST NOT take a bit deeper than its cutting length and MUST warn when a pass is deeper than the bit is known to take.+}
@ C3 edit
~ A-CAM-1 MUST keep the tool out of neighbouring walls and report the strip that it could not [-face.-]{+face; the tool stays 0.5 mm off a wall.+}
@ C4 edit
~ A-CAM-1 MUST approach the first cut from outside the [-stock.-]{+stock, and MUST make no path when the tool cannot get to all of the face from there.+}

## Files

```diff
--- /dev/null
+++ b/TC-3.md
@@ -0,0 +1,13 @@
+---
+id: TC-3
+title: Random faces
+verifies: [C1, C2, C3, C4]
+---
+
+**Runner.** GoogleTest (core)
+
+**Given** 24 random parts with a wall along one side, blanks of random size, and flat bits of random widths and cutting lengths.
+
+**When** the top is faced.
+
+**Then** each operation has a reason why there is no path, or a path that stays off the wall and above the face, within the cutting length, and comes into the material from beside the blank.
--- a/prose.md
+++ b/prose.md
@@ -2,9 +2,9 @@
 
-- The toolpath engine must cover the whole chosen face with passes that overlap by at least 10% of the tool's diameter and run past its edges by half of the diameter, unless a neighbouring wall or a clamp is in the way.
-- The toolpath engine must remove exactly the allowance, in the number of passes or the depth per pass that the member chose.
-- The toolpath engine must keep the tool out of neighbouring walls and report the strip that it could not face.
-- The toolpath engine must approach the first cut from outside the stock.
+- The toolpath engine must cover the whole chosen face with passes that overlap by at least 10% of the tool's diameter and run past its edges by half of the diameter, unless a neighbouring wall is in the way.
+- The toolpath engine must remove exactly the allowance, in the number of passes or the depth per pass that the member chose, must not take a bit deeper than its cutting length and must warn when a pass is deeper than the bit is known to take.
+- The toolpath engine must keep the tool out of neighbouring walls and report the strip that it could not face; the tool stays 0.5 mm off a wall.
+- The toolpath engine must approach the first cut from outside the stock, and must make no path when the tool cannot get to all of the face from there.
 
-**Rationale.** The casting tutorial faces 2 mm in two passes (SRC-22#p14, SRC-22#p15). Running past the edge avoids a ridge. The overlap is assumed.
+**Rationale.** The casting tutorial faces 2 mm in two passes (SRC-22#p14, SRC-22#p15). Running past the edge avoids a ridge. The overlap and the 0.5 mm are assumed. The app does not know where clamps are, so a path can run through one until they can be described. A face is not proposed from the model: only the member knows whether the top of the blank is rough.
 
-**Verification.** GoogleTest with a flat blank and with a face that is beside a wall. The casting's 2 mm allowance is gone after two passes of 1 mm, and no strip is left.
+**Verification.** GoogleTest with a flat blank, with a face that is beside a wall and with random faces, walls and bits. The casting's 2 mm allowance is gone after two passes of 1 mm, and no strip is left.
```
