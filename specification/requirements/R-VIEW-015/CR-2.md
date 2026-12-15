---
id: R-VIEW-015.CR-2
target: R-VIEW-015
kind: revision
version: 0.10.0
date: 2026-12-15
issue: "#165"
summary: "the projection icon is a floor grid, with plainer tooltips (SRC-36, #165)"
from: 108ec121b360
to: 4480935c43de
---

## Clauses

@ meta.source
- [F-VIEW-1.C2, F-VIEW-1.AC7, F-VIEW-1.AC8, SRC-35]
+ [F-VIEW-1.C2, F-VIEW-1.AC7, F-VIEW-1.AC8, SRC-35, SRC-36]
@ C5 edit
~ A-UI-1 MUST picture on the switch the widget that a click brings, and on the projection button {+a floor grid, with lines that run together in +}the [-projection-]{+distance+} [-that-]{+while the perspective view is on and a flat, even grid while the orthographic view+} is on.

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** Four small pictures stand in one row directly under the view cube or the axis widget: the other widget, a hand, turning arrows, and a box in perspective or with parallel edges. They have no words and no frame until a member points at them, reaches them with Tab or turns one on. A tooltip says what each does and names the key or gesture that does the same. It stands just under the row, so that the other pictures stay in sight, and goes when what it says is no longer true.
+**Requirement.** Four small pictures stand in one row directly under the view cube or the axis widget: the other widget, a hand, turning arrows, and a floor grid whose lines run together or stay parallel (SRC-36). They have no words and no frame until a member points at them, reaches them with Tab or turns one on. A tooltip says what each does and names the key or gesture that does the same. It stands just under the row, so that the other pictures stay in sight, and goes when what it says is no longer true.
 
```
