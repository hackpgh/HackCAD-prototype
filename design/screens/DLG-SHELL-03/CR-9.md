---
id: DLG-SHELL-03.CR-9
target: DLG-SHELL-03
kind: revision
version: pending
date: 2026-12-25
issue: 341
summary: approval for the space library is off until a space turns it on, in Settings (#341, SRC-45)
pins: [definition@0.11.2]
from: d2149b35f7eb
to: a1931736b5ac
---

## Clauses

@ meta.serves
- [F-APP-5, F-TYPE-4 (E3), F-VIEW-1 (E2 E7), F-APP-3 (E5)]
+ [F-APP-5, F-TYPE-4 (E3), F-VIEW-1 (E2 E7), F-APP-3 (E5), F-LIB-3 (E8)]
@ meta.source
- [SRC-42, SRC-41, SRC-16#p3, SRC-16#p10, SRC-16#p11, SRC-16#p35, SRC-15#p58, SRC-34]
+ [SRC-45, SRC-42, SRC-41, SRC-16#p3, SRC-16#p10, SRC-16#p11, SRC-16#p35, SRC-15#p58, SRC-34]
@ E8 insert after E7
+ Checkbox "Ask for approval" on page "Files", under "Space folder" | the space library's setting, the same for everyone in the space | not checked at first; below it the line "New parts, templates and samples wait until an admin approves them. This applies to everyone who uses this space folder."; for who may not change it, shown as it is set and disabled, its tip saying "Only an admin of the space library can change this"; disabled without a space folder or while it cannot be reached

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -35,2 +35,8 @@
   .padding(8).background(.surface).border(.separator)
+  VStack(alignment: .leading, spacing: 6) {
+    Text("Page Files, under Space folder").font(.caption).foregroundStyle(.secondary)
+    HStack(spacing: 6) { CheckBox("Ask for approval").id("E8"); Callout(8) }
+    Text("New parts, templates and samples wait until an admin approves them. This applies to everyone who uses this space folder.").font(.caption).foregroundStyle(.secondary)
+  }
+  .padding(8).background(.surface).border(.separator)
 }
```
