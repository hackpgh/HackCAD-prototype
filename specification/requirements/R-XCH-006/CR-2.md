---
id: R-XCH-006.CR-2
target: R-XCH-006
kind: correction
version: 0.20.8
date: 2026-12-21
issue: "#306"
summary: "as built (#306): a shape kept as text in the project is read by HackCAD's own checked reader, never by the kernel's; a damaged one makes its step say so and the project opens"
from: 830ca5ed2f49
to: a57879029a4c
---

## Clauses

@ C8 insert after C7
+ A-EVAL-1 MUST report the "Import" step as one that cannot be read, open the rest of the project and go on running, when the geometry kept in the project is cut off, altered, too large or made to do harm, also when its checksum fits.

## Files

```diff
--- /dev/null
+++ b/TC-4.md
@@ -0,0 +1,13 @@
+---
+id: TC-4
+title: Damaged geometry in a project
+verifies: [C8]
+---
+
+GoogleTest, core, with the project opened and rebuilt in a process of its own, so that a crash fails only this test.
+
+**Given** a project with a body from a STEP file, whose kept geometry is replaced by a damaged one with a fitting checksum: cut off, empty, with counts of thousands of millions, a face on a surface that is not there, a surface inside itself 400,000 times, an edge that goes round a circle without end, a corner far from its edges.
+**When** each project is opened and rebuilt, and 150 random changes are made to the text of each of five shapes and read.
+**Then** no process crashes or runs on without end, the "Import" step says that it cannot be read, and undamaged shapes come back as they were.
+
+Test: `kept_shape_test` `a_damaged_import_with_a_right_checksum_says_so`, `no_damage_ends_the_program`, `comes_back_as_it_was`.
--- a/prose.md
+++ b/prose.md
@@ -2,3 +2,3 @@
 
-Until assemblies exist (stage S12), the occurrences are separate bodies at their positions, each with its own "Import" step in the part of its product; the geometry of a product is stored once. After that they become instances. AP203 is assumed, because many older files use it.
+Until assemblies exist (stage S12), the occurrences are separate bodies at their positions, each with its own "Import" step in the part of its product; the geometry of a product is stored once. After that they become instances. The kept geometry is not trusted either: it is checked in full before the kernel gets it, because somebody who alters it can make a fitting checksum. AP203 is assumed, because many older files use it.
 
```
