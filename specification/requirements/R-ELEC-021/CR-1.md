---
id: R-ELEC-021.CR-1
target: R-ELEC-021
kind: revision
version: pending
date: 2026-12-31
issue: "#117"
summary: "as built (#117): KiCad 9 and 10; what is not taken over is named; when a reload starts and waits; what a copy leaves out; Link a KiCad file works; the link is kept with the board"
from: 64d4825dc136
to: d8ef89c0a911
---

## Clauses

@ meta.design
- [SCR-ELEC-04.E2, SCR-ELEC-04.E3, SCR-ELEC-04.E5, SCR-ELEC-04.S2, SCR-ELEC-04.S3, SCR-ELEC-04.S4, SCR-ELEC-04.A1]
+ [SCR-ELEC-04.E2, SCR-ELEC-04.E3, SCR-ELEC-04.E5, SCR-ELEC-04.S2, SCR-ELEC-04.S3, SCR-ELEC-04.S4, SCR-ELEC-04.S6, SCR-ELEC-04.S7, SCR-ELEC-04.A1]

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,4 @@
 **Requirement.** While the project is open, HackCAD watches the linked file. Within 2 s of a finished save it loads the board again and updates everything that is built on it. The same check is made when the project is opened. If the content is the same, nothing happens.
+
+A reload starts only at these two moments and by the Reload button. The system tells the app that the file changed; there is no regular check, so on a network drive that reports no changes the reload comes when the project is opened again. A changed 3D model file alone starts none. While another tool or a sketch is open, the new board waits until it is closed. A reload is one undo step; undoing it does not load the file again, and steps that could be redone are gone after it. A path that came from another computer is not opened until Reload is clicked.
 
@@ -10,2 +12,2 @@
 
-**Verification.** Core tests compare two versions of a board and check joints and openings. A shell test overwrites the linked file while the app is open.
+**Verification.** Core tests compare two versions of a board and check joints and openings; until openings for ports are built (R-ELEC-027), a cut with the connector's body stands for the opening. A shell test overwrites the linked file while the app is open.
```
