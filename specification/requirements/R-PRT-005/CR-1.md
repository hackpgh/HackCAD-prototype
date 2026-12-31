---
id: R-PRT-005.CR-1
target: R-PRT-005
kind: revision
version: pending
date: 2026-12-30
issue: "#418"
summary: "as built (#418): one count for every list: the cut list, lumber order, sheet layout, plan set, print quantities and export by process count each part as often as it is placed in Assembly, and name the drawn parts that are not placed"
from: 748379eeb4b9
to: 02ff21e5ce0d
---

## Clauses

@ C7 insert after C6
+ A-PRT-1 MUST print a body as often as its part is placed, by the count of R-ASM-010, and at least once, until the member chooses a quantity, and A-UI-1 says beside the quantity what Assembly needs.

## Files

```diff
--- /dev/null
+++ b/TC-4.md
@@ -0,0 +1,13 @@
+---
+id: TC-4
+title: The quantity follows the assembly
+verifies: [C4, C7]
+---
+
+**Runner.** GoogleTest (core) and Qt Test (shell)
+
+**Given** a printed foot placed four times, and a printed part that is not placed.
+
+**When** the slots are read, a quantity of 6 is chosen for the foot, and another foot is placed.
+
+**Then** the foot counts four times and the other part once; after the choice the foot counts 6 times, and the panel says how many Assembly needs.
--- a/prose.md
+++ b/prose.md
@@ -1,4 +1,4 @@
-**Requirement.** The Filaments list has one row per slot of the printer. The member sets the material (PLA, PETG, ABS, ASA or TPU) and the colour; a new project starts with white PLA. Each row shows about how many grams the project needs. The estimate assumes walls 1.2 mm thick and 15 % infill: the volume of a 1.2 mm skin (never more than the whole volume), plus 15 % of what is inside, times the material's density and the quantity. A body counts wholly in its own slot, even if a face has another colour. Totals read "about 34 g", or "under 1 g". On a printer with one slot, using several colours shows a note that bodies are grouped by colour on separate plates.
+**Requirement.** The Filaments list has one row per slot of the printer. The member sets the material (PLA, PETG, ABS, ASA or TPU) and the colour; a new project starts with white PLA. Each row shows about how many grams the project needs. The estimate assumes walls 1.2 mm thick and 15 % infill: the volume of a 1.2 mm skin (never more than the whole volume), plus 15 % of what is inside, times the material's density and the quantity. A body counts wholly in its own slot, even if a face has another colour. Until the member chooses a quantity, a body is printed as often as its part is placed in Assembly, and at least once: a foot placed four times is printed four times. A quantity that the member chose stays, and the panel says beside it how many Assembly needs. Totals read "about 34 g", or "under 1 g". On a printer with one slot, using several colours shows a note that bodies are grouped by colour on separate plates.
 
-**Rationale.** The number is for knowing whether a spool will do (SRC-24#p22); the slicer gives the exact one. The wall and infill figures are assumed, as common slicer defaults. Densities are not in the sources: PLA 1.24, PETG 1.27, ABS 1.04, ASA 1.07 and TPU 1.21 g/cm³ are the starting values, to verify against filament makers' data sheets.
+**Rationale.** The Print tab arranges what the member wants to print now, so a chosen number wins; the number to start from is the one that finishes the project, because a newcomer who placed four feet expects four. A printed part that is not placed stays with one, so that a test piece does not vanish from the plates. The number is for knowing whether a spool will do (SRC-24#p22); the slicer gives the exact one. The wall and infill figures are assumed, as common slicer defaults. Densities are not in the sources: PLA 1.24, PETG 1.27, ABS 1.04, ASA 1.07 and TPU 1.21 g/cm³ are the starting values, to verify against filament makers' data sheets.
 
```
