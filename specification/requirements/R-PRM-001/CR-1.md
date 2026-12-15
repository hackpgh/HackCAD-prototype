---
id: R-PRM-001.CR-1
target: R-PRM-001
kind: revision
version: 0.8.1
date: 2026-12-15
issue: "#159"
summary: "as built (#159): formulas and chains of any length on a small stack, at most 100 nested brackets or signs, long loops named in short"
from: 85db2fc23994
to: 4ef07f778a84
---

## Clauses

@ C10 insert after C9
+ A-PRM-1 MUST refuse a formula with more than 100 brackets inside each other, or more than 100 signs in a row, with the reason and the position of the first one too many.
@ C11 insert after C10
+ A-PRM-1 MUST read, evaluate and rewrite a formula of any length on a thread with a stack of 512 KB.

## Files

```diff
--- /dev/null
+++ b/TC-6.md
@@ -0,0 +1,13 @@
+---
+id: TC-6
+title: Very deep and very long formulas
+verifies: [C7, C8, C10, C11]
+---
+
+Framework: GoogleTest, `params_deep.*`, on a thread with a stack of 512 KB.
+
+**Given** a millimetre project with wall = 2.
+
+**When** 20000 opening brackets, 1 in 20000 pairs of brackets, 20000 minus signs before 1, and 100 and 101 pairs of brackets are evaluated; a sum of 20000 ones is evaluated and a name is replaced in one; wall is set to 1 in 20000 pairs of brackets; and a project file is opened whose parameters have such formulas.
+
+**Then** more than 100 brackets or signs are refused at the first one too many, 100 pairs give 1 and the sum 20000; wall stays 2; the file opens with every formula as it was typed, the deep ones without a value and with the reason.
--- a/prose.md
+++ b/prose.md
@@ -6,3 +6,7 @@
 
-**Rationale.** These are the formulas the tutorials type. Anything more, such as functions, has no source and can be added later without breaking projects.
+A formula can be of any length, but at most 100 brackets can stand inside each other and at most 100 signs can follow each other. One that goes further, typed, pasted or read from a file, is a mistake like any other: "This has more than 100 brackets inside each other", with the place. A project file that holds one opens, and the parameter shows the mistake.
+
+**Rationale.** The limit is far above any real formula. Without it, 20000 brackets used up the stack and ended the app with the member's work (#159).
+
+These are the formulas the tutorials type. Anything more, such as functions, has no source and can be added later without breaking projects.
 
@@ -15 +19,2 @@
 - TC-5 (GoogleTest): Ten Gridfinity values in two groups.
+- TC-6 (GoogleTest): Very deep and very long formulas.
```
