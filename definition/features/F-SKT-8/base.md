---
id: F-SKT-8
title: Dimensions and dimension styles
status: active
version: 0.2.0
rev: 0
page: FEAT.SKT
slot: features
order: 8
source: [SRC-15#p15, SRC-15#p16, SRC-15#p25, SRC-15#p40, SRC-15#p41, SRC-18#p9, SRC-18#p10, SRC-18#p11, SRC-18#p12, SRC-18#p13, SRC-18#p16, SRC-18#p17, SRC-20#p7, SRC-23#p8]
requires: [F-SKT-3, F-SKT-5, F-PRM-1]
hash: b26ae0b1a6b6
---

G1: A member can put the right number on a sketch at the first try, and the sketch reads like a proper drawing.
C1: Must: dimension lengths, horizontal and vertical distances, shortest distances, diameters, radii, angles, the angle to the horizontal, arc lengths, offsets and pattern counts with one tool.
C2: Must: show all four possible angles between two lines before one is placed, and allow a later change to another of them without moving the geometry (SK-10).
C3: Must: measure a distance to a slot to its centre line unless an edge is picked (UF-23).
C4: Must: draw dimensions to drafting conventions (SK-11).
C5: Must: let each person choose between a Guided style, which shows names and groups, and a Standard style of plain drafting text (SK-12).
C6: Must: use the Standard style in every drawing and export (SK-12).
C7: Must: distinguish a driving dimension, one from a parameter, one from a formula, a reference and a conflict.
AC1: Between two lines that meet at 105°, the choices 105°, 255° and 75° on either side are shown, and the one placed is the one that was pointed at (UC-1). (SRC-18#p17, step 2)
AC2: Switching a placed 105° angle to 75° leaves every point where it was (UC-1).
AC3: The distance from the board's left edge to a 3/4 in slot, typed as 2 1/2 in, places the slot's centre line 2 1/2 in from the edge (UC-2). (SRC-20#p7, step 5)
AC4: Dimensioning a 6 in deep, 1 1/2 in high side with a 30° slope shows the rear height as the reference (4.96) (UC-1). (SRC-23#p8, step 7)
AC5: Stacked width dimensions are drawn outside the shape on separate lines, and no label covers the shape or another label (UC-2).
AC6: The same corner reads "r_corner = R12" in the Guided style and "R12" in the Standard style, and two equal 30 mm rounds read "2X R30" in the Standard style (UC-2).
AC7: One person's style choice does not change another person's screen or the project file (UC-2).
N1: T-track placed as a library part that cuts its own slot, the other half of UF-23, belongs to F-LIB-2.
N2: Dimensions with tolerances belong to F-MACH-2.
<!-- file: prose.md -->
**Problem.** Angles are where members most often get the wrong number, such as 75° instead of 105°. Dimensions scattered over a shape make a sketch hard to read.

**Change.** One tool places every kind of dimension and works out which kind is meant from what is clicked. For an angle it shows all four candidates first, so the right one is chosen before it is placed; it can be switched later without the geometry jumping. A distance to a slot goes to the slot's centre line, because that is the number a maker knows.

Dimensions are drawn as on a technical drawing: outside the shape, stacked so they never overlap, with equal features dimensioned once. Beginners see names with values ("r_corner = R12"). Experienced members can switch to plain drafting text, and drawings always use it.
<!-- file: usecases/UC-1.md -->
---
id: UC-1
title: Set an angle and its lengths
---

**Actor.** A member drawing a bracket or a sloped panel.

**Precondition.** The outline is drawn.

**Goal.** Set the intended angle and sizes, and read what follows from them.

**Outcome.** The chosen angle and lengths drive the shape, and anything measured from them is shown as a reference in brackets.
<!-- file: usecases/UC-2.md -->
---
id: UC-2
title: Read a sketch's sizes at a glance
---

**Actor.** A member reviewing a sketch, or one used to technical drawings.

**Precondition.** The sketch is dimensioned.

**Goal.** Read every size without opening anything else, in the style the member prefers.

**Outcome.** Every size is legible, none is repeated, and the style is the reader's own choice.
