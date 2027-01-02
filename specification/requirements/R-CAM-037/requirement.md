---
id: R-CAM-037
title: Height map for shallow cuts
status: active
version: pending
rev: 6
page: REQ.CAM
slot: reqs
order: 37
source: [F-CAM-6.AC5, F-CAM-6.C5]
constrained_by: [A-CAM-1, A-CAM-3, A-PROF-1]
design: [SCR-CAM-05.E6, DLG-CAM-06.E1, DLG-CAM-06.E2, DLG-CAM-06.E3, DLG-CAM-06.E4, DLG-CAM-06.E5, DLG-CAM-06.E6, DLG-CAM-06.E7, DLG-CAM-06.S1, DLG-CAM-06.S2, DLG-CAM-06.S3, DLG-CAM-06.S4, DLG-CAM-06.S5, DLG-CAM-06.S6, DLG-CAM-06.S7, DLG-CAM-06.E8, DLG-CAM-06.E9, DLG-CAM-06.I2, DLG-CAM-06.I3, DLG-CAM-06.A1]
requires: [R-CAM-035, R-CAM-025, R-CAM-029]
hash: 09b3071e37e1
refs: [A-CAM-1, A-CAM-3]
pins: [specification@0.21.4]
---

C1: A-CAM-1 MUST offer a grid of 5 x 3 points by default, from 2 x 2 to 20 x 20, over the area to be isolated.
C2: A-CAM-3 MUST write a probing file only for a profile with probe support and a probe block in its template.
C3: A-CAM-3 MUST use the manual Z-touch steps otherwise, and MUST offer them on a machine with a probe too.
C4: A-CAM-3 MUST move between probe points at the safe height.
C5: A-CAM-3 MUST limit each probing move to 3 mm below zero, with the spindle off.
C6: A-CAM-1 MUST accept results from a file with exactly X, Y and Z per line, in this order, from the zero of the setup, or typed values, each in mm or inch as the member says.
C7: A-CAM-1 MUST refuse results that are not finite, that do not match the grid within 0.5 mm, or that are more than 1.5 mm from zero.
C8: A-CAM-1 MUST correct Z by bilinear interpolation between the points, dividing moves so that the error is at most 0.01 mm.
C9: A-CAM-1 MUST apply the height map only to isolation cuts.
C10: A-CAM-1 MUST NOT extrapolate beyond the grid; the job is refused when isolation lies outside it.
C11: A-CAM-3 MUST block posting while a height map is on and incomplete.
C12: A-CAM-3 MUST discard the measured heights and say why when the zero, the blank, the machine, the side that lies up, the clamps and pins, the board or the grid changes.
C13: A-CAM-1 MUST keep one height map for each setup, so that the heights of one side are never used for the other.
C14: A-CAM-1 MUST take heights as counted from Z zero, upwards positive, after the scale and the direction of the machine's Z axis, and MUST refuse a height map while Z zero is not on top of the blank.
C15: A-CAM-1 MUST keep every move of an isolation through the air above the copper as measured, also at a place that is 1.5 mm high.
C16: A-CAM-3 MUST stop the probing program with an error when a probing move ends without contact.
C17: A-CAM-3 MUST accept as a probe block only the one line G38.2 Z{probe_depth} F{probe_feed}, with G90, G94 and G4 beside it.
C18: A-CAM-3 MUST write no probing file for a machine whose setup is not finished, and MUST read each probing file back before it is given out.
C19: A-CAM-3 MUST check the posted isolation against the measured surface and refuse the file when it does not follow it.
C20: A-CAM-3 MUST follow the map in a dry run too, in the air above it.
C21: A-CAM-3 MUST name one spot where Z is set before measuring, before the cut and after every bit change that is set by hand, in the dialog, the probing file, the setup sheet, the posting notes, the heading of the file and beside each such stop that comes before a cut which follows the map, and MUST refuse the map when that spot is cut away or a clamp stands there.
C22: A-CAM-1 MUST ask for a confirmation when a height differs by more than 0.3 mm from what the points around it suggest, when two neighbouring points differ by more than 0.5 mm, and when the measured surface at the zero of the job, or where the grid is nearest to it, is more than 0.3 mm from 0, with 0.005 mm more for each mm between that place and the zero, up to 0.6 mm; MUST ask once for the whole map, when all points are known, when a height is more than 0.6 mm from 0, and when heights other than 0 were entered in another unit than the one of the machine, with one of them in both units; MUST name the height and what was entered with its unit; MUST block posting while a question is open; and MUST ask again after any height was changed, loaded or cleared.
C23: A-CAM-1 MUST mark a point that lies nearer to a place cut away before than the radius of the bit and 0.1 mm, and A-CAM-3 MUST write no probing file while a point is marked and no G-code while a marked point has a height.
C24: A-CAM-1 MUST keep a height map on, without heights, when it cannot be read from the project, and say so.
C25: A-CAM-1 MUST ask for a depth of at least the copper and 0.01 mm while the height map is on.
C26: A-CAM-3 MUST give the lowest and the highest height in mm, and in inches too for a machine in inches, in the posting notes and the heading of the file.
C27: A-CAM-1 MUST name the setup and how the blank lies in it where heights are typed and loaded.
C28: A-CAM-1 MUST refuse heights, results and confirmations that were entered for another number of columns or rows than the grid has now, and change nothing.
V1: On a tilted test plane, the isolation's depth below the surface stays the same over the whole board.
