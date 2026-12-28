---
id: R-SKT-042.CR-1
target: R-SKT-042
kind: correction
version: pending
date: 2026-12-27
issue: "#80"
summary: "as built (#80): text in a sketch as outlines"
from: 65f6079a572c
to: b75efd11b37e
---

## Clauses

@ C1 edit
~ A-KERN-1 MUST turn one line of [-text-]{+up to 200 characters+} in a chosen font and height into closed outlines, with inner outlines, such as that of O, as holes.

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -13 +13,3 @@
 **Then** there are six closed outlines, of which the inner ones of O and P are holes, and the T is 10 high within 0.01.
+
+Automated: core test `Text.stop_has_six_outlines_and_holes_in_o_and_p`.
--- a/TC-2.md
+++ b/TC-2.md
@@ -13 +13,3 @@
 **Then** the anchor is at 20, the letters run upwards, and they are 8 high.
+
+Automated: core test `SketchText.it_is_one_item_that_dimensions_and_parameters_move_turn_and_resize`; shell test `viewport_sketch_text_test`, `itsHeightIsAParameter` and `itIsPickedDraggedAndRemoved`.
--- a/TC-3.md
+++ b/TC-3.md
@@ -13 +13,3 @@
 **Then** the engraving shows four letters, and its volume is the area of HOLD's outlines times 0.25 within 0.1%.
+
+Automated: core test `SketchText.a_feature_made_from_it_follows_new_words`; shell test `viewport_sketch_text_test`, `theOutlinesAreAProfile`.
--- a/TC-4.md
+++ b/TC-4.md
@@ -13 +13,3 @@
 **Then** the outlines are bit-identical, and the words and the font's name are kept.
+
+Automated: core test `SketchText.its_outlines_stay_as_they_are_on_a_computer_without_the_font`; shell test `viewport_sketch_text_test`, `itsFontIsNotHere`.
--- a/TC-5.md
+++ b/TC-5.md
@@ -13 +13,3 @@
 **Then** OK is disabled at first; then the panel reads "ß isn't in this font; shown in the built-in font"; the built-in font is the first in the list.
+
+Automated: shell test `viewport_sketch_text_test`, `theFieldIsEmpty` and `aCharacterTheFontLacks`; `viewport_artwork_test`, `theFontsAndTheirLetters`.
--- a/prose.md
+++ b/prose.md
@@ -5,2 +5,4 @@
 That the height is measured on a capital letter, and the handling of missing fonts, are assumed. Equation curves are not part of this.
+
+**As built (#80).** A text has a dashed construction line under it, from its anchor along the letters. Dimensions, rules and the angle go to that line, and deleting the text or the line deletes both. With Centre the anchor is the middle of the line of words. The font that comes with HackCAD is Inter Bold. The list of rules is hidden while the panel is open. The words are the name of the text in the sketch, such as Text · STOP. Copies that Mirror, Offset, a placed sketch or the library make have the line without the letters. Letters are set one after the other: pairs are not moved closer together, and scripts that join letters are not set correctly.
 
```
