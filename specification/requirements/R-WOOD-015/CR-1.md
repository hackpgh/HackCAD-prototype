---
id: R-WOOD-015.CR-1
target: R-WOOD-015
kind: correction
version: pending
date: 2026-12-27
issue: "#80"
summary: "as built (#80): inlay pocket and insert, also from a drawing file"
from: 89c6ec576912
to: d38dae66b8c0
---

## Clauses

@ meta.design
- [SCR-WOOD-07.E1, SCR-WOOD-07.E2, SCR-WOOD-07.E3, SCR-WOOD-07.E4, SCR-WOOD-07.E5, SCR-WOOD-07.S1, SCR-WOOD-07.S2, SCR-WOOD-07.I1, SCR-WOOD-07.I2, SCR-WOOD-07.A1]
+ [SCR-WOOD-07.E1, SCR-WOOD-07.E2, SCR-WOOD-07.E3, SCR-WOOD-07.E4, SCR-WOOD-07.E5, SCR-WOOD-07.E6, SCR-WOOD-07.E7, SCR-WOOD-07.E8, SCR-WOOD-07.E9, SCR-WOOD-07.I1, SCR-WOOD-07.I2, SCR-WOOD-07.S1, SCR-WOOD-07.S2, SCR-WOOD-07.S3, SCR-WOOD-07.A1]
@ C4 edit
~ A-EVAL-1 MUST choose as smallest bit the largest straight bit from 1/4, 1/8 and 1/16 in diameter that reaches every part of the shape, {+where a tip that loses less than 3/8 in of its length counts as a corner, +}and let the member choose another.
@ C9 insert after C8
+ A-EVAL-1 MUST take the closed shape from a sketch or from an SVG or DXF drawing that is put on a flat face at an exact width (R-FEAT-027).

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -11 +11,3 @@
 **then** the pocket is 1/8 deep; its smallest inside radius is 1/16; every point of the insert's outline is 0.005 ± 0.0005 in inside the pocket's; the insert is 1/8 thick, from maple and marked cnc.
+
+Automated: core tests `Inlay.a_star_gives_a_pocket_and_an_insert` and `InlayShape.a_star_gets_round_corners_and_an_even_gap`.
--- a/TC-2.md
+++ b/TC-2.md
@@ -11 +11,3 @@
 **then** 1/4 in is chosen for the first and 1/16 in for the second, and the forced choice marks the neck.
+
+Automated: core tests `Inlay.the_largest_bit_that_reaches_everything_is_chosen` and `InlayShape.the_largest_bit_that_reaches_everything`; shell test `viewport_inlay_test`, `aBitThatDoesNotReach`.
--- a/TC-3.md
+++ b/TC-3.md
@@ -11 +11,3 @@
 **then** pocket and insert are both updated, with 0.010 in between them on every side.
+
+Automated: core test `Inlay.both_parts_follow_the_shape_and_the_fit`.
--- a/TC-4.md
+++ b/TC-4.md
@@ -11 +11,3 @@
 **then** they read "Tight (glue-in) · 0.002 in", "Standard · 0.005 in" and "Loose · 0.010 in"; a picture of the bit appears; and the open outline shows "The shape is not closed" with OK disabled.
+
+Automated: shell test `viewport_inlay_test`, `fitsBitAndPreview` and `anOpenShapeIsRefused`.
--- /dev/null
+++ b/TC-5.md
@@ -0,0 +1,13 @@
+---
+id: TC-5
+title: A drawing as the shape
+verifies: [C9]
+---
+
+GoogleTest and Qt Test.
+
+**Given** an SVG drawing with one closed square, and one with an open outline,
+**when** each is put on a panel as an inlay, the first 50 mm wide with the Standard fit,
+**then** the first gives an insert 49.746 mm wide in the middle of the panel, and the second is refused with "The shape is not closed."
+
+Automated: core test `Inlay.takes_its_shape_from_a_drawing`; shell test `viewport_inlay_test`, `aDroppedDrawing`.
--- a/TC-M1.md
+++ b/TC-M1.md
@@ -9 +9,3 @@
 Cut a 2 in star in walnut and maple with each fit. Standard must go in by hand with light taps and show no gap wider than 0.010 in. Note the best values for Tight and Loose in the space's presets.
+
+Not done yet (#80).
--- a/prose.md
+++ b/prose.md
@@ -2,3 +2,5 @@
 
-**Rationale.** Standard 0.005 in and R1/16 are from SRC-26#p15. The numbers for Tight and Loose and the list of bits are assumed; try them in scrap with the space's bits and correct the presets.
+**As built (#80).** The insert lies in the project as a part of its own, named after its wood, such as Insert, maple. The insert stands above the pocket only in the preview; its place in the model is in the pocket. The shape may also come from a drawing file. The gap can be a number of one's own instead of a fit. A pointed tip always loses a little to a round bit; less than 3/8 in counts as a rounded corner and is not marked, which is assumed. The insert is not in the cut list yet, because it is not made by Cut from stock. The stock library has no thin maple; a member adds it as a stock first. A drawing cannot be dragged here, only placed by numbers.
+
+**Rationale.** Standard 0.005 in and R1/16 are from SRC-26#p15. Straight cutters of 1/4, 1/8 and 1/16 in are on sale for desktop CNC routers (Carbide 3D #201, #102 and #112, https://shop.carbide3d.com/collections/cutters, checked 2026-12-27). The numbers for Tight and Loose are assumed, no published source was found; try them in scrap with the space's bits and correct the presets.
 
```
