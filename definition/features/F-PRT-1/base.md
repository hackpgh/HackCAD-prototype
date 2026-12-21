---
id: F-PRT-1
title: Printer profiles, clearances, bed check
status: active
version: 0.2.0
rev: 0
page: FEAT.PRT
slot: features
order: 1
source: [SRC-15#p7, SRC-15#p19, SRC-15#p39, SRC-15#p50, SRC-24#p22, SRC-25#p6, SRC-27#p23]
requires: [F-PRM-2]
hash: eaaf8a60759d
---

G1: Members find out that a part is too big for the bed, or too tight to fit, only after printing it; the chosen printer should tell them while they design.
C1: Must: a member chooses a printer whose profile gives the build volume, the number of filament slots and the clearance defaults (P3-3).
C2: Must: the profiles for the printers used at the space ship with the app: Prusa MK4 and Bambu P1S + AMS.
C3: Must: clearance presets Tight, Normal and Loose, for press fits, sliding fits and print-in-place hinges, can be changed per printer (P3-3).
C4: Must: the printer's clearances can be used by name in any number field and cannot be changed from inside a project.
C5: Must: every printed body is checked against the build volume of the chosen printer (P3-3).
AC1: A member chooses the Prusa MK4 and sees a build volume of 250 × 210 mm on the bed (UC-1) (SRC-25#p6, step 5).
AC2: A member chooses the Bambu P1S + AMS and sees four filament slots (UC-1) (SRC-24#p22, step 21).
AC3: A 126 × 84 mm baseplate is reported as fitting the Prusa MK4; enlarging it beyond 250 mm flags it without the member asking (UC-2) (SRC-25#p6, step 5).
AC4: A dimension typed as printer.slip takes the value of the chosen printer, and changes when another printer with another value is chosen (UC-1).
AC5: Changing a clearance for one printer leaves the other printer's clearances as they were (UC-1).
N1: The fits that use these clearances belong to F-FEAT-8; splitting a body that is too big belongs to F-FEAT-7.
<!-- file: prose.md -->
**Problem.** A beginner cannot know that a bed is 250 mm wide or that a hole must be 0.2 mm bigger than the pin. They learn it from a failed print.

**Change.** HackCAD knows the printer. The member picks one, and its build volume, filament slots and clearances are used everywhere: parts that are too big are flagged as they grow, and fits read the printer's own gaps. Version 1 ships the Prusa MK4 and the Bambu P1S with AMS. Clearances come as three plain choices (Tight for press fits, Normal for sliding fits, Loose for hinges printed in place) and can be tuned for each printer.
<!-- file: usecases/UC-1.md -->
---
id: UC-1
title: Choose the printer I will use
---

**Actor:** a member designing a printed part. **Precondition:** a project is open.

**Goal:** design for the printer they will really use.

**Outcome:** the project records the printer; its bed, filament slots and clearances apply to every check and fit in the project.
<!-- file: usecases/UC-2.md -->
---
id: UC-2
title: Find out early that a part is too big
---

**Actor:** a member whose part is growing. **Precondition:** a printer is chosen.

**Goal:** know whether the part can be printed in one piece before finishing it.

**Outcome:** the part is reported as fitting, or as too big with the direction and the excess, at the moment it happens.
