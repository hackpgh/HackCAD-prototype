---
id: R-XCH-004.CR-1
target: R-XCH-004
kind: correction
version: pending
date: 2026-12-23
issue: "#52"
summary: "as built (#52): 3MF is enabled; One file per body and Units are fixed for 3MF; Open with proposes the printer's slicer and decides the 3MF form; the slicer-missing note names the folder; the 3MF notes (S10); Export 3MF on the Print tab; R-XCH-004 C7 (slots over 16), R-XCH-005 C7 (plates out of date); read back without lib3mf"
from: 019eeaac6a25
to: 46933a2fc95f
---

## Clauses

@ C7 insert after C6
+ A-XCH-1 MUST paint faces in slots 1 to 16 only, the most that the slicers read; a face in a higher slot keeps its body's slot, and the export says so.

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -6,3 +6,3 @@
 
-GoogleTest, core, reading with lib3mf.
+GoogleTest, core, reading the file back with HackCAD's own zip and XML reader.
 
--- a/TC-2.md
+++ b/TC-2.md
@@ -8,3 +8,3 @@
 
-**Given** a silver body in slot 1 with the raised word TOAST, whose faces are in slot 3 (black).
+**Given** a silver body in slot 1 with the raised word TOAST, whose faces are in slot 3 (black); until HackCAD has text, a block raised 0.6 mm stands for the word.
 **When** it is exported for each slicer and read back.
--- /dev/null
+++ b/TC-3.md
@@ -0,0 +1,11 @@
+---
+id: TC-3
+title: Faces over slot 16
+verifies: [C7]
+---
+
+GoogleTest, core.
+
+**Given** a body "Toaster" in slot 2 with a raised block whose faces are in slot 20.
+**When** it is exported for each slicer and read back.
+**Then** no triangle is painted, the body is in slot 2, and the export has one note: "Toaster uses slot 20, but slicers know 16 slots: its faces in slots over 16 keep the body's slot."
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** A 3MF file holds one object per body, in millimetres, with its name, filament slot and colour. A body without a slot uses slot 1. A face with its own colour, such as embossed letters, keeps it without becoming a separate object. The slots are written the way the chosen slicer (Bambu Studio or PrusaSlicer) reads them, because the two differ. Colours are also written in the standard form for other programs. The file records the project name and app version, but no path or member name.
+**Requirement.** A 3MF file holds one object per body, in millimetres, with its name, filament slot and colour. A body without a slot uses slot 1. A face with its own colour, such as embossed letters, keeps it without becoming a separate object. The slicers paint at most 16 slots, so a face in a higher slot keeps its body's slot, and the export says so. The slots are written the way the chosen slicer (Bambu Studio or PrusaSlicer) reads them, because the two differ. Colours are also written in the standard form for other programs. The file records the project name and app version, but no path or member name.
 
@@ -4,2 +4,2 @@
 
-**Verification.** Reading back with lib3mf, and opening in both slicers.
+**Verification.** Reading the file back with HackCAD's own reader of the zip and its XML, as a slicer would, and opening it in both slicers. Outside the tests, `unzip -t` and `xmllint` find the archive and every XML part well formed.
```
