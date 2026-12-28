---
id: R-FEAT-028.CR-1
target: R-FEAT-028
kind: correction
version: pending
date: 2026-12-27
issue: "#80"
summary: "as built (#80): raised and engraved text and artwork"
from: 70e8358e8d2b
to: bb53e7017fd5
---

## Clauses

@ meta.design
- [SCR-MODEL-14.E2, SCR-MODEL-14.E4, SCR-MODEL-14.S3, SCR-MODEL-14.I2, SCR-MODEL-14.A1]
+ [SCR-MODEL-14.E2, SCR-MODEL-14.E4, SCR-MODEL-14.E11, SCR-MODEL-14.E12, SCR-MODEL-14.I2, SCR-MODEL-14.S3, SCR-MODEL-14.A1]
@ C8 insert after C7
+ A-EVAL-1 MUST accept a shape that reaches past the edge of the face, and A-UI-1 MUST say "Runs over the edge of the face." then.

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -13 +13,3 @@
 **Then** the bounding box grows by 0.6 mm; O and A have holes; all raised faces have one common role; the label's floor lies 0.254 mm below the face.
+
+Automated: core test `artwork.words_are_raised_with_their_holes_and_share_one_role`; shell test `viewport_artwork_test`, `wordsOnAFace`.
--- a/TC-2.md
+++ b/TC-2.md
@@ -13 +13,3 @@
 **Then** it covers 91.67° (± 0.05°) of the circumference and its outer face has a radius of 26 mm.
+
+Automated: core tests `Relief.a_cylinder_keeps_the_lengths` and `artwork.regions_of_a_sketch_and_words_round_a_rod`.
--- a/TC-3.md
+++ b/TC-3.md
@@ -13 +13,3 @@
 **Then** the solid is unchanged on opening; on editing, the member is told that the font is missing and which one is used instead.
+
+Automated: core tests `artwork.words_in_a_font_that_is_not_here_stay_as_they_are` and `artwork.a_step_is_opened_again_without_its_font_or_file`; shell test `viewport_artwork_test`, `aFontThatIsNotHere`.
--- a/TC-4.md
+++ b/TC-4.md
@@ -3,3 +3,3 @@
 title: Thin strokes and deep text
-verifies: [C6, C7]
+verifies: [C6, C7, C8]
 ---
@@ -12,2 +12,4 @@
 
-**Then** a warning names 0.3 mm; the second is refused with "This goes through the part".
+**Then** a warning names 0.3 mm; the second is refused with "This goes through the part." Moved past the edge, it says "Runs over the edge of the face."
+
+Automated: core test `artwork.thin_lines_and_a_depth_through_the_part`, which also has the edge of the face (C8); shell test `viewport_artwork_test`, `thinLinesAndThrough`.
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,4 @@
 **Requirement.** Text, drawings and sketches can be raised from a face or sunk into it, by an amount measured at right angles to the surface. On cylinders and cones the artwork is wrapped without stretching; on other curved faces it is projected. Letters keep their holes, and overlapping letters become one shape. The text stays editable by double-click. The outlines are stored with it, so a project looks the same on a computer without that font, and the member is told that the font is missing. All faces of one text can be coloured together. Strokes thinner than the nozzle or bit get a warning, for example "Lines thinner than 0.4 mm may not print". A depth that would go through the part is refused unless it is meant to.
+
+**As built (#80).** HackCAD comes with one font, Inter Bold; the fonts of the computer stand after it in the list. Letters are set one after the other: pairs are not moved closer together, and scripts that join or reorder letters are not set correctly. On a cylinder or cone the artwork goes round the surface; an artwork wider than the way round is refused. A warning about thin lines needs a chosen printer, or a width in Thinnest line. While a finished step is changed there is no preview in the view; OK shows the result. Many shapes that touch each other, run over the edge, lie on a curved face or go through the part are slower than shapes that stand alone.
 
```
