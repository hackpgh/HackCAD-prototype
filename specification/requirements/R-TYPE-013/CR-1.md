---
id: R-TYPE-013.CR-1
target: R-TYPE-013
kind: revision
version: pending
date: 2027-01-01
issue: 140
summary: "As built (#140): which tools have a list, when a step about a field is done, and the test over the register is a Qt Test"
from: f98293a992b0
to: fd0a08789e34
---

## Clauses

(none)

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -6,3 +6,3 @@
 
-GoogleTest over the register.
+Qt Test over the tool register of the running window, so that a tool added later without an entry fails it. Tools that are done in one click, or only read, are listed there by name with the reason.
 
--- a/prose.md
+++ b/prose.md
@@ -4,4 +4,6 @@
 
+**As built (#140).** A "tool" is an entry of the tool register, which is what the toolbar and the search start. A step about a pick is done while the pick is there. A step about a field is done once the member has set the field and its value can be used; a value that HackCAD filled in and the member left alone keeps the step open, as nobody can tell whether it was looked at. Opening an existing step of the history shows no card. Where the list would take more than a third of the panel, its progress line stands in for it, and a click opens the list. Drawing tools in a sketch, cuts of a milling job, tools on a board page and assembly panels are not in the register and have no list.
+
 **Rationale.** A list of steps shows a newcomer how far they are, which single hints cannot (PT-2).
 
-**Verification.** A check over the tool register and a Qt Test.
+**Verification.** Two Qt Tests, one of them over the tool register.
```
