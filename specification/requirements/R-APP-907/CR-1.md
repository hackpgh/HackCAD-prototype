---
id: R-APP-907.CR-1
target: R-APP-907
kind: correction
version: 0.6.1
date: 2026-12-14
issue: "#10"
summary: "as built (#10): the stuck-step test shortens the wait and checks the 30 s default; Create's action is disconnected in a test, not a separate build"
from: 20e8f43f6fe7
to: 9ffa0ec829de
---

## Clauses

@ C3 edit
~ A-TEST-1 MUST fail a step when more than 0.1% of {+pixels, or more than 64 +}pixels{+ of one 32 × 32 square,+} differ by more than 8 of 255 in any channel, or when the sizes differ
@ C9 insert after C8
+ A-TEST-1 MUST report a step as `not comparable`, keep its picture, and not fail the step for that reason, when its baseline was taken with another Qt version, graphics device or font

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -6,4 +6,4 @@
 
-**Given** a 1440 × 900 baseline (1,296,000 pixels) and copies with 1,296 pixels changed by 20, with 1,297 pixels changed by 20, with every pixel changed by 8, and one sized 1440 × 899 (Qt Test of the compare function).
+**Given** a 1440 × 900 baseline (1,296,000 pixels) and copies with 1,296 pixels changed by 20 along the top row, with 1,297 such pixels, with every pixel changed by 8, with 64 and with 65 pixels changed by 30 in one 16 × 16 area, and one sized 1440 × 899 (Qt Test of the compare function).
 **When** each copy is compared with the baseline.
-**Then** the first and third pass, the second fails with `0.1%`, and the fourth fails naming both sizes.
+**Then** the first, third and fifth pass, the second fails with `0.1%`, the sixth fails naming the 32 × 32 square, and the last fails naming both sizes.
--- a/TC-2.md
+++ b/TC-2.md
@@ -6,4 +6,4 @@
 
-**Given** a project with one box in view, filling the centre.
+**Given** a project with one box in view, filling the centre, and an empty project.
 **When** the window is captured.
-**Then** the PNG is 1440 × 900, the pixel at the centre of the viewport has the box's colour and not the empty background, and two captures in a row are identical.
+**Then** the PNG is 1440 × 900, more than a fifth of the viewport's pixels differ from the empty project's picture, and two captures in a row are identical.
--- /dev/null
+++ b/TC-5.md
@@ -0,0 +1,9 @@
+---
+id: TC-5
+title: A picture taken another way is not compared
+verifies: [C9]
+---
+
+**Given** an accepted baseline for `S7.01` whose setup names another graphics device than the run's.
+**When** the step runs.
+**Then** it passes, lists `S7.01 not comparable` with both setups in its report, keeps its picture, and writes no difference picture.
--- a/prose.md
+++ b/prose.md
@@ -1,6 +1,6 @@
-**Requirement.** After each scripted step the harness saves a picture of the window, with the 3D view included. The window is always 1440 × 900 at a scale of 1, in the light theme, with animations and the text cursor off. If the step has an accepted baseline for that operating system, the two are compared: a pixel counts as different when any colour channel differs by more than 8 of 255, and the step fails when more than 0.1% of pixels differ. The run then keeps the new picture, the baseline and a picture of the differences.
+**Requirement.** After each scripted step the harness saves a picture of the window, with the 3D view included. The window is always 1440 × 900 at a scale of 1, in the light theme, with animations off and a text cursor that does not blink. If the step has an accepted baseline for that operating system, the two are compared: a pixel counts as different when any colour channel differs by more than 8 of 255, and the step fails when more than 0.1% of pixels differ, or more than 64 pixels of one 32 × 32 square, so that one moved button is not lost in a large window. The run then keeps the new picture, the baseline and a picture of the differences.
 
-If there is no baseline yet, the step does not fail for that reason; it is listed as "not accepted" and its picture is kept. A person accepts a picture with one command, `python3 tools/baselines.py accept S7.01 --os linux --from <folder>`, which copies it into the repository, where the change is seen in review. Nothing accepts pictures automatically, and the tutorial pictures are never used.
+If there is no baseline yet, the step does not fail for that reason; it is listed as "not accepted" and its picture is kept. Beside each baseline the accept command keeps how it was taken: the Qt version, what drew the 3D view and the font. A step taken another way is listed as "not comparable" and does not fail either, because a new Qt, another graphics driver on GitHub's computers or another default font changes many pixels without anything being wrong. A person accepts a picture with one command, `python3 tools/baselines.py accept S7.01 --os linux --from <folder>`, which copies it into the repository, where the change is seen in review. Nothing accepts pictures automatically, and the tutorial pictures are never used.
 
-**Rationale.** The app's own earlier look is the only fair thing to compare with; the tutorial pictures are drawings (plan section 0). Baselines are kept per system because fonts and graphics drivers differ. Accepting from a downloaded CI folder lets a Mac user accept the Windows picture. A plain Qt window grab misses a 3D view drawn on its own surface, so the view is read back from the renderer and placed in the picture. Size, tolerance, file names and the command are assumed.
+**Rationale.** The app's own earlier look is the only fair thing to compare with; the tutorial pictures are drawings (plan section 0). Baselines are kept per system because fonts and graphics drivers differ. Accepting from a downloaded CI folder lets a Mac user accept the Windows picture. A plain Qt window grab misses a 3D view drawn on its own surface, so the view is read back from the renderer and placed in the picture. Size, tolerance, file names and the command are assumed. The square was added as built (#10): a flat toolbar button moved by 10 pixels changes about 200 pixels, well under 0.1% of the window.
 
```
