---
id: F-SKT-8
title: Dimensions and dimension styles
status: active
version: 0.6.0
rev: 3
page: FEAT.SKT
slot: features
order: 8
source: [SRC-38, SRC-15#p15, SRC-15#p16, SRC-15#p25, SRC-15#p40, SRC-15#p41, SRC-18#p9, SRC-18#p10, SRC-18#p11, SRC-18#p12, SRC-18#p13, SRC-18#p16, SRC-18#p17, SRC-20#p7, SRC-23#p8]
requires: [F-SKT-3, F-SKT-5, F-PRM-1]
hash: 2febd312499d
refs: [F-LIB-2, F-MACH-2, F-SKT-5, UC-1, UC-2]
pins: [definition@0.12.1]
---

G1: A member can put the right number on a sketch at the first try, and the sketch reads like a proper drawing.
C1: Must: dimension lengths, horizontal and vertical distances, shortest distances, diameters, radii, angles, the angle to the horizontal, arc lengths, offsets and pattern counts with one tool.
C2: Must: show all four possible angles between two lines before one is placed, and allow a later change to another of them without moving the geometry (SK-10).
C3: Must: measure a distance to a slot to its centre line unless an edge is picked (UF-23).
C4: Must: draw dimensions to drafting conventions (SK-11).
C5: Must: let each person choose between a Guided style, which shows names and groups, and a Standard style of plain drafting text (SK-12); until a person chooses, the style follows guided mode.
C6: Must: use the Standard style in every drawing and export (SK-12).
C7: Must: distinguish a driving dimension, one from a parameter, one from a formula, a reference and a conflict.
C8: Must: never add a second size that the sketch already has, or one that its other sizes and rules already give; the member is offered the size that is there to change, or a size that only measures, before anything is placed (SRC-38).
AC1: Between two lines that meet at 105°, the choices 105°, 255° and 75° on either side are shown, and the one placed is the one that was pointed at (UC-1). (SRC-18#p17, step 2)
AC2: Switching a placed 105° angle to 75° leaves every point where it was (UC-1).
AC3: The distance from the board's left edge to a 3/4 in slot, typed as 2 1/2 in, places the slot's centre line 2 1/2 in from the edge (UC-2). (SRC-20#p7, step 5)
AC4: Dimensioning a 6 in deep, 1 1/2 in high side with a 30° slope shows the rear height as the reference (4.96) (UC-1). (SRC-23#p8, step 7)
AC5: Stacked width dimensions are drawn outside the shape on separate lines, and no label covers the shape or another label (UC-2).
AC6: The same corner reads "r_corner = R12 mm" in the Guided style and "R12" in the Standard style, and two equal 12 mm rounds read "2X R12" in the Standard style (UC-2).
AC7: One person's style choice does not change another person's screen or the project file; a drawing sheet is Standard whatever the style (UC-2).
AC8: A value typed on a size accepts a number, a parameter name, a formula and a unit, such as "=width/2" or "2 1/2 in"; the same field opens on a double-click of the label (UC-1).
AC9: A size that other sizes already give measures only, is shown in brackets and says so; switching it back is one menu choice (UC-1).
AC10: Dimensioning a line that already has a length of 105 adds no size: the 105 is offered for a new value instead, and the conflict card does not open (UC-1). (SRC-38)
AC11: On a rectangle whose width is set on its top edge, dimensioning the bottom edge shows the width in brackets before the click, the click adds it as a size that only measures, and the conflict card does not open (UC-1). (SRC-38)
N1: T-track placed as a library part that cuts its own slot, the other half of UF-23, belongs to F-LIB-2.
N2: Dimensions with tolerances belong to F-MACH-2.
N3: The conflict card (F-SKT-5) stays for the clashes that no pick can foresee: a typed value the shape cannot take, a rule added to sized geometry, a size that only measures made driving, a changed parameter.
