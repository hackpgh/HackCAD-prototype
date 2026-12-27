---
id: F-PRT-1
title: Printer profiles, clearances, bed check
status: active
version: 0.11.1
rev: 1
page: FEAT.PRT
slot: features
order: 1
source: [SRC-15#p7, SRC-15#p19, SRC-15#p39, SRC-15#p50, SRC-24#p22, SRC-25#p6, SRC-27#p23]
requires: [F-PRM-2]
hash: cb7bd7d541d2
refs: [F-FEAT-7, F-FEAT-8, UC-1, UC-2]
pins: [definition@0.12.3]
---

G1: Members find out that a part is too big for the bed, or too tight to fit, only after printing it; the chosen printer should tell them while they design.
C1: Must: a member chooses a printer whose profile gives the build volume, the number of filament slots and the clearance defaults (P3-3).
C2: Must: the profiles for the printers used at the space ship with the app: Prusa MK4 and Bambu P1S + AMS.
C3: Must: clearance presets Tight, Normal and Loose, for press fits, sliding fits and print-in-place hinges, can be changed per printer (P3-3).
C4: Must: the printer's clearances can be used by name in any number field and cannot be changed from inside a project.
C5: Must: every printed body is checked against the build volume of the chosen printer (P3-3).
AC1: A member chooses the Prusa MK4 and sees a build volume of 250 × 210 × 220 mm and a 0.4 mm nozzle on the bed (UC-1) (SRC-25#p6, step 5).
AC2: A member chooses the Bambu P1S + AMS and sees four filament slots and a build volume of 256 × 256 × 256 mm (UC-1) (SRC-24#p22, step 21).
AC3: A 126 × 84 mm baseplate is reported as fitting the Prusa MK4; enlarging it beyond 250 mm names the body and the excess in mm in the status bar and outlines it in red without the member asking, and a body that fits only when turned says "fits if turned" (UC-2) (SRC-25#p6, step 5).
AC4: A dimension typed as printer.slip takes the value of the chosen printer, and changes when another printer with another value is chosen (UC-1).
AC5: Changing a clearance for one printer leaves the other printer's clearances as they were; the change is kept as the member's own copy and the shipped profile is unchanged (UC-1).
AC6: A clearance outside 0 to 2 mm is refused with the allowed range named, and a profile with a missing field is skipped with its file and field named while the others still load (UC-1).
AC7: A project with no printer shows "Pick a printer to check the bed" in the status bar, and a dimension typed as printer.slip says that no printer is chosen and keeps its last good value (UC-1).
N1: The fits that use these clearances belong to F-FEAT-8; splitting a body that is too big belongs to F-FEAT-7.
