---
id: F-PRT-1.CR-1
target: F-PRT-1
kind: clarification
version: 0.11.1
date: 2026-12-21
issue: "#307"
summary: "as built: printer profiles and bed check (#48), STL export sheet (#51), STEP exchange, mesh references and damaged stored shapes (#53, #306); criteria made measurable (#307)"
from: eaaf8a60759d
to: cb7bd7d541d2
---

## Clauses

@ AC1 edit
~ A member chooses the Prusa MK4 and sees a build volume of 250 × 210 {+× 220 +}mm{+ and a 0.4 mm nozzle+} on the bed (UC-1) (SRC-25#p6, step 5).
@ AC2 edit
~ A member chooses the Bambu P1S + AMS and sees four filament slots {+and a build volume of 256 × 256 × 256 mm +}(UC-1) (SRC-24#p22, step 21).
@ AC3 edit
~ A 126 × 84 mm baseplate is reported as fitting the Prusa MK4; enlarging it beyond 250 mm [-flags-]{+names the body and the excess in mm in the status bar and outlines+} it{+ in red+} without the member [-asking-]{+asking, and a body that fits only when turned says "fits if turned"+} (UC-2) (SRC-25#p6, step 5).
@ AC5 edit
~ Changing a clearance for one printer leaves the other printer's clearances as they [-were-]{+were; the change is kept as the member's own copy and the shipped profile is unchanged+} (UC-1).
@ AC6 insert after AC5
+ A clearance outside 0 to 2 mm is refused with the allowed range named, and a profile with a missing field is skipped with its file and field named while the others still load (UC-1).
@ AC7 insert after AC6
+ A project with no printer shows "Pick a printer to check the bed" in the status bar, and a dimension typed as printer.slip says that no printer is chosen and keeps its last good value (UC-1).

## Files

(none)
