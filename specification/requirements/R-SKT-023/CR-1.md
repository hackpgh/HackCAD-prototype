---
id: R-SKT-023.CR-1
target: R-SKT-023
kind: revision
version: 0.10.8
date: 2026-12-16
issue: "#19"
summary: "as built (#19): the conflict card; several rules go together where no single one settles a clash, the other ways are in a menu of their own button, and the wording of the sentences and notes"
from: 47b723c80854
to: 12c6add6f96d
---

## Clauses

@ C2 edit
~ A-SOLV-1 MUST return a smallest set of existing constraints that clash with the new one, so that removing any one of the set settles the [-clash.-]{+clash; where no single constraint does, it MUST return the fewest that it finds to have to go together.+}

## Files

```diff
--- a/TC-2.md
+++ b/TC-2.md
@@ -12,2 +12,2 @@
 
-**Then** the set holds the two existing rules, and the sentence is "Line 1 is horizontal, but Line 1 is perpendicular to Line 2 and Line 2 is horizontal".
+**Then** the set holds the two existing rules, and the sentence is "Line 1 is horizontal, but Line 1 and Line 2 are perpendicular and Line 2 is horizontal".
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** When a new size or rule cannot hold together with the ones already there, HackCAD finds the smallest group that disagrees and says so in one sentence with both values: "Width is 50, but the two halves are 30 + 30 = 60". For rules without a chain of lengths it reads, for example, "Line 1 is horizontal, but Line 1 is perpendicular to Line 2 and Line 2 is horizontal".
+**Requirement.** When a new size or rule cannot hold together with the ones already there, HackCAD finds the smallest group that disagrees and says so in one sentence with both values: "Width is 50, but the two halves are 30 + 30 = 60". For rules without a chain of lengths it reads, for example, "Line 1 is horizontal, but Line 1 and Line 2 are perpendicular and Line 2 is horizontal".
 
@@ -4,3 +4,3 @@
 
-**Rationale.** SRC-15 states it plainly: "HackCAD never blocks silently" and "Nothing changes until one is chosen". The smallest group matters, because a list of every rule in the sketch explains nothing.
+**Rationale.** SRC-15 states it plainly: "HackCAD never blocks silently" and "Nothing changes until one is chosen". The smallest group matters, because a list of every rule in the sketch explains nothing. Sometimes no single rule makes room, for example when an upright side of a rectangle is to be level; then the sentence names what stands against the new rule, and the card names everything that has to go.
 
```
