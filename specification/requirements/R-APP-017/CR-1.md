---
id: R-APP-017.CR-1
target: R-APP-017
kind: correction
version: 0.20.13
date: 2026-12-21
issue: "#64"
summary: "as built (#64): the hint row ends a tool's hint with its key and holds up to three choice buttons; a recommended value has its reason under it; the error coach fills the card DLG-MODEL-01 with the measured cause, Try <largest size that builds>, the count of later steps and a Details toggle; no coach line, learned hints, slow-preview note, pictures or F1 yet; TC-1 is a Qt test of each built tool's first hint"
from: 62f521920339
to: f052726e481e
---

## Clauses

@ C3 edit
~ A-HELP-1 MUST find that value within 1 s, and otherwise offer a different helpful [-action.-]{+action in the cause.+}

## Files

```diff
--- a/TC-3.md
+++ b/TC-3.md
@@ -6,6 +6,6 @@
 
-Qt Test, shell, with a test feature that fails with the text "BRep_API: command not done".
+Qt Test, shell, with an evaluator for the test that makes a 1 mm fillet fail with the text "BRep_API: command not done".
 
-**Given** a history where the test feature fails and two later features depend on it.
+**Given** a plate whose fillet fails that way and two chamfers after it, which do not build.
 **When** the coach opens.
-**Then** it explains the test feature and says "2 more after it"; it offers "Edit" and "Suppress"; and the technical text shows only after "Details" is clicked.
+**Then** it explains the fillet in plain words, without the technical text, and says "2 more after it"; it offers "Edit" and "Suppress"; and the technical text shows only after "Details" is clicked.
```
