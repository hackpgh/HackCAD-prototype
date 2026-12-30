---
id: R-CAM-037
title: Height map for shallow cuts
status: active
version: 0.3.0
rev: 1
page: REQ.CAM
slot: reqs
order: 37
source: [F-CAM-6.AC5, F-CAM-6.C5]
constrained_by: [A-CAM-1, A-CAM-3, A-PROF-1]
design: [SCR-CAM-05.E6, DLG-CAM-06.E1, DLG-CAM-06.E2, DLG-CAM-06.E3, DLG-CAM-06.E4, DLG-CAM-06.E5, DLG-CAM-06.S1, DLG-CAM-06.S2, DLG-CAM-06.I2]
requires: [R-CAM-035, R-CAM-025, R-CAM-029]
hash: 13a228d49e29
refs: [A-CAM-1, A-CAM-3]
pins: [specification@0.21.4]
---

C1: A-CAM-1 MUST offer a grid of 5 x 3 points by default, from 2 x 2 to 20 x 20, over the area to be isolated.
C2: A-CAM-3 MUST write a probing file only for a profile with probe support and a probe block in its template.
C3: A-CAM-3 MUST use the manual Z-touch steps otherwise.
C4: A-CAM-3 MUST move between probe points at the safe height.
C5: A-CAM-3 MUST limit each probing move to 3 mm below zero, with the spindle off.
C6: A-CAM-1 MUST accept results from a file with X, Y and Z per line, or typed values.
C7: A-CAM-1 MUST refuse results that are not finite, that do not match the grid within 0.5 mm, or that are more than 1.5 mm from zero.
C8: A-CAM-1 MUST correct Z by bilinear interpolation between the points, dividing moves so that the error is at most 0.01 mm.
C9: A-CAM-1 MUST apply the height map only to isolation cuts.
C10: A-CAM-1 MUST NOT extrapolate beyond the grid; the job is refused when isolation lies outside it.
C11: A-CAM-3 MUST block posting while a height map is on and incomplete.
C12: A-CAM-3 MUST discard the height map when the zero, the blank or the machine changes.
V1: On a tilted test plane, the isolation's depth below the surface stays the same over the whole board.
