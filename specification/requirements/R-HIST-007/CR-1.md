---
id: R-HIST-007.CR-1
target: R-HIST-007
kind: revision
version: 0.10.14
date: 2026-12-16
issue: "#28"
summary: "as built (#28): names, references, their repair and the corpus as they are made; the dialog shows one missing item at a time"
from: 3e10cb111700
to: 17a8de1bff87
---

## Clauses

@ C1 edit
~ A-TEST-1 MUST hold a corpus in which each tutorial model is [-saved-]{+built+} [-after-]{+up to+} every step that the current stage [-supports.-]{+supports, from code that also gives its edits.+}

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -6,3 +6,3 @@
 
-GoogleTest.
+GoogleTest `corpus.catches_a_wrong_answer_that_claims_to_be_right`.
 
--- a/TC-2.md
+++ b/TC-2.md
@@ -6,3 +6,3 @@
 
-GoogleTest.
+GoogleTest `corpus.needs_95_of_100_edits`.
 
--- a/TC-3.md
+++ b/TC-3.md
@@ -6,3 +6,3 @@
 
-GoogleTest corpus run.
+GoogleTest `corpus.the_gridfinity_bin_is_all_right` corpus run.
 
--- a/TC-4.md
+++ b/TC-4.md
@@ -6,3 +6,3 @@
 
-GoogleTest over the corpus index, in CI on three systems.
+GoogleTest `corpus.knows_what_it_does_not_cover` over the corpus index, in CI on three systems.
 
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** The corpus is a set of saved models with edits and expected results. Each tutorial model is saved after every step, as far as the current stage can build it. For each model there is a list of edits, such as "grid = 50", and for each reference the place where its face or edge must be afterwards, written as geometry ("the flat face at Z = 21"), so that the test does not trust the names it checks.
+**Requirement.** The corpus is a set of models with edits and expected results. A model is a short piece of code that makes its steps from a few sizes; the corpus builds it up to each of its steps, as far as the current stage can, and counts each of these as one model. Code is used rather than files because most step types have no command yet. For each model there is a list of edits, such as "grid = 50", and for each reference the place where its face or edge must be afterwards, written as geometry ("the flat face at Z = 21"), so that the test does not trust the names it checks.
 
```
