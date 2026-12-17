---
id: DLG-MODEL-01.CR-3
target: DLG-MODEL-01
kind: clarification
version: 0.8.11
date: 2026-12-16
issue: "#178"
summary: "design audit: as built (#178): persona, flow, the search wait of the conflict card, the pending repair of the repair card"
pins: [definition@0.4.5]
from: df909cdc584b
to: 85b6d27909f4
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -5 +5,3 @@
 An item is shown alone, not in a list, so that the card stays small and the view shows one old place and its candidates at a time.
+
+A repair of the card is pending on the branch fix/28-card and is not in the build yet: the card stays clear of the view widget and its buttons, long texts wrap or are shortened with the whole text in the tooltip and for the screen reader, and below the title the card scrolls when nothing else fits. This page describes the card as the main branch has it; the site audit or the next issue completes it when the repair lands.
```
