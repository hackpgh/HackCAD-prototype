---
id: F-XCH-2.CR-1
target: F-XCH-2
kind: clarification
version: 0.12.1
date: 2026-12-25
issue: "#354"
summary: "C1, AC2, AC5 as built: one file for Bambu Studio, one per plate for PrusaSlicer, face colours in slots 1 to 16; requires the slots and the plates (#354)"
from: 40ddca2b489e
to: 49ac93e3231e
---

## Clauses

@ meta.requires
- [F-XCH-1]
+ [F-XCH-1, F-PRT-2, F-PRT-3]
@ C1 edit
~ [-One-]{+A+} 3MF [-file-]{+export+} carries the bodies, their colours and filament slots, and where each sits on the [-plates-]{+plates: one file with every plate for Bambu Studio, one file per plate for PrusaSlicer+} (EX-3, P3-1). Must.
@ AC2 edit
~ The handheld opens in [-PrusaSlicer or -]Bambu Studio{+ from one file, and in PrusaSlicer from one file per plate,+} with its bodies, plate layout and colours together (SRC-19#p24, step 21) (UC-1).
@ AC5 insert after AC4
+ A face given its own filament in slots 1 to 16 is painted in that colour; a face in a higher slot keeps the slot of its body, and the export says so (UC-1).

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -2,3 +2,3 @@
 
-**Change.** A 3MF file carries everything together: the bodies, the colour and filament slot of each body or face, and the position of each body on its plate. It works with PrusaSlicer and Bambu Studio, the slicers members already use. Exporting can open the file in the chosen slicer straight away. If that slicer is not found, the file is still saved and the member is told where.
+**Change.** A 3MF file carries everything together: the bodies, the colour and filament slot of each body or face, and the position of each body on its plate. Bambu Studio gets one file with every plate, PrusaSlicer one file for each plate. It works with PrusaSlicer and Bambu Studio, the slicers members already use. Exporting can open the file in the chosen slicer straight away. If that slicer is not found, the file is still saved and the member is told where.
 
```
