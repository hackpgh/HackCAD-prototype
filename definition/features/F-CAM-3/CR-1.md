---
id: F-CAM-3.CR-1
target: F-CAM-3
kind: clarification
version: 0.12.4
date: 2026-12-30
issue: "#402"
summary: "#402 audit: preset factors, missing chip loads and the countersink's effect made measurable as built"
from: 5674f61b146d
to: 6369d95a36fa
---

## Clauses

@ AC3 edit
~ With no 82° countersink in the library, the countersink operation warns, offers the 90° V-bit and states that the screw head sits about 0.01 in [-proud;-]{+proud when the screw hole's diameter is given (0.03 in when it is not);+} accepting it clears the warning (SRC-20#p21, step 19) (UC-2).
@ AC6 insert after AC5
+ Normal takes the chip load of the bit's entry for the material, Gentle 0.7 times and Fast 1.25 times that, and the panel says by how much a feed lies above it (UC-1).
@ AC7 insert after AC6
+ Where a bit has no chip load or no depth per pass for the material, none is made up: no feed or depth is shown until the member types it (UC-1).

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -17,3 +17,3 @@
 - The fence scale's engraving recommends the 60° V-bit (SRC-20#p20, step 18) (UC-1).
-- With no 82° countersink in the library, the countersink operation warns, offers the 90° V-bit and states that the screw head sits about 0.01 in proud; accepting it clears the warning (SRC-20#p21, step 19) (UC-2).
+- With no 82° countersink in the library, the countersink operation warns, offers the 90° V-bit and states that the screw head sits about 0.01 in proud when the screw hole's diameter is given; accepting it clears the warning (SRC-20#p21, step 19) (UC-2).
 - Changing the preset changes the feed shown, and no preset ever exceeds the machine's maximum feed or spindle speed (UC-1).
```
