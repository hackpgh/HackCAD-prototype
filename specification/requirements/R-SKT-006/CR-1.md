---
id: R-SKT-006.CR-1
target: R-SKT-006
kind: correction
version: 0.8.11
date: 2026-12-15
issue: "#14"
summary: "as built (#14): what the sketch is attached to, how a lost face returns or never is replaced, faces without a name are refused, and S with nothing selected lets the next click pick"
from: b6ed1cdda225
to: ece6aed716a2
---

## Clauses

@ C6 insert after C5
+ A-DOC-1 MUST attach a sketch with the status `face lost` to its face again, and clear the status, when that same face returns.
@ C7 insert after C6
+ A-DOC-1 MUST NOT attach a sketch to another face in place of one it cannot find.

## Files

```diff
--- /dev/null
+++ b/TC-4.md
@@ -0,0 +1,13 @@
+---
+id: TC-4
+title: The face returns
+verifies: [C6]
+---
+
+Framework: GoogleTest.
+
+**Given** a sketch on the top of a box whose height is the parameter `tall`.
+
+**When** `tall` is set to 0, so that there is no body, and then to 16.
+
+**Then** the sketch is `face lost` at its last height after the first change, and lies at z = 16 without the status after the second.
--- /dev/null
+++ b/TC-5.md
@@ -0,0 +1,13 @@
+---
+id: TC-5
+title: Another face is never taken
+verifies: [C7]
+---
+
+Framework: GoogleTest.
+
+**Given** a plate with a boss, and a sketch on the top of the boss.
+
+**When** the boss is deleted, and the project is saved and opened.
+
+**Then** the sketch is `face lost` at the height of the boss, although the top of the plate faces the same way below it.
--- a/prose.md
+++ b/prose.md
@@ -3,2 +3,3 @@
 If the face no longer exists, the sketch is kept exactly as it was, in its last position, and marked as having lost its face. A banner says so and offers Pick a new face. Choosing one attaches the same drawing there, and one undo takes it back.
+If the same face comes back, by an undo or because a formula gives the body a size again, the sketch lies on it again without being asked. It is never put on another face in its place: only the member chooses a new one.
 
@@ -11 +12,3 @@
 - TC-3 (Qt Test): Attach again.
+- TC-4 (GoogleTest): The face returns.
+- TC-5 (GoogleTest): Another face is never taken.
```
