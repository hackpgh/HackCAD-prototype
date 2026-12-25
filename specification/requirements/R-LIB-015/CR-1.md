---
id: R-LIB-015.CR-1
target: R-LIB-015
kind: revision
version: pending
date: 2026-12-25
issue: 347
summary: an unlinked mirrored part keeps its holes and its count (#347, SRC-45)
from: b13475d0907f
to: 0f9594efb1d9
---

## Clauses

@ meta.requires
- [R-LIB-006, R-FEAT-018]
+ [R-LIB-006, R-FEAT-018, R-FEAT-019]
@ meta.source
- [F-LIB-2.AC3, F-LIB-2.AC4, F-LIB-2.C6]
+ [SRC-45, F-LIB-2.AC3, F-LIB-2.AC4, F-LIB-2.C6]
@ C5 insert after C4
+ A-DOC-1 MUST keep the holes that a mirrored part cut into its host, and its count in the parts list, when Keep linked is switched off; they stay where they are when the original changes, and go when the copy is deleted.

## Files

```diff
--- /dev/null
+++ b/TC-3.md
@@ -0,0 +1,13 @@
+---
+id: TC-3
+title: Unlinked mirror
+verifies: [C5]
+---
+
+Framework: GoogleTest.
+
+**Given** a NEMA 17 motor inserted as a footprint in a plate and mirrored, with Keep linked on.
+
+**When** Keep linked is switched off; the original is moved; the project is saved and opened again; the copy is deleted; then all is undone.
+
+**Then** after the switch the plate has both sets of holes and the parts list says 2; moving the original moves only its own holes; the same is true after opening; deleting the copy removes its holes and the list says 1; each undo gives the state before.
--- a/prose.md
+++ b/prose.md
@@ -5 +5,3 @@
 **Verification.** The carriage and the bin.
+
+**An unlinked copy (SRC-45).** Switching Keep linked off makes a mirrored part independent of its original. It is still the same bought part in the same place, so its holes and its line in the parts list stay (C5).
```
