---
id: R-SKT-024.CR-4
target: R-SKT-024
kind: clarification
version: 0.10.28
date: 2026-12-17
issue: "#221"
summary: "as built (#221): audit of the clean-ups #179-#189, #177, #191, #217 and the known gaps #218-#220"
from: be88a8c5afd2
to: 47eaaa0b872a
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -9,2 +9,4 @@
 Every way is solved before it is offered, so a way that is chosen cannot fail. Each clash offers at least one way, and at most 12 ways are tried; the others stay behind "Remove another rule instead". Where one way needs several rules to go, the button names every one of them.
+
+**Known gap (#220).** One clash of the test sketches, number 24 of sketch 3, names two rules and offers no way out, against the last sentence of C8; it is listed in `wishes::NO_WAY` in the tests and printed by them.
 
```
