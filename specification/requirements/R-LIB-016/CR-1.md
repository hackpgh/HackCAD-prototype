---
id: R-LIB-016.CR-1
target: R-LIB-016
kind: correction
version: pending
date: 2026-12-28
issue: "#83"
summary: "as built (#83): bases carry holes and screw, insert plates a recess and an opening; the pattern is offered in projects with the Router bases shelf; a measured plate has the same hole places, not the same hole size; TC-4 checks every entry"
from: f09001a9b00b
to: 60b1533a5164
---

## Clauses

@ C1 edit
~ A-LIB-1 MUST ship a Router bases shelf with bases and insert plates by maker and model, each with plate size, [-hole pattern, screw size, -]centre opening and [-source.-]{+a source with the date it was checked, and each base also with its hole pattern and screw size; a model whose holes or screw no source states is left out.+}
@ C2 edit
~ A-UI-1 MUST offer the hole pattern of a listed base in the Hole tool, centred on a picked round edge or [-point.-]{+point, in a project whose shelves include Router bases.+}

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -6,3 +6,3 @@
 
-Qt Test.
+GoogleTest and Qt Test.
 
--- a/TC-2.md
+++ b/TC-2.md
@@ -6,3 +6,3 @@
 
-Qt Test.
+GoogleTest and Qt Test.
 
@@ -12,2 +12,2 @@
 
-**Then** the bolt circle is 5 1/2 in; the part is in My library with "Measured by me" and today's date, and cuts the same holes as the base of TC-1.
+**Then** the bolt circle is 5 1/2 in; the part is in My library with "Measured by me" and today's date, and cuts its holes in the same places as the base of TC-1; only their size differs, 1/4 in as measured against the clearance of a #8 screw.
--- /dev/null
+++ b/TC-4.md
@@ -0,0 +1,13 @@
+---
+id: TC-4
+title: Every entry of the shelf
+verifies: [C1]
+---
+
+GoogleTest.
+
+**Given** the built-in Router bases shelf.
+
+**When** each entry is read and built.
+
+**Then** each has a maker and model in its name, a plate, an opening and a source with the date it was checked; each base has a screw and at least three holes of one size that stay clear of the opening; and the holes of the bases are where the published patterns have them.
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,4 @@
-**Requirement.** The Router bases shelf lists bases and insert plates by maker and model, with their size, holes, screws, opening and source. The pattern can be used directly in the Hole tool, centred on the bit opening. If a model is missing, "Measure from my plate" asks for round or rectangular, the size, the thickness and the holes, and a picture to scale shows which measure comes next. Callipers cannot reach the centres of holes, so the distance from outer edge to outer edge of two opposite holes can be typed, and HackCAD subtracts the hole's diameter. A hole outside the plate turns red. The result is kept in My library as a normal part, marked as measured by the member.
+**Requirement.** The Router bases shelf lists bases and insert plates by maker and model, with their size, holes, screws, opening and source. The pattern can be used directly in the Hole tool: choose it at Pattern, then click the round edge of the bit opening, or a point. The holes then get the size of the base's screw. If a model is missing, "Measure from my plate" asks for round or rectangular, the size, the thickness and the holes, and a picture to scale shows which measure comes next. Callipers cannot reach the centres of holes, so the distance from outer edge to outer edge of two opposite holes can be typed, and HackCAD subtracts the hole's diameter. A hole outside the plate turns red. The result is kept in My library as a normal part, marked as measured by the member; it is offered in the Hole tool like a listed one.
+
+A base is listed as a plate of the usual size, drilled for that router, because the makers publish the holes and not the outline of the base; the entry says where plate and opening come from. A base cuts its screw holes and an opening into a blank top; an insert plate cuts the recess it lies in, as deep as it is thick, and the opening below it is left to the member. Holes that are seen from the other side, as when drilling from below, are mirrored; a pattern cannot be turned.
 
```
