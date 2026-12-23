---
id: DLG-LIB-04.CR-2
target: DLG-LIB-04
kind: correction
version: pending
date: 2026-12-23
issue: "#58"
summary: "as built (#58): the local copy keeps the files and pictures are drawn from it; the update is offered in the model tree's menu and is one step of undo; a faulty file is also named on the rail"
pins: [definition@0.11.2]
from: c705a8baf716
to: 4b34761f7a17
---

## Clauses

@ E2 replace
- Preview | the part with its open settings | can be turned and its settings tried.
+ Preview | the part's picture in the chosen size, a size chooser and the settings of that size | each size is built when it is chosen; the settings are shown, not changed.
@ E4 edit
~ [-Approve,-]{+Ask for approval, Reason,+} Return with [-reason-]{+reason, Approve+} | for the admin | the reason is required when [-returning.-]{+returning; Ask for approval switches the space's setting.+}
@ S3 insert after S2
+ a change cannot be written to the space folder: a line at the bottom with the reason.

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -40,7 +40,7 @@
           VStack(alignment: .leading, spacing: 8) {
-            HStack(spacing: 8) { Label("Cells wide:").frame(width: 76); SpinBox(value: 2).frame(width: 80) }
-            HStack(spacing: 8) { Label("Cells deep:").frame(width: 76); SpinBox(value: 1).frame(width: 80) }
-            HStack(spacing: 8) { Label("Height units:").frame(width: 76); SpinBox(value: 3).frame(width: 80) }
-            HStack(spacing: 8) { Label("Dividers:").frame(width: 76); SpinBox(value: 1).frame(width: 80) }
-            HStack(spacing: 8) { Label("Magnets:").frame(width: 76); ComboBox(items: ["Yes", "No"], currentText: "Yes").frame(width: 80) }
+            HStack(spacing: 8) { Label("Size:").frame(width: 76); ComboBox(items: ["2 x 1 x 3", "4 x 2 x 6"], currentText: "2 x 1 x 3").frame(width: 100) }
+            HStack(spacing: 8) { Label("Cells wide:").frame(width: 76); Label("2") }
+            HStack(spacing: 8) { Label("Cells deep:").frame(width: 76); Label("1") }
+            HStack(spacing: 8) { Label("Height units:").frame(width: 76); Label("3") }
+            HStack(spacing: 8) { Label("Magnets:").frame(width: 76); Label("Yes") }
           }
@@ -58,3 +58,3 @@
     Divider()
-    HStack(spacing: 8) { HStack(spacing: 8) { Label("Reason:"); LineEdit("").frame(width: 360); PushButton("Return with reason").disabled(); PushButton("Approve", default: true) }.id("E4"); Callout(4) }
+    HStack(spacing: 8) { HStack(spacing: 8) { CheckBox("Ask for approval", checked: true); Spacer(); Label("Reason:"); LineEdit("").frame(width: 300); PushButton("Return with reason").disabled(); PushButton("Approve", default: true) }.id("E4"); Callout(4) }
   }
```
