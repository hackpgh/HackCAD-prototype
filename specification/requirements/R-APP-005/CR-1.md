---
id: R-APP-005.CR-1
target: R-APP-005
kind: revision
version: 0.4.2
date: 2026-12-14
issue: 5
summary: "as built (#5): access rights and links are kept; failures of the real disk have a test case"
from: 8caf00f2be4b
to: 7850acb4090d
---

## Clauses

@ C6 insert after C5
+ A-FILE-1 MUST keep the access rights of the project file, and write to the file that a link leads to.

## Files

```diff
--- a/TC-2.md
+++ b/TC-2.md
@@ -8,3 +8,3 @@
 
-**Given** parameters with the values 0.1, 1/3, 25.4 × 23/32 and 1e-9, with the process locale set to de_DE.
+**Given** a list of numbers, kept as an unknown field because there are no parameters yet, with the values 0.1, 1/3, 25.4 × 23/32 and 1e-9, and an extrude with the first two as sizes, with the process locale set to de_DE.
 **When** the document is saved and reopened.
--- /dev/null
+++ b/TC-5.md
@@ -0,0 +1,11 @@
+---
+id: TC-5
+title: Files that cannot be written
+verifies: [C5, C6]
+---
+
+GoogleTest, core, with the real disk.
+
+**Given** a project file that is write-protected; a folder that does not exist; on Windows a file that another program holds; on macOS and Linux a file that only its owner may read, and a link to it.
+**When** a changed project is saved to each.
+**Then** the first three fail with "there is no permission", "the file or folder does not exist" and "another program is using the file", and the files are unchanged; saving to the link changes the file it leads to, the link stays a link, and the access rights stay.
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,6 @@
 **Requirement.** The same document always produces byte-identical JSON: fixed key order, one entry per feature, UTF-8, and line feeds. Numbers are written so that they read back as exactly the same value, always with a decimal point, whatever the system language. Fields and archive entries that this version does not know are kept and written back in place. Saving writes a temporary file beside the project and swaps it in only when complete. If saving fails because the disk is full, the file is locked or permission is missing, the existing file stays as it was and the reason is reported.
+
+Known fields come in alphabetical order, and fields that are not known take their place among them. Numbers are read as 64-bit floating point, so an unknown whole number above 2^53 would lose digits.
+
+The operating system may let a file be replaced that is write-protected itself, so HackCAD first asks whether it may write to the file.
 
```
