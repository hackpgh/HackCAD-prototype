---
id: SCR-SHELL-05.CR-5
target: SCR-SHELL-05
kind: revision
version: 0.10.0
date: 2026-12-17
issue: "#38"
summary: "The two picture buttons are named for what they show: Hide/Show tool pictures on the toolbar, Hide/Show step pictures on the history bar; a low window hides the step pictures and their button (developer's decision of 2026-12-17, #38)"
pins: [definition@0.5.0]
from: 668e7dba14f7
to: 5d1d49de2626
---

## Clauses

@ E5 edit
~ "Show{+ tool+} pictures" / "Hide{+ tool+} pictures" toggle | the member's setting | a small flat button at the right end of the Model toolbar; hidden in a window lower than 640 px at 100 %, where the toolbar shows compact buttons without changing the setting

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -6,3 +6,3 @@
 VStack(alignment: .leading, spacing: 8) {
-  Text("Hide pictures: pausing on a tool shows its picture").bold()
+  Text("Tool pictures hidden: pausing on a tool shows its picture").bold()
   ToolBar {
@@ -19,3 +19,3 @@
     Spacer()
-    PushButton("Show pictures").id("E5"); Callout(5)
+    PushButton("Show tool pictures").id("E5"); Callout(5)
   }
@@ -34,3 +34,3 @@
   Separator()
-  Text("Show pictures: every tool shows what it does").bold()
+  Text("Tool pictures shown: every tool shows what it does").bold()
   ToolBar {
@@ -50,3 +50,3 @@
     Spacer()
-    PushButton("Hide pictures")
+    PushButton("Hide tool pictures")
   }
--- a/prose.md
+++ b/prose.md
@@ -2,3 +2,3 @@
 
-The same picture is used here, in command search, on hover cards and in right-click menus. The History timeline follows the same Show pictures setting.
+The same picture is used here, in command search, on hover cards and in right-click menus. The History timeline follows the same setting, which its own button names "Show step pictures" / "Hide step pictures".
 
```
