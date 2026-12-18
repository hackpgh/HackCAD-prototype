---
id: R-TYPE-001.CR-2
target: R-TYPE-001
kind: revision
version: 0.13.0
date: 2026-12-18
issue: 243
summary: "SRC-38 (#243): a profile lists only its own toolbar tools, not the common ones (C2)"
from: 7b1d5c6fc49b
to: a10b60179078
---

## Clauses

@ meta.source
- [F-TYPE-1.AC1, F-TYPE-1.AC2, F-TYPE-1.C2, F-TYPE-2.C1, SRC-15#p5, SRC-15#p6, SRC-18#p30]
+ [F-TYPE-1.AC6, F-TYPE-1.AC1, F-TYPE-1.AC2, F-TYPE-1.C2, F-TYPE-2.C1, SRC-15#p5, SRC-15#p6, SRC-18#p30]
@ C2 edit
~ A-PROF-1 MUST give each profile a name, start templates, default units, {+its own +}ordered toolbar [-groups,-]{+tools, which leave out the common tools of R-TYPE-017,+} ordered library shelves, included tool sets, a drawing template and default export formats.

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -16 +16,3 @@
 **Verification.** GoogleTest reads the shipped files.
+
+**Common tools (SRC-38, #243).** A profile lists only its own tools; the tools every craft uses are one shared list (R-TYPE-017), shown before them.
```
