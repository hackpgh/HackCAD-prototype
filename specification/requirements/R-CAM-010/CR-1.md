---
id: R-CAM-010.CR-1
target: R-CAM-010
kind: correction
version: pending
date: 2026-12-30
issue: "#92"
summary: "as built (#92): one operation for each step of the history, an outline that waits for the other side, the published or typed depth of a pass, own offsets in place of Clipper2, fewer tabs where four do not fit, and the controls of the panel and the setup list"
from: 1060c433e331
to: 19a302236c71
---

## Clauses

@ C3 edit
~ A-CAM-1 MUST cut in layers no deeper than the depth per pass, which [-defaults-]{+is+} [-to-]{+the+} [-half-]{+published one+} of the [-tool's-]{+tool+} [-diameter-]{+for the material or the one that the member typed (R-CAM-007),+} and{+ which+} can never exceed the tool's cutting [-length.-]{+length; without either it MUST ask for one and make no path.+}

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -10,3 +10,3 @@
 
-**When** the path is made with the defaults.
+**When** the path is made with the default stepover and a depth per pass of 3.175 mm.
 
--- a/prose.md
+++ b/prose.md
@@ -4,3 +4,3 @@
 - The toolpath engine must clear the pocket's area with a stepover of 40% of the tool's diameter by default, accepting 5% to 90%.
-- The toolpath engine must cut in layers no deeper than the depth per pass, which defaults to half of the tool's diameter and can never exceed the tool's cutting length.
+- The toolpath engine must cut in layers no deeper than the depth per pass, which is the published one of the tool for the material or the one that the member typed (R-CAM-007), and which can never exceed the tool's cutting length; without either it asks for one and makes no path.
 - The toolpath engine must enter each layer by a ramp or a helix of at most 3 degrees, and must only plunge straight down with a tool marked as centre-cutting and only where a ramp does not fit.
@@ -9,3 +9,3 @@
 
-**Rationale.** Clipper2 provides the offsets (SRC-15#p43). A straight plunge with a bit that cannot cut at its centre burns or breaks it. **Assumed:** 40%, half a diameter, 3 degrees, and the 0.02 mm tolerance.
+**Rationale.** The offsets are worked out in the program itself, from the lines and arcs of the pocket's edge: every way round is measured from the edge and not from the way before it, so that small errors do not add up, and arcs stay arcs. Clipper2, which was planned for this (SRC-15#p43), works on polygons, so that arcs would have become short straight pieces, and would have been one more library to carry. A depth per pass of half a diameter was assumed first; it would have stood beside the published numbers of R-CAM-007 as a second answer. A straight plunge with a bit that cannot cut at its centre burns or breaks it. **Assumed:** 40%, 3 degrees, and the 0.02 mm tolerance.
 
```
