---
id: R-PRT-002.CR-1
target: R-PRT-002
kind: correction
version: 0.20.1
date: 2026-12-20
issue: "#48"
summary: "as built (#48): printer profiles in layers (shipped, space, member), the gap message 'No printer is chosen', the bed check of every body in the status bar of 3D print projects, Orient to come, five clearance rows in the picker"
from: 8f1ea600204b
to: e2fb476cf539
---

## Clauses

@ C5 edit
~ A-PRM-1 MUST report "No printer{+ is+} chosen" on an expression that uses a printer.* name while the project has no printer, and keep the last good value.

## Files

```diff
--- a/TC-3.md
+++ b/TC-3.md
@@ -10,2 +10,2 @@
 **when** the project's printer is removed,
-**then** `gap` keeps 0.2 and carries the message "No printer chosen".
+**then** `gap` keeps 0.2 and carries the message "No printer is chosen".
--- a/prose.md
+++ b/prose.md
@@ -10,3 +10,3 @@
 
-`printer.nozzle` is also available. They are read-only inside a project; when the printer or its gaps change, everything that uses them follows. Without a printer, the field says "No printer chosen" and keeps its last value. Gaps are changed in the printer profile, between 0 and 2 mm; changing a shipped or shared profile makes the member's own copy. Each value remembers whether it is the default, was edited, or came from a test fit.
+`printer.nozzle` is also available. They are read-only inside a project; when the printer or its gaps change, everything that uses them follows. Without a printer, the field says "No printer is chosen" and keeps its last value. Gaps are changed in the printer profile, between 0 and 2 mm; changing a shipped or shared profile makes the member's own copy, which then replaces it in the member's list; only the gaps that changed are marked edited, with the date. Each value remembers whether it is the default, was edited, or came from a test fit.
 
```
