---
id: TC-2
title: Inch project (S1 step 12)
verifies: [C5, C6]
---

Qt Test.
Given an inch project, when Insert part ▸ Reference board is opened and "100 mm" and "70 mm" are typed, then the board is 100.00 mm long and the field still reads "100 mm" after reopening the dialog.
And the board has the mode chip Reference, and is missing from the BOM. Picking it in Enclosure is tested with #122.
