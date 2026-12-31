---
id: R-ELEC-036.CR-1
target: R-ELEC-036
kind: correction
version: pending
date: 2026-12-31
issue: 123
summary: "as built (#123): the battery of the library brings its pocket; the distance is measured to the board; a part that cannot be searched for sharp edges is named; sources added"
from: 9f24e27fd57b
to: 83228b386544
---

## Clauses

@ meta.constrained_by
- [A-EVAL-1, A-ELEC-1, A-UI-1]
+ [A-LIB-1, A-ELEC-1, A-UI-1]
@ C1 edit
~ [-A-EVAL-1-]{+A-LIB-1+} MUST [-build a pocket for-]{+provide+} a battery [-reference-]{+whose+} [-on-]{+sizes+} [-a-]{+can+} [-floor-]{+be+} [-with-]{+typed and that builds its own pocket in the part it is placed on:+} ribs 4 mm high and two strap slots, with 1 mm of clearance to the battery on each [-side to start.-]{+side.+}
@ C2 edit
~ A-ELEC-1 MUST report the smallest distance from the [-pocket-]{+battery+} to the board and its parts, as an error below 0 and a warning below 1 mm.
@ C3 edit
~ A-ELEC-1 MUST report as a warning each edge sharper than 90° (inner angle) and each screw or insert whose point lies within 5 mm of the battery, with its [-name.-]{+name, and as a warning each part near the battery that could not be searched for edges.+}
@ V1 edit
~ A new [-4000 mAh pocket-]{+battery+} reads "Battery: 0 of 3 points confirmed" and [-passes-]{+that row is OK+} only after all three are ticked.

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1,6 +1,6 @@
-**Requirement.** A battery dragged in as a reference can have a pocket built around it: ribs 4 mm high and two slots for a strap, with 1 mm of room on every side. The panel shows the distance to the board.
+**Requirement.** The library has a flat battery with the sizes of three packs that are sold, and any other size can be typed. Placed on a part, it brings its pocket along: ribs 4 mm high and two slots for a strap, with 1 mm of room on every side. Design check shows the distance to the board.
 
-Every battery has a checklist with three points to confirm: the cell is protected, a fuse is fitted, and no sharp edges are near the pocket. Design check shows a warning until all three are ticked. Exchanging the battery clears the ticks. Screws and sharp edges within 5 mm of the battery are found and named, to help with the third point, but the member confirms it.
+Every battery has a checklist with three points to confirm: the cell is protected, a fuse is fitted, and no sharp edges are near the pocket. Design check shows a warning until all three are ticked. Exchanging the battery, or giving it another size, clears the ticks. Screws and sharp edges within 5 mm of the battery are found and named, to help with the third point, but the member confirms it. An edge of 90° or blunter is not reported.
 
-**Rationale.** LiPo cells swell with age, and a punctured or shorted cell can catch fire. The model cannot know whether a cell is protected, so it asks (UF-61). The clearance and rib height are the tutorial's; the 5 mm and the warning below 1 mm are assumed.
+**Rationale.** LiPo cells swell with age, and a punctured or shorted cell can catch fire. The model cannot know whether a cell is protected, so it asks (UF-61). The clearance and rib height are the tutorial's; the 5 mm and the warning below 1 mm are assumed. No source was found for how much room a cell needs to swell, so the panel names that as not checked. The sizes of the three packs are those of their sellers (checked 2026-12-31); the size of a 4000 mAh pack could not be confirmed, so it is measured and typed.
 
```
