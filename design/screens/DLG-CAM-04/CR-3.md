---
id: DLG-CAM-04.CR-3
target: DLG-CAM-04
kind: correction
version: pending
date: 2026-12-31
issue: 97
summary: "as built (#97): the mockup shows the other unit beside a length and Next off while a travel is missing"
pins: [definition@0.12.4]
from: b880736b14b2
to: fff7f5968868
---

## Clauses

(none)

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -12,2 +12,3 @@
   var next: String = "Next"
+  var isStopped: Bool = false
   @ViewBuilder var content: some View
@@ -18,5 +19,5 @@
       Spacer()
-      HStack(spacing: 8) { PushButton("Close"); Spacer(); PushButton("Back").disabled(!back); PushButton(next, default: true) }
+      HStack(spacing: 8) { PushButton("Close"); Spacer(); PushButton("Back").disabled(!back); PushButton(next, default: true).disabled(isStopped) }
     }
-    .padding(14).frame(width: 420, height: 560).border(.separator)
+    .padding(14).frame(width: 420, height: 590).border(.separator)
   }
@@ -29,3 +30,3 @@
   var body: some View {
-    HStack(spacing: 8) { Text(name).frame(width: 118, alignment: .leading); LineEdit(value).frame(maxWidth: .infinity); Text(other).foregroundStyle(.secondary).frame(width: 84, alignment: .leading) }
+    HStack(spacing: 8) { Text(name).frame(width: 118, alignment: .leading); LineEdit(value).frame(width: 130); if other != "" { Text(other).foregroundStyle(.secondary) } }
   }
@@ -50,3 +51,3 @@
     }
-    Page(step: "step 2 of 6", heading: "Travel, units and feeds") {
+    Page(step: "step 2 of 6", heading: "Travel, units and feeds", isStopped: true) {
       HStack(alignment: .top, spacing: 8) {
```
