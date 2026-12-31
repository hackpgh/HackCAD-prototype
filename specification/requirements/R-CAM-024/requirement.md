---
id: R-CAM-024
title: Motion rules in every G-code file
status: active
version: pending
rev: 2
page: REQ.CAM
slot: reqs
order: 24
source: [F-CAM-5.C1, F-CAM-5.C6, F-CAM-5.AC1]
constrained_by: [A-CAM-3, A-PROF-1]
design: [DLG-CAM-03.E6, DLG-CAM-03.E7, DLG-CAM-03.S4, DLG-CAM-03.S5]
requires: [R-CAM-023]
hash: 84444f027c50
pins: [specification@0.21.4]
refs: [A-CAM-3, A-UI-1]
---

C1: A-CAM-3 MUST write the units (G21 for mm, G20 for inches), absolute distance (G90), the XY plane (G17), feed per minute (G94) and the work offset before the first movement.
C2: A-CAM-3 MUST NOT switch units within a file.
C3: A-CAM-3 MUST write numbers with a full stop as the decimal sign, without exponents or separators, whatever the computer's language is, with 3 decimals in mm and 4 in inches.
C4: A-CAM-3 MUST set the safe height to 10 mm above the highest point of the stock and the workholding.
C5: A-CAM-3 MUST refuse to post when that height does not fit the machine's Z travel together with the deepest cut.
C6: A-CAM-3 MUST make the first movement of a file, and the first after every bit change, a movement in Z alone to the safe height.
C7: A-CAM-3 MUST write a rapid movement in X or Y only at or above the safe height.
C8: A-CAM-3 MUST lower the tool at rapid speed to no less than 2 mm above the stock's highest point at that place.
C9: A-CAM-3 MUST use the plunge feed below that point.
C10: A-CAM-3 MUST start the spindle at the operation's speed and wait at least 3 s before any movement below the safe height.
C11: A-CAM-3 MUST write a feed with the first cutting movement after every start or bit change.
C12: A-CAM-3 MUST end every file with a move to the safe height, the spindle stopped and the end of program.
C13: A-CAM-3 MUST NOT move to a home or machine position.
C14: A-CAM-3 MUST NOT write G28, G30, G53, G92, G10 or any tool length command (G43, G43.1, G49) itself; such commands may only come from the machine's template.
C15: A-CAM-3 MUST apply the profile's axis directions and scales to every coordinate, where a scale is the factor by which the wanted way is multiplied: 100/98 for an axis that goes only 98 mm when it is told 100.
C16: A-CAM-3 MUST swap G2 and G3 when an odd number of the axes in the arc's plane is reversed.
C17: A-CAM-3 MUST write arcs as straight moves within 0.005 mm when the scales of those two axes differ.
C18: A-CAM-3 MUST read its finished text back with a separate interpreter, treating the template's bit-change and probe blocks as unknown movement after which the position must be stated again.
C19: A-CAM-3 MUST write no file when any position differs from the plan by more than 0.01 mm, when a coordinate is beyond the checked extent, or when the text breaks any of this requirement's rules of movement.
C20: A-CAM-3 MUST write all files of a post or none, replacing existing files only after the member agrees.
C21: A-UI-1 MUST propose the space's CNC folder for saving and let the member choose another.
C23: A-CAM-3 MUST write G91.1, by which the centre of an arc counts from its start, before the first movement and after every bit change where the controller is known to have it, and MUST NOT write it otherwise.
C24: A-CAM-3 MUST give every file of a post a name of its own, and MUST write no file when two names differ only in upper and lower case.
V1: An independent reader of any posted file finds no rapid movement below the safe height except straight up or down, and ends with the spindle off.
