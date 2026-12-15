---
id: R-PRM-003.CR-1
target: R-PRM-003
kind: revision
version: 0.8.1
date: 2026-12-15
issue: "#159"
summary: "as built (#159): formulas and chains of any length on a small stack, at most 100 nested brackets or signs, long loops named in short"
from: 2adfb58cc104
to: 40a3412ff697
---

## Clauses

@ C8 insert after C7
+ A-PRM-1 MUST evaluate a chain of parameters of any length on a thread with a stack of 512 KB.
@ C9 insert after C8
+ A-PRM-1 MUST name of a loop of more than 20 parameters the first ten and the last one, and say how many it leaves out.

## Files

```diff
--- /dev/null
+++ b/TC-6.md
@@ -0,0 +1,13 @@
+---
+id: TC-6
+title: A chain and a loop of 5000
+verifies: [C1, C8, C9]
+---
+
+Framework: GoogleTest, `params_deep.a_long_chain_is_worked_out` and `params_deep.a_long_loop_is_named_in_short`, on a thread with a stack of 512 KB.
+
+**Given** a project file with the parameters c0 to c4999, each the next one plus 1, and c4999 = 1; and one where c4999 = c0.
+
+**When** each file is opened, and in the first c4999 is worked out again.
+
+**Then** c0 is 5000 in the first and all 5000 follow, c4999 first and c0 last. In the second no parameter has a value, and the reason of c4999 names c0 to c9, "… 4989 more …", c4999 and c0.
--- a/prose.md
+++ b/prose.md
@@ -3,2 +3,4 @@
 A formula that leads back to itself is refused before anything changes, and the loop is named: "a → b → a". If a new value makes a feature impossible, the value stays and the feature shows the problem. Five hundred parameters are evaluated in under 5 ms (assumed numbers).
+
+A chain of parameters that use each other can have any length. Of a loop with more than 20 names the message leaves out those in the middle: "… → c9 → … 4989 more … → c4999 → c0".
 
@@ -13 +15,2 @@
 - TC-5 (GoogleTest): Speed.
+- TC-6 (GoogleTest): A chain and a loop of 5000.
```
