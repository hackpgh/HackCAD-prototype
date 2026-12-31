---
id: R-CAM-020
title: Simulation finds what could go wrong
status: active
version: pending
rev: 2
page: REQ.CAM
slot: reqs
order: 20
source: [F-CAM-4.AC2, F-CAM-4.AC6, F-CAM-4.C2, F-CAM-4.C3]
constrained_by: [A-CAM-2, A-CAM-1]
design: [SCR-CAM-03.E4, SCR-CAM-03.E5, SCR-CAM-03.S3, SCR-CAM-03.S4, SCR-CAM-03.I2, SCR-CAM-03.I3, SCR-CAM-03.E6]
requires: [R-CAM-012, R-CAM-004]
hash: 1e87fea8e16c
pins: [specification@0.21.4]
refs: [A-CAM-2, A-UI-1]
---

C1: A-CAM-2 MUST report a gouge where the tool cuts more than 0.1 mm into the finished part.
C15: A-CAM-2 MUST report a gouge where a cut goes more than 0.1 mm deeper into the board under the blank than its operation is meant to: 6 mm for the holes of registration pins.
C16: A-CAM-2 MUST report contact, or a distance of less than 1 mm, between the moving tool or holder and a registration pin, and MUST count the pin as standing in the lower half of the blank.
C2: A-CAM-2 MUST report uncut stock where more than 0.1 mm is left in a place that an operation was to clear.
C3: A-CAM-2 MUST list what the shape of the chosen bit leaves (the rounding in inside corners, and the round ends and the ridges of engraved lines) as a note, not as a finding.
C4: A-CAM-2 MUST report every rapid move during which any part of the tool or the holder touches stock that is still there at that moment.
C5: A-CAM-2 MUST report a tool that is too short when the cut is deeper than its cutting length, or when its shank or holder touches the stock or the part.
C6: A-CAM-2 MUST report contact, or a distance of less than 2 mm, between the moving tool or holder and the workholding.
C7: A-CAM-2 MUST report travel exceeded when the distance between the highest and lowest coordinate in X, Y or Z, counting the retracted moves and the zero point itself (where the bit is touched off), is greater than the machine's travel.
C8: A-CAM-2 MUST give each finding its kind, its setup, its operation, its move, its place and its size.
C9: A-CAM-2 MUST check every move with a cell size of 0.1 mm or less, whatever the playback speed is.
C10: A-CAM-2 MUST give the same findings with and without a GPU.
C11: A-CAM-2 MUST store with its result a fingerprint of every input (stock, part, workholding, zero, setups, operations, tools, feeds, toolpaths and machine profile).
C12: A-CAM-2 MUST report "not simulated" if the run was cancelled, failed or ran out of memory.
C13: A-UI-1 MUST move the scrubber, the view and the selected operation to a finding when it is clicked.
C14: A-CAM-2 MUST name with every result what it does not know or did not check, such as an axis whose travel the machine profile does not give.
V1: A job made to contain each problem is caught, and its corrected twin is clean.
