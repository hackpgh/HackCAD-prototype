---
id: R-CAM-007.CR-2
target: R-CAM-007
kind: correction
version: pending
date: 2026-12-28
issue: "#91"
summary: "as built (#91): the panel says by how many percent Fast, or a typed feed, lies above the published feed and names that feed; nothing is said when the machine holds it at or below"
from: 11ae95f98c0f
to: ff725af5e0ac
---

## Clauses

@ C15 insert after C14
+ A-UI-1 MUST say by how many percent the feed lies above the one that the chip load of the bit gives at the same spindle speed, with that feed, and call it published only when a source is named for the numbers; it says nothing when a limit of the machine holds the feed at or below it.

## Files

```diff
--- /dev/null
+++ b/TC-6.md
@@ -0,0 +1,13 @@
+---
+id: TC-6
+title: Fast says that it is above the published feed
+verifies: [C15]
+---
+
+**Runner.** GoogleTest (core) and Qt Test (shell)
+
+**Given** the bit of TC-1 with 1800 mm/min from its chip load, on machines that allow 5000, 2000, 1800 and 1500 mm/min; and in the panel a bit with a named source for its numbers, and one without.
+
+**When** Fast is chosen on each, and then Gentle and Normal.
+
+**Then** Fast is 25 % above on the first machine, 11 % on the second, and nothing is said on the other two or for Gentle and Normal. The panel says "Fast: 25 % above the published feed" with that feed below the field of the feed; for the bit without a source it names the chip load of the bit instead of a published feed.
--- a/prose.md
+++ b/prose.md
@@ -11,5 +11,6 @@
 - The app window must say beside the numbers where they come from and that nobody has cut with them yet, with the advice to start with Gentle on a piece of scrap.
+- The app window must say by how many percent the feed lies above the one that the chip load of the bit gives at the same spindle speed, with that feed, and call it published only when a source is named for the numbers. When a limit of the machine holds the feed at or below it, it says nothing.
 - The app window must show the spindle speed, feed, plunge and chip load beside the preset, with their units.
 
-**Rationale.** Plain words lead and the numbers stay on screen (UF-32, SRC-16#p32). The speed is limited before the feed so that a slow spindle does not push too much material past each flute. **Assumed:** the factors 0.7, 1.0 and 1.25 and the 30% plunge. The factors of the depth per pass are our own choice too: Fast moves faster, never deeper. The published values are the lowest that the cited makers give, and the limits of the Shapeoko 3 XL come from published pages: neither was tried on the machine.
+**Rationale.** Plain words lead and the numbers stay on screen (UF-32, SRC-16#p32). The speed is limited before the feed so that a slow spindle does not push too much material past each flute. **Assumed:** the factors 0.7, 1.0 and 1.25 and the 30% plunge. The factors of the depth per pass are our own choice too: Fast moves faster, never deeper. The published values are the lowest that the cited makers give, and the limits of the Shapeoko 3 XL come from published pages: neither was tried on the machine. Since the published value is multiplied by 1.25, Fast goes beyond it, and the panel says so. The data of the bits keep only the low end of a published range, so the panel never claims that Fast is still within one.
 
```
