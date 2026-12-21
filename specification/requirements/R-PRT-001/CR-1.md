---
id: R-PRT-001.CR-1
target: R-PRT-001
kind: correction
version: 0.20.1
date: 2026-12-20
issue: "#48"
summary: "as built (#48): printer profiles in layers (shipped, space, member), the gap message 'No printer is chosen', the bed check of every body in the status bar of 3D print projects, Orient to come, five clearance rows in the picker"
from: d560cc7d6a2c
to: cb8e2e0dda52
---

## Clauses

@ C7 insert after C6
+ A-PROF-1 MUST read the profiles shipped with the app, then those in `printers` of the space folder, then those in `printers` of the member's profile folder, a profile with the ID of an earlier one taking its place.

## Files

```diff
--- /dev/null
+++ b/TC-4.md
@@ -0,0 +1,11 @@
+---
+id: TC-4
+title: Profiles of the space and of the member
+verifies: [C7]
+---
+
+GoogleTest.
+
+**Given** an empty space folder and an empty member folder,
+**when** the profiles are loaded, then a copy of the MK4 with slip 0.15 is saved in the member folder and they are loaded again,
+**then** both times there are two profiles, and the second time the MK4 is the member's with slip 0.15; a space folder that cannot be reached counts as away.
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** A printer profile is a data file. It holds the printer's name, build volume (X × Y × Z in mm), nozzle diameter, number of filament slots, clearances, and where each number came from. Two ship with the app: **Prusa MK4**, 250 × 210 × 220 mm, one slot; and **Bambu P1S + AMS**, 256 × 256 × 256 mm, four slots. Both have a 0.4 mm nozzle. A file with a missing or impossible value (a size of 0, or a slot count outside 1–16) is skipped with a message that names the file and the field; the other profiles still load. The project remembers which printer was chosen, and choosing one can be undone.
+**Requirement.** A printer profile is a data file. It holds the printer's name, build volume (X × Y × Z in mm), nozzle diameter, number of filament slots, clearances, and where each number came from. Two ship with the app: **Prusa MK4**, 250 × 210 × 220 mm, one slot; and **Bambu P1S + AMS**, 256 × 256 × 256 mm, four slots. Both have a 0.4 mm nozzle. A file with a missing or impossible value (a size of 0, or a slot count outside 1–16) is skipped with a message that names the file and the field; the other profiles still load. The project remembers which printer was chosen, and choosing one can be undone. A space adds printers in the `printers` folder of its shared folder, and a member's own copies are kept in `printers` of their profile folder (on this computer while they have none); a file with the ID of a shipped or shared profile takes its place in the list.
 
```
