---
id: DLG-SKETCH-01
title: Sketch on a plane through this
status: active
version: 0.1.0
rev: 0
area: SKETCH
serves: [F-SKT-1]
satisfies: [F-SKT-1.AC5, F-SKT-1.AC6]
over: SCR-SKETCH-01
source: [SRC-15#p10 UC-01, SRC-15#p23, SRC-18#p32, SRC-23#p8]
maturity: draft
hash: 5c85a6b969cd
pins: [definition@0.2.0]
---

E1: Reason line | "This face is too narrow to sketch on", "This face points away from you" or "This face is curved" | one line at the top of the pop-over, beside the clicked point
E2: Plane choices | Top plane, Front plane, Right plane, each moved to pass through the clicked point | hovering a choice shows the plane as a ghost; a click starts the sketch there; the plane closest to facing the member is first
E3: Tangent plane here | shown for a curved face | starts the sketch on the plane that touches the face at the clicked point
E4: Projected sketch | shown for a curved face | starts a flat sketch whose shapes are projected onto the curved face by the feature that uses it
E5: Use this face anyway | shown for a flat face | starts the sketch on the face itself
S1: state flat: the face is too small or faces away → E1, E2, E5
S2: state curved: the face is not flat → E1, E3, E4, E2
I1: entry: Sketch on a face that is narrow, turned away or curved
I2: Esc or a click elsewhere closes the pop-over; no sketch is made
A1: the first choice has focus; arrow keys move between choices and Enter picks
<!-- file: prose.md -->
The offer replaces a refusal. The member never has to learn what a datum plane is to get past a narrow strip.
