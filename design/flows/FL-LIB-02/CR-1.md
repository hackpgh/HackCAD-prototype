---
id: FL-LIB-02.CR-1
target: FL-LIB-02
kind: revision
version: pending
date: 2026-12-25
issue: 341
summary: approval for the space library is off until a space turns it on, in Settings (#341, SRC-45)
pins: [definition@0.11.2]
from: 08a00109bccd
to: b0e4e3fb41f1
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1 +1 @@
-Approval is on by default and is a setting of the space library.
+Approval is off by default and is a setting of the space library, which its admin turns on in Settings (DLG-SHELL-03). Without it a part goes from "Publish" straight to the shelf.
```
