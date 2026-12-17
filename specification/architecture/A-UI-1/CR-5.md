---
id: A-UI-1.CR-5
target: A-UI-1
kind: correction
version: 0.10.20
date: 2026-12-16
issue: "#181"
summary: "as built (#181): the families of sketch tools implement one interface, SketchTool, and the sketch mode asks them in one ordered list"
from: ecbdac3fc743
to: 3cfc1db5d995
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -10,2 +10,4 @@
 
+Inside the open sketch (P6) the tools come in families, the tools that draw, the edits, Dimension and Project, and each family implements one interface, `SketchTool` (`sketch_tool.h`): whether a tool is one of its own, which is on, switching it on or off, Esc, Enter, the hint, the sketch it works in and whether it takes the selection. The sketch mode keeps them in one ordered list and asks them in turn, so the order decides what Esc and Enter do; a new family adds itself to that list and changes none of the mode's own code.
+
 The cards (P9) are the conflict card (`sketch_clash_card.*`, R-SKT-023 and R-SKT-024), the repair card (`repair_card.*`, `repair_mode.*`, R-HIST-006) and the strip with its Fix button (`rebuild_mode.*`, R-HIST-003); the label of the bottom view and its ghosts of the top come from `bottom_view.*` (R-VIEW-004), whose search runs on a thread of its own and whose result is dropped when the scene has changed since. The model that the shell shows is held by `project.*`, which alone copies what the core's events say; the core's rebuild thread wakes it with `hc_on_rebuild`, and the window reads the events on its own thread.
```
