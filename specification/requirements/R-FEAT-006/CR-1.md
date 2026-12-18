---
id: R-FEAT-006.CR-1
target: R-FEAT-006
kind: revision
version: 0.12.4
date: 2026-12-18
issue: "#30"
summary: "as built (#30): Revolve turns about a line of its sketch or one of the sketch's axes, not an edge; Sweep follows curves of one sketch, not edges, and Follow face starts on a flat face; a loft's matches cannot be moved; the Revolve, Sweep and Loft panels as built (no angle arrow, Follow face or guide curves in the panel, Operation as a list, hints and the loft order line); pictures of the three tools"
from: fcc677d3ef93
to: a90448254cf0
---

## Clauses

@ C1 edit
~ A-EVAL-1 MUST sweep a closed profile along a path of connected lines, [-arcs,-]{+arcs or+} splines [-or-]{+of+} [-edges,-]{+one sketch,+} open or closed.
@ C4 edit
~ A-EVAL-1 MUST, with Follow face, [-project-]{+lay+} the path onto the picked {+flat +}face and the{+ flat or round+} faces that join it smoothly, and keep the profile's centre on the surface and its axis along the surface normal.

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** A closed profile is pushed along a path of connected lines, arcs, splines or edges. It turns with the path or, with Keep upright, keeps its direction. Sharp corners of the path are mitred. With Follow face the path is laid onto a curved face and the faces that join it smoothly, and the profile stays on the surface all the way round, as for the trim on the toaster. A round profile needs only a diameter. If the path bends too tightly for the profile, or leaves the face, the place is shown and nothing is built. New body, Join, Cut and Intersect work as for Extrude.
+**Requirement.** A closed profile is pushed along a path of connected lines, arcs or splines of a sketch; edges of a body cannot be picked as the path yet (as built, #30). It turns with the path or, with Keep upright, keeps its direction. Sharp corners of the path are mitred. With Follow face the path is laid like a sticker onto a flat face and the flat or round faces that join it smoothly, and the profile stays on the surface all the way round, as for the trim on the toaster. A round profile needs only a diameter. If the path bends too tightly for the profile, or leaves the face, the place is shown and nothing is built. New body, Join, Cut and Intersect work as for Extrude. As built (#30) Follow face is in the project file and the core; the Sweep panel does not offer it yet.
 
```
