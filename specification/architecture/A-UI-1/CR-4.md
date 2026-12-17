---
id: A-UI-1.CR-4
target: A-UI-1
kind: correction
version: 0.10.15
date: 2026-12-16
issue: "#178"
summary: "as built (#178): audit of the specification against the code at cdc21fa8; clauses, tests and prose of the card, naming, rebuild, dimension, files and shell as built"
from: 12cfd0ee1470
to: ecbdac3fc743
---

## Clauses

@ P9 insert after P8
+ provides: cards at the model — the conflict card of a rule that cannot hold, the repair card of a step with a lost or likely reference, the strip above the 3D view that says which step could not be built, and the label of the bottom view; each is placed beside what it talks about, leaves the camera free and answers to the keyboard
@ K6 insert after K5
+ A result of work that the shell has started on a thread of its own MUST be shown only when no newer request has been made since and it still belongs to what is on screen; no widget MUST be touched from that thread

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -9 +9,3 @@
 What a feature adds to the window is a mode: one class that answers what the hint bar and the properties panel say while it works, which bar it brings, what Esc does for it and what it adds to the search and the menus, and one line where the window builds its modes. The window and its frame ask whichever modes are registered, and a mode that goes away takes itself off the window, so a new feature changes none of the window's own code.
+
+The cards (P9) are the conflict card (`sketch_clash_card.*`, R-SKT-023 and R-SKT-024), the repair card (`repair_card.*`, `repair_mode.*`, R-HIST-006) and the strip with its Fix button (`rebuild_mode.*`, R-HIST-003); the label of the bottom view and its ghosts of the top come from `bottom_view.*` (R-VIEW-004), whose search runs on a thread of its own and whose result is dropped when the scene has changed since. The model that the shell shows is held by `project.*`, which alone copies what the core's events say; the core's rebuild thread wakes it with `hc_on_rebuild`, and the window reads the events on its own thread.
```
