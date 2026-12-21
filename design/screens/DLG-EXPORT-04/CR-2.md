---
id: DLG-EXPORT-04.CR-2
target: DLG-EXPORT-04
kind: correction
version: 0.16.5
date: 2026-12-21
issue: "#53"
summary: "as built (#53): STEP in and out with AP242 or AP214, one Import step per occurrence, meshes and STEP parts as references with a lock, a move dialog and hiding, files read in a process of their own, and the viewer modules that the kernel's STEP module loads"
pins: [definition@0.11.0]
from: 7053053800bb
to: 943fa20dce55
---

## Clauses

@ E1 edit
~ File name and kind, such as "bracket.step · 1 part" | the file | with the size it will have, such as "80 × 40 × 12 [-mm"-]{+mm", in the project's units; "2 parts, 5 bodies" when a part comes more than once, "1 mesh" for a mesh+}
@ E2 edit
~ "Bring in as": "Part" or "Reference" | the kind of file | STEP can be either; {+"Part" at first; a tooltip on each says what it is for; +}meshes are always "Reference", with the reason [-beside-]{+below+} [-it-]{+it: "A mesh has no exact faces to change"+}
@ E3 edit
~ "The file's units" choice | the file | only for a mesh with no [-units;-]{+units, STL and OBJ;+} "Millimetres" at [-first;-]{+first, or "Inches";+} E1's size [-updates-]{+and E4 update+}
@ E4 replace
- Preview | the file | beside a 100 mm scale bar
+ Preview | the file | the bodies from the front, right and above, beside a 100 mm scale bar in the same scale; the bar takes at most four fifths of the width, so a small part is drawn small
@ E5 edit
~ "Import" and "Cancel" buttons | — | [-—-]{+at the right; "Import" is the default button, disabled until the file is read+}
@ S1 edit
~ state reading: → a progress bar {+over "Reading the file…", +}with [-"Cancel"-]{+"Cancel", which stops the reading at once+}
@ S2 edit
~ state unreadable: → "Can't read ‹file›: ‹reason›"; nothing is [-added-]{+added, and "Cancel" becomes "Close"+}
@ S3 edit
~ state partly read: some faces could not be read → "2 of 140 faces couldn't be read" with "Import anyway" {+in place of "Import"; a body that is not closed, for that or another reason, is named with "1 body is not closed +}and [-"Cancel"-]{+comes in as a surface"+}
@ S4 edit
~ state suspicious size: smaller than 1 mm or larger than 10 m → amber "That's very small. Are the units right?"{+ or "That's very large. Are the units right?"+}
@ S5 edit
~ state imported: → a Part joins the tree as one "Import" step; a Reference is grey, see-through and has a lock [-icon-]{+icon; an assembly gives one part per product, with one "Import" step for each place it has+}
@ I1 edit
~ entry: File ▸ Import, or dropping a .step, .stp, .stl, .obj or .3mf file on the [-viewport-]{+viewport; several dropped files are asked about one after the other, and a drop never takes the file away+}
@ I2 edit
~ Import can be undone in one [-step-]{+step, however many parts it brought+}

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -11,3 +11,6 @@
     FormRow("Bring in as:") {
-      HStack(spacing: 14) { RadioButton("Part").disabled(); RadioButton("Reference", checked: true); Text("A mesh has no exact faces to change").foregroundStyle(.secondary) }.id("E2")
+      VStack(alignment: .leading, spacing: 4) {
+        HStack(spacing: 14) { RadioButton("Part").disabled(); RadioButton("Reference", checked: true) }
+        Text("A mesh has no exact faces to change").foregroundStyle(.secondary)
+      }.id("E2")
       Callout(2)
```
