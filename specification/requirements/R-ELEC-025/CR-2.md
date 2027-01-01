---
id: R-ELEC-025.CR-2
target: R-ELEC-025
kind: correction
version: pending
date: 2027-01-01
issue: "#122"
summary: Enclosure is built (#122) and takes it
from: d3d19eec5eb8
to: 04834e932136
---

## Clauses

@ C6 edit
~ A-ELEC-1 MUST give the reference board the mode Reference, so that it is left out of exports and the BOM, and describe it in the common form of a board, so that enclosures can use it like any other [-board (#122 builds Enclosure).-]{+board.+}

## Files

```diff
--- a/TC-2.md
+++ b/TC-2.md
@@ -8,2 +8,2 @@
 Given an inch project, when Insert part ▸ Reference board is opened and "100 mm" and "70 mm" are typed, then the board is 100.00 mm long and the field still reads "100 mm" after reopening the dialog.
-And the board has the mode chip Reference, and is missing from the BOM. Picking it in Enclosure is tested with #122.
+And the board has the mode chip Reference, and is missing from the BOM. It can be picked in Enclosure.
```
