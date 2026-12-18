---
id: DLG-MODEL-01.CR-7
target: DLG-MODEL-01
kind: correction
version: 0.10.9
date: 2026-12-18
issue: "#232"
summary: "design audit (#232): as built — SCR-MODEL-01 E7 label place and I4 Shift+click; SCR-MODEL-05 not-built parts and failure texts; DLG-SKETCH-04 features and entry; DLG-MODEL-01 repair landed"
pins: [definition@0.5.1]
from: e2e7e559519e
to: 7511f815e318
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -6,2 +6,2 @@
 
-A repair of the card is pending on the branch fix/28-card and is not in the build yet: the card stays clear of the view widget and its buttons, long texts wrap or are shortened with the whole text in the tooltip and for the screen reader, and below the title the card scrolls when nothing else fits. This page describes the card as the main branch has it; the site audit or the next issue completes it when the repair lands.
+As built, the card stays clear of the widget in the view's corner and of its buttons, long texts wrap or are shortened with the whole text in the tooltip and for the screen reader, and below the title the card scrolls when nothing else fits (S7).
```
