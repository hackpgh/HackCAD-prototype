---
id: R-PRM-001
title: Names, values and formulas
status: active
version: 0.2.0
rev: 0
page: REQ.PRM
slot: reqs
order: 1
source: [F-PRM-1.C1, F-PRM-1.C2, F-PRM-1.C7, F-PRM-1.AC1, F-PRM-1.AC2]
constrained_by: [A-DOC-1, A-PRM-1]
hash: 85db2fc23994
pins: [specification@0.5.0]
---

C1: A-PRM-1 MUST accept a name that starts with a letter A–Z or a–z and continues with letters, digits and _, up to 64 characters, and refuse any other with the reason.
C2: A-PRM-1 MUST refuse as a name the words yes and no and the units mm, cm, m, in, ft, mil and deg, and a name that differs only in capitals from another one of the same scope.
C3: A-PRM-1 MUST evaluate formulas made of numbers, parameter names, + − * /, a leading minus and parentheses, with * and / before + and −, and equal operators from left to right.
C4: A-PRM-1 MUST hold a parameter's value as a length, an angle, a plain number or yes/no.
C5: A-PRM-1 MUST read `1 3/8` and, as the whole content of a field, `1-3/8` as one and three eighths.
C6: A-PRM-1 MUST keep the text of a formula as it was typed, and calculate with double precision without rounding.
C7: A-PRM-1 MUST report for text that it cannot read the position of the first character at fault, and for a division by zero the message "This divides by zero".
C8: A-PRM-1 MUST keep the former value in force when a new formula is refused.
C9: A-DOC-1 MUST store for each parameter its name, formula, kind, scope, group and order, and record each change as one undo step.
V1: A table of formulas is evaluated and compared with values worked out by hand.
<!-- file: TC-1.md -->
---
id: TC-1
title: Formulas from the tutorials
verifies: [C3, C4, C6]
---

Framework: GoogleTest.

**Given** travel = 500, grid = 42, units_x = 2, unit_h = 7, units_h = 3, r_bend = 3, t = 4, in a millimetre project.

**When** travel + 100, units_x * grid - 0.5, units_h * unit_h - 2, r_bend + t, 2 + 3 * 4, 12 / 3 / 2, -(2 - 5) are evaluated.

**Then** the results are 600, 83.5, 19, 7, 14, 2 and 3, and reading each formula back gives the typed text.
<!-- file: TC-2.md -->
---
id: TC-2
title: Names
verifies: [C1, C2]
---

Framework: GoogleTest.

**Given** a project with the parameter wall.

**When** the names boss_h, r2, 2wide, top-h, mm, yes, Wall and a name of 65 letters are tried.

**Then** the first two are accepted and the other six refused, each with its reason.
<!-- file: TC-3.md -->
---
id: TC-3
title: Fractions
verifies: [C5]
---

Framework: GoogleTest.

**Given** an inch project with a = 3.

**When** the fields 1 3/8, 1-3/8, 3/4, 2 1/2 and a - 3/8 are read.

**Then** the values are 1.375, 1.375, 0.75, 2.5 and 2.625.
<!-- file: TC-4.md -->
---
id: TC-4
title: Mistakes
verifies: [C7, C8]
---

Framework: GoogleTest.

**Given** wall = 2.

**When** wall is set to "2 * * 3", and then to "4 / 0".

**Then** the first is refused at character 5 and the second with "This divides by zero"; wall is 2 throughout.
<!-- file: TC-5.md -->
---
id: TC-5
title: Ten Gridfinity values in two groups
verifies: [C4, C9]
---

Framework: GoogleTest.

**Given** an empty project.

**When** grid = 42 and unit_h = 7 are added in the group System, and units_x = 2, units_y = 1, units_h = 3, wall = 1.2, dividers = 1, magnets = yes, plate_x = 3 and plate_y = 2 in the group Bin; the file is saved and reopened; undo runs once in the first session.

**Then** there are ten parameters in two groups in that order, with magnets as yes/no; after the undo there are nine.
<!-- file: prose.md -->
**Requirement.** A parameter has a name and a value. Names start with a letter and use letters, digits and _, up to 64 characters. They cannot be yes, no or a unit such as mm, and two names in the same scope may not differ only in capitals.

A value is a length, an angle, a plain number (a count, for example) or yes/no. It can be a formula with + − * / and parentheses and the names of other parameters, such as travel + 100 or units_x * grid - 0.5. The usual order applies. 1 3/8 means one and three eighths; so does 1-3/8 when nothing else is in the field. Inside a longer formula the - is a minus.

What was typed is kept as it is. Calculation does not round; only the display does. If a formula cannot be read, the place of the mistake is shown and the former value stays. The length of names, the reserved words and the rule on capitals are assumed.

**Rationale.** These are the formulas the tutorials type. Anything more, such as functions, has no source and can be added later without breaking projects.

**Verification.** A table of formulas is evaluated and compared with values worked out by hand.

- TC-1 (GoogleTest): Formulas from the tutorials.
- TC-2 (GoogleTest): Names.
- TC-3 (GoogleTest): Fractions.
- TC-4 (GoogleTest): Mistakes.
- TC-5 (GoogleTest): Ten Gridfinity values in two groups.
