---
id: R-ELEC-039.CR-1
target: R-ELEC-039
kind: revision
version: pending
date: 2027-01-01
issue: 124
summary: "As built (#124): limits and refusals for photo files, a kept photo is stored without place, date, camera and file name, turned boards are turned back, HEIC on a Mac"
from: 5a77af0b90c9
to: 1d930bfe91ec
---

## Clauses

@ meta.design
- [DLG-ELEC-07.E5, DLG-ELEC-07.E6, DLG-ELEC-07.E7, DLG-ELEC-07.E8, DLG-ELEC-07.S2, DLG-ELEC-07.S3, DLG-ELEC-07.I3]
+ [DLG-ELEC-07.E5, DLG-ELEC-07.E6, DLG-ELEC-07.E7, DLG-ELEC-07.E8, DLG-ELEC-07.S2, DLG-ELEC-07.S3, DLG-ELEC-07.I3, DLG-ELEC-07.E9, DLG-ELEC-07.S4, DLG-ELEC-07.A2]
@ C1 edit
~ A-UI-1 MUST open JPEG and PNG photos, and HEIC where the operating system can read it, turned upright by their own orientation [-mark.-]{+mark, and judge a file by its content and not by its name.+}
@ C3 edit
~ A-ELEC-1 MUST turn the traced outline, holes and ports into the measurements of a reference board, with edges within 2° of level or upright made exactly [-so.-]{+so; a board that lies turned on the photo is turned back, and corners that are not square to within 2° are refused with the edge that leans.+}
@ C7 insert after C6
+ A-UI-1 MUST read photos beside the window, so that it never blocks and reading can be cancelled, at a longest edge of at most 2400 pixels, and refuse in plain words a file that is no photo, is damaged or cut off, has more than 100 MB or 64 megapixels, or takes longer than 30 seconds.
@ C8 insert after C7
+ A-UI-1 MUST store a photo that is kept as a new picture, upright and without place, date, device, other texts or colour profile of the original, say so beside the choice, and never store the name or the path of the file.

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -9 +9,2 @@
 Given an outline of 986 × 690 pixels with one edge at 1.2° and a hole at (40, 40) pixels, when the true length is typed as 100 mm, then the board is 100.00 × 69.98 mm with square corners and the hole is at (4.06, 4.06) mm.
+Given the board turned by 20° on the photo, then its sizes are the same; given corners that are not square, then the edge that leans is named.
--- a/TC-2.md
+++ b/TC-2.md
@@ -3,3 +3,3 @@
 title: Trace a photo
-verifies: [C1, C5, C6]
+verifies: [C1, C5, C6, C7, C8]
 ---
@@ -9,2 +9,4 @@
 When the ruler is marked, four corners, four holes and a port traced and the true length typed 5% larger than traced, then the tilt warning is shown and the board has the typed length.
-When the project is saved, then its file does not contain the photo; with Keep the photo ticked it does.
+When the project is saved, then its file does not contain the photo; with Keep the photo in the project ticked it does.
+Given a photo that holds a place, a date, a camera and a colour profile, when it is kept, then none of them, and neither the name nor the path of the file, is in the saved project.
+Given a file that is cut off, is no photo, claims 50000 × 50000 pixels or needs too much memory, then it is refused with a sentence and the window keeps working.
--- a/prose.md
+++ b/prose.md
@@ -4,6 +4,10 @@
 
-The result is a normal reference board whose numbers can still be changed. The photo is not kept in the project unless the member wants it.
+The result is a normal reference board whose numbers can still be changed. The photo is not kept in the project unless the member wants it. A kept photo is a new, smaller picture: the place where it was taken, the date and the camera, which phones write into every photo, are left out, and so are the name and the path of the file. What can be seen on the photo stays on it.
 
-**Rationale.** Not everyone has callipers at hand, and a photo is good enough for a first case when one true length corrects it (UF-07). The 2° and 3% limits are assumed.
+Photos come from phones and from strangers, so a file that is broken, far too large or no photo at all is refused with a sentence, while the window stays usable. HEIC photos of phones are opened on a Mac, which reads them by itself; elsewhere the member saves them as JPEG.
 
-**Verification.** Core tests scale a traced board. A shell test traces a generated test picture.
+**What is not done.** HackCAD does not find outlines or holes by itself. A board has four corners; other shapes are traced as the rectangle around them. A tilted photo is not straightened, only noticed. The heights of ports cannot be seen from above and are typed.
+
+**Rationale.** Not everyone has callipers at hand, and a photo is good enough for a first case when one true length corrects it (UF-07). The 2° and 3% limits are assumed, and so are the limits for files.
+
+**Verification.** Core tests scale a traced board. Shell tests trace pictures that they draw themselves, and open broken, cut off, wrongly named and far too large files. No board was traced from a real photo.
```
