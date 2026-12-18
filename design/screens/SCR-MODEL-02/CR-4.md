---
id: SCR-MODEL-02.CR-4
target: SCR-MODEL-02
kind: revision
version: 0.10.0
date: 2026-12-17
issue: "#38"
summary: "The two picture buttons are named for what they show: Hide/Show tool pictures on the toolbar, Hide/Show step pictures on the history bar; a low window hides the step pictures and their button (developer's decision of 2026-12-17, #38)"
pins: [definition@0.5.0]
from: 92b9fcd6b033
to: 1334a05863e6
---

## Clauses

@ E7 edit
~ [-Show-]{+"Show+} [-pictures-]{+step pictures"+} / [-Hide-]{+"Hide+} [-pictures-]{+step pictures"+} | small{+ flat+} button at the right end of the bar; a setting of the member, on in guided mode until it is [-chosen-]{+chosen; hidden in a window lower than 640 px at 100 %, where the steps show name and value only, without changing the setting+} | expanded cards or compact chips.

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -58,3 +58,3 @@
   Spacer()
-  VStack(spacing: 6) { ToolButton("Hide pictures", checked: true).id("E7"); Callout(7) }
+  VStack(spacing: 6) { ToolButton("Hide step pictures", checked: true).id("E7"); Callout(7) }
 }
```
