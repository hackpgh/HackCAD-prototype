---
id: DLG-ASM-01
title: Joint
status: active
version: 0.1.0
rev: 0
maturity: draft
area: ASM
kind: Panel
serves: [F-ASM-2]
satisfies: [F-ASM-2.AC1, F-ASM-2.AC3, F-ASM-2.AC4]
hash: 80b3110af56d
pins: [definition@0.2.0]
---

E1: Type | - | Fixed, Slider, Revolute, Cylindrical, Planar and Ball, each with a small moving picture and one line, such as "Slider: moves along one line, like a drawer"
E2: Moving part | pick | Filled in already when opened from Make it move
E3: Moves on | pick | The part that stays still, with the axis or face that was found
E4: Limits | number fields | Lowest and highest, in length or degrees; =travel is accepted, as are values of the part such as slide.travel; No limit for revolute
E5: Same as first | several selected parts | Copies type and limits to the other selected parts
E6: Contradiction card | solver | "This slider and Fixed: Carriage to Rail contradict each other", with Remove this joint and Change Fixed
S1: state picking: one part picked → "Now click what it moves on"
S2: state preview: both picked → the part sways through a tenth of its range once, or shows an arrow with reduced motion
S3: state contradiction: no solution → E6; the part stays where it was
I1: entry: Joint (M), Make it move, or double-click a joint to edit it
I2: Enter or OK adds the joint; Escape removes the preview
A1: Type is a radio group; the line under each type is read with it
<!-- file: prose.md -->
Says how one part may move against another, in everyday words.
