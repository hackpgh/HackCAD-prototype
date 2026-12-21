---
id: F-FEAT-4
title: Shell, draft, two-part enclosure
status: active
version: pending
rev: 2
page: FEAT.FEAT
slot: features
order: 4
requires: [F-FEAT-2, F-FEAT-7, F-HIST-2]
source: [SRC-15#p16, SRC-15#p28, SRC-18#p25, SRC-18#p33, SRC-19#p15, SRC-22#p10, SRC-24#p7, SRC-24#p8, SRC-25#p8]
hash: df8cc01385c0
pins: [definition@0.4.4]
refs: [UC-1, UC-2, UC-3]
---

G1: A member hollows a solid to an even wall, or gets a complete two-part case, without knowing the right order of tools.
C1: A solid can be hollowed to a wall thickness, inwards or outwards, with the picked faces left open (Must, FT-2).
C2: A shell can have an outer skin and an inner liner with a gap between them, joined by up to 12 ribs; a cut can go through all layers.
C3: Faces can be tilted by an angle from a pull plane or a flat face, turned with an arrow in the view, so a part releases from a mould (Must, FT-2).
C4: One guided action hollows a body, splits it at a height and adds a matching lip, in the right order (Should, UF-59).
AC1: Shelling the 83.5 × 41.5 × 21 mm bin body with wall = 1.2 and an open top gives walls and a floor 1.2 mm thick (UC-1) (SRC-25#p8, step 7).
AC2: Shelling the toaster with wall 2, gap 1.5, liner 1.2 and 4 ribs gives an outer skin and a liner that are connected only by the ribs (UC-1) (SRC-24#p7, step 6).
AC3: Cutting a slot through all layers opens the skin and the liner in line with each other (UC-1) (SRC-24#p8, step 7).
AC4: Adding 2° of draft to the walls of a pattern tilts exactly those walls by 2° from the pull direction (UC-2) (SRC-22#p10, step 8).
AC5: The two-part enclosure with wall 2, split at Z 11 and a lip-and-groove clearance of 0.2 gives a front and a back shell, both hollow, that fit together with a 0.2 mm gap (UC-3) (SRC-19#p15, step 12).
AC6: A wall that is too thick for the part is refused with the thinnest place named and the largest wall that fits (UC-1).
AC7: Shell with two layers, a wall of 2 mm, a gap of 1.5 mm and 12 ribs builds; a 13th rib is not accepted (UC-1).
AC8: In the Shell panel the body is drawn cut through its middle with each layer's size; the 3D view is not changed while the panel is open (UC-1).
AC9: A wall too thick for the part turns the preview red with the thinnest place outlined, and OK stays off until the wall fits (UC-1).
AC10: A face picked for draft that cannot lean (for example one parallel to the pull plane) is named, and no step is added (UC-2).
AC11: Make > Two-part enclosure adds Shell, Split and Lip as one group, and one Undo removes all three; each step can then be edited by itself (UC-3).
AC12: Shell, Draft, Split and Fit are tools of the 3D print toolbar, and are not offered in the other project types (UC-1).
