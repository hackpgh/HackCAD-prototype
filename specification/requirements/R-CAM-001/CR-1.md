---
id: R-CAM-001.CR-1
target: R-CAM-001
kind: correction
version: pending
date: 2026-12-28
issue: "#90"
summary: "as built (#90): jobs with the machine by ID and name, the body that is cut and one zero read in each setup; the setup list in the properties panel with buttons for the job; the sources of the Shapeoko's values, and what is still to be compared with the machine"
from: 25547845e2b3
to: f270541182d6
---

## Clauses

@ C1 edit
~ A-CAM-1 MUST store a job with a name, a machine profile [-reference,-]{+reference (its ID and its name), the body that is cut,+} one stock, one work zero and at least one setup, and a setup with a side, a flip (none, X or Y), registration pins {+with their diameter, +}and an ordered list of operations.
@ C2 edit
~ A-CAM-1 MUST store each operation with its type, its geometry references, its tool, its depth, side, stepover, depth per [-pass-]{+pass, tabs,+} and [-tabs,-]{+the feeds and spindle speed that the user changed,+} and an on/off state.
@ C5 edit
~ A-FILE-1 MUST NOT save toolpaths or simulation results as part of the document's [-intent.-]{+intent, nor whether a machine is ready or a blank fits.+}
@ C9 insert after C8
+ A-CAM-1 MUST refuse to delete the last setup of a job.

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -2,10 +2,11 @@
 
-- The toolpath engine must store a job with a name, a machine profile reference, one stock, one work zero and at least one setup, and a setup with a side, a flip (none, X or Y), registration pins and an ordered list of operations.
-- The toolpath engine must store each operation with its type, its geometry references, its tool, its depth, side, stepover, depth per pass and tabs, and an on/off state.
+- The toolpath engine must store a job with a name, a machine profile reference (its ID and its name), the body that is cut, one stock, one work zero and at least one setup, and a setup with a side, a flip (none, X or Y), registration pins with their diameter, and an ordered list of operations.
+- The toolpath engine must store each operation with its type, its geometry references, its tool, its depth, side, stepover, depth per pass, tabs, and the feeds and spindle speed that the user changed, and an on/off state.
 - The document store must make every change to a job, a setup or an operation an undoable command.
-- The project file must save and reopen a job with every field unchanged, and must not save toolpaths or simulation results as part of the document's intent.
+- The project file must save and reopen a job with every field unchanged, and must not save toolpaths or simulation results as part of the document's intent, nor whether a machine is ready or a blank fits.
 - The toolpath engine must keep a job whose machine profile cannot be found, mark it "machine missing", and refuse to simulate or post it.
 - The app window must show the job's machine, blank size and fit in one line, and must keep tools that need a job unavailable, with the reason on hover and focus, until one exists.
+- The toolpath engine must refuse to delete the last setup of a job.
 
-**Rationale.** Storing intent only, as for the rest of the document (SRC-15#p46), means old toolpaths can never be mistaken for current ones. Replacing a missing machine silently would apply the wrong travel and limits.
+**Rationale.** Storing intent only, as for the rest of the document (SRC-15#p46), means old toolpaths can never be mistaken for current ones. Replacing a missing machine silently would apply the wrong travel and limits. The reference holds the name beside the ID, so that a member can read which machine is meant on a computer that does not have it. Fields and operation types that only a newer HackCAD knows are kept.
 
```
