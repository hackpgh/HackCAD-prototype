---
id: R-FEAT-019.CR-1
target: R-FEAT-019
kind: correction
version: 0.14.5
date: 2026-12-18
issue: "#43"
summary: "as built (#43): the middle plane is a body's; Mirror's words are its description and card; the notices are quoted; TC-2 of R-FEAT-035 uses blocks; the tests are named"
from: 6d9f52a455be
to: bcfc6edd7dea
---

## Clauses

@ C1 edit
~ A-EVAL-1 MUST mirror picked steps, bodies or a whole part about a [-plane,-]{+plane of the project at an offset,+} a flat face, or the middle plane of a [-part.-]{+body.+}
@ C2 edit
~ A-EVAL-1 MUST compute a [-part's-]{+body's+} middle plane from its current bounding box [-in-]{+across+} the chosen [-direction,-]{+axis,+} and move the copy when the plane moves.
@ C6 edit
~ A-UI-1 MUST [-show-]{+describe+} [-the-]{+Mirror+} [-tooltip-]{+as+} "Makes a matching copy on the other side" [-for-]{+where+} [-Mirror.-]{+tools are searched, and as "Copy to the other side" on the help card of its toolbar button.+}

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -13 +13,3 @@
 **Then** the copy lies at X 600, then at 800, has the same volume as the original (± 1e-6 relative), its holes on the mirrored side, and follows the change of the hole.
+
+Test: `mirror_test` `follows_the_rail_and_the_plate`; about a plane, `of_steps_about_a_plane`; in the window `viewport_pattern_test` `mirrorAcrossAPlane`.
--- a/TC-2.md
+++ b/TC-2.md
@@ -13 +13,3 @@
 **Then** the copy keeps its thickness; after the undo it is linked again.
+
+Test: `mirror_test` `unlinked_keeps_its_shape`: switching Keep linked off is a step of its own in the undo history, so two undos take back the change of thickness and the unlinking.
--- a/TC-3.md
+++ b/TC-3.md
@@ -12,2 +12,4 @@
 
-**Then** the help card contains "Makes a matching copy on the other side".
+**Then** the help card names Mirror and says "Copy to the other side"; the description of Mirror is "Makes a matching copy on the other side".
+
+Test: `picture_toolbar_test` `mirrorSaysWhatItDoes`.
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** Mirror makes a matching copy on the other side of a plane, a flat face or the middle plane of a part, such as a rail. The middle plane is taken from the part's size, so a longer rail moves the copy. The copy is an exact mirror image and nothing more: holes stay holes of the same size. It follows the original until the member switches Keep linked off; it then keeps its present shape and can no longer be linked again (assumed). The tooltip says "Makes a matching copy on the other side".
+**Requirement.** Mirror makes a matching copy on the other side of a plane, a flat face or the middle plane of a body, such as a rail. The middle plane is taken from the body's size, so a longer rail moves the copy. The copy is an exact mirror image and nothing more: holes stay holes of the same size. It follows the original until the member switches Keep linked off; it then keeps its present shape and can no longer be linked again (assumed). Its description says "Makes a matching copy on the other side"; the card of its toolbar button says it in short, "Copy to the other side".
 
```
