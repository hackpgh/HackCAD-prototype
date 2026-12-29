---
id: R-CAM-007.CR-1
target: R-CAM-007
kind: correction
version: pending
date: 2026-12-28
issue: "#91"
summary: "as built (#91): the tool library, the choice of a bit and its numbers without toolpaths. The starter set holds bits whose makers publish sizes and speeds, says where each number comes from and never counts as owned; a bit is added, changed and removed in the library of the space or of the member. Typed needs stand in for the shapes until #92; one material per job; Gentle, Normal and Fast from the published chip load within the limits of the machine, never deeper than published; no number where none is published; nobody has cut with them. A missing bit is named with what each other bit changes; tool numbers can be renumbered. Screens SCR-CAM-01, 02, 06 and the settings page as they are"
from: e8765f5ef539
to: 11ae95f98c0f
---

## Clauses

@ C12 insert after C11
+ A-CAM-1 MUST work out the depth per pass from the tool's entry for the material, multiplied by 0.7 for Gentle and by 1.0 for Normal and Fast, so that no preset goes deeper than published, and the number of passes from it.
@ C13 insert after C12
+ A-CAM-1 MUST NOT supply a depth per pass when the tool has none for the material.
@ C14 insert after C13
+ A-UI-1 MUST say beside the numbers where they come from and that nobody has cut with them yet, with the advice to start with Gentle on a piece of scrap.

## Files

```diff
--- /dev/null
+++ b/TC-5.md
@@ -0,0 +1,13 @@
+---
+id: TC-5
+title: The depth per pass stays within the published one
+verifies: [C12, C13, C14]
+---
+
+**Runner.** GoogleTest (core) and Qt Test (shell)
+
+**Given** a bit with a published depth per pass of 3 mm, and one without any.
+
+**When** the numbers of Gentle, Normal and Fast are worked out for a cut 9 mm deep.
+
+**Then** Gentle cuts 2.1 mm at once in 5 passes, Normal and Fast cut 3 mm in 3 passes; the bit without a published depth has none and the panel asks for one; the panel says that nobody has cut with the numbers yet.
--- a/prose.md
+++ b/prose.md
@@ -8,5 +8,8 @@
 - The toolpath engine must refuse an edited feed, plunge or spindle speed that is not a finite number greater than zero or that is above the machine's limit, and must keep the last valid value.
+- The toolpath engine must work out the depth per pass from the tool's entry for the material, multiplied by 0.7 for Gentle and by 1.0 for Normal and Fast, so that no preset goes deeper than published, and the number of passes from it.
+- The toolpath engine must not supply a depth per pass when the tool has none for the material.
+- The app window must say beside the numbers where they come from and that nobody has cut with them yet, with the advice to start with Gentle on a piece of scrap.
 - The app window must show the spindle speed, feed, plunge and chip load beside the preset, with their units.
 
-**Rationale.** Plain words lead and the numbers stay on screen (UF-32, SRC-16#p32). The speed is limited before the feed so that a slow spindle does not push too much material past each flute. **Assumed:** the factors 0.7, 1.0 and 1.25 and the 30% plunge.
+**Rationale.** Plain words lead and the numbers stay on screen (UF-32, SRC-16#p32). The speed is limited before the feed so that a slow spindle does not push too much material past each flute. **Assumed:** the factors 0.7, 1.0 and 1.25 and the 30% plunge. The factors of the depth per pass are our own choice too: Fast moves faster, never deeper. The published values are the lowest that the cited makers give, and the limits of the Shapeoko 3 XL come from published pages: neither was tried on the machine.
 
```
