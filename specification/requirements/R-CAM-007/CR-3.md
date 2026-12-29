---
id: R-CAM-007.CR-3
target: R-CAM-007
kind: correction
version: pending
date: 2026-12-28
issue: "#91"
summary: "as built (#91): a circuit board is a material of its own without numbers of the starter set, and neither it nor a bought part goes by the stock of the project"
from: ff725af5e0ac
to: 0493bc2f9856
---

## Clauses

@ C16 insert after C15
+ A-CAM-1 MUST take a circuit board as a material of its own, for which no bit of the starter set brings a number, and MUST NOT go by the stock of the project for a circuit board or a bought part.

## Files

```diff
--- /dev/null
+++ b/TC-7.md
@@ -0,0 +1,13 @@
+---
+id: TC-7
+title: A circuit board does not get the numbers of plywood
+verifies: [C7, C16]
+---
+
+**Runner.** GoogleTest (core)
+
+**Given** a project whose stock is plywood, with a circuit board drawn in it, and a job with that board as its part.
+
+**When** the material of the job is read, and the numbers of the starter set for it.
+
+**Then** the material is circuit board, not plywood, and no bit of the starter set has a chip load for it.
--- a/prose.md
+++ b/prose.md
@@ -12,2 +12,3 @@
 - The app window must say by how many percent the feed lies above the one that the chip load of the bit gives at the same spindle speed, with that feed, and call it published only when a source is named for the numbers. When a limit of the machine holds the feed at or below it, it says nothing.
+- The toolpath engine must take a circuit board as a material of its own, for which no bit of the starter set brings a number, and must not go by the stock of the project for a circuit board or a bought part.
 - The app window must show the spindle speed, feed, plunge and chip load beside the preset, with their units.
```
