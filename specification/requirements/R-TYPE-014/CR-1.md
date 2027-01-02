---
id: R-TYPE-014.CR-1
target: R-TYPE-014
kind: revision
version: pending
date: 2027-01-01
issue: 140
summary: "As built (#140): after six uses a tool that waits for a pick keeps the short form, and what counts as one use"
from: 203a2f1a3196
to: d2a5037dffcf
---

## Clauses

@ C2 edit
~ A-HELP-1 MUST show a tool's full hint for the first three uses, the short form for the next three, and none after [-six.-]{+six other than the short form while the tool waits for a pick that it cannot go on without.+}

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -6,3 +6,3 @@
 
-GoogleTest.
+Qt Test, shell, with edges selected, so that Fillet waits for nothing.
 
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,4 @@
 **Requirement.** For each member and tool, HackCAD counts successful uses: a commit that is not undone straight away (definition assumed). The hint is complete for the first three uses, short for the next three, and gone after six. The step card of a tool with five or more steps becomes a single progress line after six uses; shorter cards disappear. Error messages, reasons, questions and warnings never fade. Help ▸ "Reset hints" starts the member's counts again.
+
+**As built (#140).** Commands that follow each other while a tool stays on are one use, and taking all of them back as the next action takes the use back; doing them again returns it. Changing an existing step with its tool counts as a use. A tool that never changes the document, such as Measure, has no successful use and keeps its full hint. After six uses a tool that still waits for its first click keeps the short form, as an empty hint row would leave the member with a tool that does nothing. With guided mode off nothing changes: only such a hint shows, in full. The count is kept in the member's profile, never in the project, and is read when the tool starts, so a hint does not change its form while the tool is on.
 
@@ -4,2 +6,2 @@
 
-**Verification.** GoogleTest on the counting, Qt Test on one tool.
+**Verification.** Two Qt Tests on the counting, the hints and the cards.
```
