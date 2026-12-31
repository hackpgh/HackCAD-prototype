---
id: R-ELEC-025.CR-1
target: R-ELEC-025
kind: correction
version: pending
date: 2026-12-30
issue: 121
summary: "Reference board as built: rows of holes and ports are kept as lengths, Enclosure comes with its own issue (#121)"
from: 5b3af892a08c
to: d3d19eec5eb8
---

## Clauses

@ C5 edit
~ A-PRM-1 MUST accept sizes in any unit and keep the text that was typed, whatever the project's {+unit; the rows of holes and ports are kept as lengths and shown in the project's +}unit.
@ C6 edit
~ A-ELEC-1 MUST give the reference board the mode Reference, so that it is left out of exports and the BOM, and [-offer-]{+describe+} it [-to-]{+in the common form of a board, so that+} enclosures{+ can use it+} like any other [-board.-]{+board (#122 builds Enclosure).+}

## Files

```diff
--- a/TC-2.md
+++ b/TC-2.md
@@ -8,2 +8,2 @@
 Given an inch project, when Insert part ▸ Reference board is opened and "100 mm" and "70 mm" are typed, then the board is 100.00 mm long and the field still reads "100 mm" after reopening the dialog.
-And the board has the mode chip Reference, is missing from the BOM, and can be picked in Enclosure.
+And the board has the mode chip Reference, and is missing from the BOM. Picking it in Enclosure is tested with #122.
```
