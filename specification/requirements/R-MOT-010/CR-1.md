---
id: R-MOT-010.CR-1
target: R-MOT-010
kind: correction
version: pending
date: 2027-01-01
issue: "#111"
summary: "As built (#111): a study is stored as what was asked and never with its result, the earlier curve is that of the last run that differs, parts that a joint or a gear, rack or screw link connects are not compared, overlaps from before the movement are listed and not followed, and a switch without a stated travel or without a cap over it is not checked"
from: 8b14989c8ff6
to: 95268acdd395
---

## Clauses

@ C7 insert after C6
+ A-MOT-1 MUST say "not checked" of a switch whose travel nobody stated, that is a shape without a button, or that has no cap within 10 mm over its button.

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -7,4 +7,5 @@
 - The motion engine must check each button cap that lies over a switch by moving it by the switch's travel, and report "reaches the switch", "does not reach" with the missing distance, or "binds" with the part that it hits.
+- The motion engine must say "not checked" of a switch whose travel nobody stated, that is a shape without a button, or that has no cap within 10 mm over its button.
 
-**Rationale.** Keyframes are unfamiliar to most members (UF-19). Interference at rest does not show a button that binds when it is pressed (UF-65). Caps move along the switch's own axis; its travel comes from the library part.
+**Rationale.** Keyframes are unfamiliar to most members (UF-19). Interference at rest does not show a button that binds when it is pressed (UF-65). Caps move along the switch's own axis; its travel comes from the library part. The 10 mm are our own.
 
```
