---
id: F-PRM-2
title: Parameter scopes and sets
status: active
version: 0.2.0
rev: 0
page: FEAT.PRM
slot: features
order: 2
source: [SRC-15#p17, SRC-15#p39, SRC-18#p5, SRC-18#p6, SRC-27#p3]
requires: [F-PRM-1, F-TYPE-2]
hash: 8eb41faafaf1
pins: [definition@0.3.1]
---

G1: A value lives where it belongs, so the project, a part, the printer and the stock each keep their own numbers.
C1: Must: keep parameters in the scopes project, part, printer, material and template (PM-6).
C2: Must: let a part use a name for its own value without affecting other parts (PM-6).
C3: Must: show printer and material values for use in formulas, changeable only in the profile or stock they come from (PM-6).
C4: Must: set a library part's exposed settings from a project parameter (PM-6).
C5: Must: copy a set of parameters to another project (PM-6).
AC1: boss_h = 8 in one part and boss_h = 12 in another are both in force, each in its own part (UC-1).
AC2: printer.slip can be used in a formula and cannot be changed from the project (UC-1). (SRC-27#p3, step 2)
AC3: Choosing 3/4 in plywood makes stock.thickness 0.71 in, and choosing another stock changes everything that uses it (UC-1).
AC4: A Gridfinity set with grid = 42 and height_unit = 7 copied to a second project gives the same values there, and the projects stay independent (UC-2).
N1: Where a printer's values are edited belongs to F-PRT-1, stock to F-WOOD-1, and a library part's exposed settings to F-LIB-1.
<!-- file: prose.md -->
**Problem.** A clearance belongs to the printer, a thickness to the plywood and a hole spacing to the project. Mixed into one list, they get edited in the wrong place.

**Change.** Each parameter has a home. Project parameters are the default. A part may have its own, so the same name can mean different values in two parts. Printer and material values, such as printer.slip and stock.thickness, can be used in any formula but are changed only where they belong. A library part's settings, such as rail.length, can be driven by a project parameter.

A set of parameters can be copied to another project, for example the sizes of the Gridfinity system.
<!-- file: usecases/UC-1.md -->
---
id: UC-1
title: Use values that belong to the printer, the stock or a part
---

**Actor.** A member designing a part that must fit.

**Precondition.** The project has a printer or a stock chosen.

**Goal.** Let the fit and the thickness come from the real printer and material.

**Outcome.** The formulas use those values, and changing the printer or the stock updates the part.
<!-- file: usecases/UC-2.md -->
---
id: UC-2
title: Bring a system's sizes into a new project
---

**Actor.** A member starting another part of a modular system.

**Precondition.** One project already holds the system's parameters.

**Goal.** Reuse them without typing them again.

**Outcome.** The new project has its own copy of the set, and name clashes were settled by the member.
