---
id: A-UI-1.CR-6
target: A-UI-1
kind: correction
version: 0.10.21
date: 2026-12-16
issue: "#188"
summary: "as built (#188): choosing where a sketch lies is a layer of its own, SketchPlacement, that the sketch mode asks and that tells it by signals"
from: 3cfc1db5d995
to: 4df1cf217a55
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -10,3 +10,3 @@
 
-Inside the open sketch (P6) the tools come in families, the tools that draw, the edits, Dimension and Project, and each family implements one interface, `SketchTool` (`sketch_tool.h`): whether a tool is one of its own, which is on, switching it on or off, Esc, Enter, the hint, the sketch it works in and whether it takes the selection. The sketch mode keeps them in one ordered list and asks them in turn, so the order decides what Esc and Enter do; a new family adds itself to that list and changes none of the mode's own code.
+Inside the open sketch (P6) the tools come in families, the tools that draw, the edits, Dimension and Project, and each family implements one interface, `SketchTool` (`sketch_tool.h`): whether a tool is one of its own, which is on, switching it on or off, Esc, Enter, the hint, the sketch it works in and whether it takes the selection. The sketch mode keeps them in one ordered list and asks them in turn, so the order decides what Esc and Enter do; a new family adds itself to that list and changes none of the mode's own code. Where a sketch lies is asked by a part of its own, `SketchPlacement` (`sketch_placement.*`), a layer of the view under the open sketch: it lights the face or origin plane under the pointer, takes the click, offers a plane through a face that does not fit, makes the sketch or moves the open one there, and tells the sketch mode, which asks it whether a place is being picked. Its `Target` and `targetAt()`, what a click in the view lands on, are there for the next tools that ask for a face.
 
```
