---
id: R-ASM-010.CR-3
target: R-ASM-010
kind: revision
version: pending
date: 2026-12-30
issue: "#120"
summary: "as built (#120): the wires of the wiring list are listed by colour, each counted once however often its parts are placed"
from: d2ec2317266a
to: 1462d2d9cf5e
---

## Clauses

@ C11 insert after C10
+ A-ASM-1 MUST count each wire of R-ELEC-031 once, however often its parts or their sub-assembly are placed, as the circuit has each part once, and name the parts that are placed more than once and have wires.

## Files

```diff
--- /dev/null
+++ b/TC-6.md
@@ -0,0 +1,13 @@
+---
+id: TC-6
+title: The wires
+verifies: [C11]
+---
+
+**Runner.** GoogleTest (core)
+
+**Given** a lamp and a base with an LED each, one wire between them, and the lamp also in a sub-assembly that is placed.
+
+**When** the list is made.
+
+**Then** the wire is counted once with its length and 10 % spare, the lamp is counted twice, and the list names the lamp as a part with wires that is placed more than once.
```
