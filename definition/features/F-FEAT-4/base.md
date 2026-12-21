---
id: F-FEAT-4
title: Shell, draft, two-part enclosure
status: active
version: 0.2.0
rev: 0
page: FEAT.FEAT
slot: features
order: 4
requires: [F-FEAT-2, F-FEAT-7, F-HIST-2]
source: [SRC-15#p16, SRC-15#p28, SRC-18#p25, SRC-18#p33, SRC-19#p15, SRC-22#p10, SRC-24#p7, SRC-24#p8, SRC-25#p8]
hash: 280e7ba3c9c7
pins: [definition@0.4.4]
---

G1: A member hollows a solid to an even wall, or gets a complete two-part case, without knowing the right order of tools.
C1: A solid can be hollowed to a wall thickness, inwards or outwards, with the picked faces left open (Must, FT-2).
C2: A shell can have an outer skin and an inner liner with a gap between them, joined by ribs; a cut can go through all layers.
C3: Faces can be tilted by an angle from a pull direction, so a part releases from a mould (Must, FT-2).
C4: One guided action hollows a body, splits it at a height and adds a matching lip, in the right order (Should, UF-59).
AC1: Shelling the 83.5 × 41.5 × 21 mm bin body with wall = 1.2 and an open top gives walls and a floor 1.2 mm thick (UC-1) (SRC-25#p8, step 7).
AC2: Shelling the toaster with wall 2, gap 1.5, liner 1.2 and 4 ribs gives an outer skin and a liner that are connected only by the ribs (UC-1) (SRC-24#p7, step 6).
AC3: Cutting a slot through all layers opens the skin and the liner in line with each other (UC-1) (SRC-24#p8, step 7).
AC4: Adding 2° of draft to the walls of a pattern tilts exactly those walls by 2° from the pull direction (UC-2) (SRC-22#p10, step 8).
AC5: The two-part enclosure with wall 2, split at Z 11 and a lip-and-groove clearance of 0.2 gives a front and a back shell, both hollow, that fit together with a 0.2 mm gap (UC-3) (SRC-19#p15, step 12).
AC6: A wall that is too thick for the part is refused with the thinnest place named and the largest wall that fits (UC-1).
<!-- file: prose.md -->
**Problem.** Splitting a case before hollowing it, or adding the lip before either, gives a part that cannot be closed. A member finds that out late. Two-layer shells, which hide clips and screws, take a dozen manual steps.

**Change.** Shell hollows a body to an even wall and can make a second inner layer, with ribs between the two. Draft tilts walls for moulds and castings. The two-part enclosure is one guided action that shells, splits and adds the lip in the right order, with wall, split height and lip fit in one place.
<!-- file: usecases/UC-1.md -->
---
id: UC-1
title: Hollow a body
---

**Actor:** a member making a bin or a housing.

**Precondition:** a solid body.

**Goal:** an even wall with the right faces open.

**Outcome:** a hollow body with the typed wall, and with two layers if asked for.
<!-- file: usecases/UC-2.md -->
---
id: UC-2
title: Tilt walls for release
---

**Actor:** a member preparing a casting pattern or a mould.

**Precondition:** a body with walls parallel to the pull direction.

**Goal:** give those walls a small slope.

**Outcome:** the picked walls lean by the typed angle and the others are unchanged.
<!-- file: usecases/UC-3.md -->
---
id: UC-3
title: Make a two-part case in one go
---

**Actor:** a novice building an enclosure.

**Precondition:** a solid body in the outer shape of the case.

**Goal:** two hollow halves that lock together.

**Outcome:** two bodies with a matching lip and groove, and the fit taken from the printer.
