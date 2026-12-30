---
id: DLG-ASM-01
title: Joint
status: active
version: 0.17.4
rev: 3
maturity: draft
area: ASM
kind: Panel
serves: [F-ASM-2]
satisfies: [F-ASM-2.AC1, F-ASM-2.AC3, F-ASM-2.AC4]
hash: 6ce1b2939f06
pins: [definition@0.12.4]
---

E1: Type | - | Fixed, Slider, Revolute, Cylindrical, Planar and Ball, each with a small picture and one line, such as "Slider" with "moves along one line, like a drawer"
E2: Moving part | button | What was picked, such as "Carriage · straight edge", or "Click it in the view"; a click on it picks anew; filled in already when opened from Make it move
E3: Moves on | button | The part that stays still, with the edge or face that was found, or "Nothing yet"
E4: Limits | number fields | Lowest and highest, in length or degrees; =travel is accepted, as are values of the part such as slide.travel; empty says "No limit"; a type with several free movements has the two fields for each: Travel, Along, Across, Tilt sideways, Tilt forward, Turn
E5: Same as first | several selected parts | Copies type and limits to the other selected parts, which "Also chosen" names
E6: Contradiction card | solver | "This slider and Fixed: Carriage on Rail contradict each other, so nothing was moved.", with Remove this joint and Change Fixed
E7: How they meet | check boxes | "Bring them together" moves the part so that both picks lie together, on by itself when both are edges, both flat faces or both corners; "Other way round" turns the part to the opposite side
S1: state picking: one part picked → "Now click what it moves on"
S2: state preview: both picked → the part sways through a tenth of its range once, or shows an arrow with reduced motion
S3: state contradiction: no solution → E6; the part stays where it was
S4: state wrong picks: what was picked cannot form this type, or both picks are on one part → the reason, such as what a joint of this type needs, or that a part cannot be joined to itself; nothing is added
I1: entry: Joint (M), Make it move, or double-click a joint to edit it
I2: Enter or OK adds the joint; Escape removes the preview
A1: Type is a radio group; the line under each type is read with it
