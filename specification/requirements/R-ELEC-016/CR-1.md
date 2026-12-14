---
id: R-ELEC-016.CR-1
target: R-ELEC-016
kind: revision
version: 0.3.0
date: 2026-12-14
summary: The Genmitsu is out of scope until its controller exists (SRC-32)
from: 33c500ad685b
to: 81b4ab29d2d6
---

## Clauses

@ V1 edit
~ The night light gives one setup with 12 holes of 0.9 mm and 30 of 1.0 mm and, on [-the-]{+a+} [-Genmitsu,-]{+machine that can change tools during a job,+} one G-code file; moving a part afterwards marks the job as out of date.

## Files

```diff
--- a/TC-3.md
+++ b/TC-3.md
@@ -7,3 +7,3 @@
 Qt Test.
-Given the clean night light and the Genmitsu profile with mid-job tool changes, when Mill this board is clicked, then the CAM tab shows one setup with four operations (isolation, 0.9 mm drills, 1.0 mm drills, outline), and posting writes exactly 1 file.
+Given the clean night light and a Ready test profile with mid-job tool changes, when Mill this board is clicked, then the CAM tab shows one setup with four operations (isolation, 0.9 mm drills, 1.0 mm drills, outline), and posting writes exactly 1 file.
 Given the double-sided handheld board, then there are two setups and posting writes 2 files.
--- a/TC-M1.md
+++ b/TC-M1.md
@@ -2,3 +2,3 @@
 id: TC-M1
-title: The night light on the Genmitsu (stage gate)
+title: The night light milled (stage gate)
 verifies: [C1, C5]
@@ -6,3 +6,3 @@
 
-Manual, on the space's Genmitsu, with a member who knows the machine.
+Manual, on a CNC whose profile is Ready and checked (the Shapeoko until the space adds another), with a member who knows the machine.
 Given the hand-routed night light, when its one file is dry-run in air and then milled on 70 × 50 mm single-sided board, then isolation, both drill sizes and the outline are cut in one run with tool changes, every trace is separate (measured with a multimeter), and the board lies on its 1:1 outline within 0.2 mm.
--- a/prose.md
+++ b/prose.md
@@ -3,3 +3,3 @@
 - A single-sided board gives one setup, a double-sided board two, with registration pins for the flip.
-- There is one G-code file per side. On a machine that can change tools mid-job, such as the Genmitsu with its bitsetter, the tool changes are inside that file.
+- There is one G-code file per side. On a machine that can change tools mid-job, the tool changes are inside that file.
 - Design errors stop the job and are listed. Open connections only ask for confirmation.
@@ -10,3 +10,3 @@
 
-**Rationale.** SRC-21#p14 writes one file per tool change. The developer's note SRC-31 replaces this: the Genmitsu's own controller changes tools mid-job and its bitsetter restores Z, so one file per side is enough, as SRC-16#p26 also says. An out-of-date job that could still be posted would mill the wrong board. Toolpaths, simulation and posting belong to the CAM requirements.
+**Rationale.** SRC-21#p14 writes one file per tool change. SRC-16#p26 writes one file per side with pauses for the tool changes, which is enough on a machine that can change tools during a job; the other way stays for machines that cannot. An out-of-date job that could still be posted would mill the wrong board. Toolpaths, simulation and posting belong to the CAM requirements.
 
```
