---
id: DLG-CAM-06
title: Height map
status: active
version: pending
rev: 5
maturity: draft
area: CAM
kind: Dialog
serves: [F-CAM-6]
satisfies: [F-CAM-6.AC5]
hash: 76be32d1453e
pins: [definition@0.12.4]
refs: [SCR-CAM-05]
---

E1: Grid | board size | Columns and rows, 5 × 3 by default and from 2 × 2 to 20 × 20, over the area that the isolation cuts; the points are drawn over its outline with their numbers. Another grid drops what was measured
E2: Method | machine profile | "Touch off by hand"; "Probe" stands above it, and is chosen, if the machine has one and its profile knows the moves for it. Beside it is the unit the readings are in, mm or in, which starts as the unit of the machine
E3: Probe steps | generated file | "Save probe file…", run it, then "Load results…", with a reminder to test the contact by hand first and not to resume a file that stopped because a point was not touched but to raise the bit by hand first; the results are X, Y and Z in each line, in this order
E4: Manual steps | guide | "Move to point ‹n›: X ‹x›, Y ‹y›. Lower the bit until it just touches the copper. Type the Z you read. Raise the bit before you move on." with "Next point"; X and Y are what the machine shows at the point. A refused reading stays in the field with its point
E5: Map | measured values | Coloured map with the numbers shown, the count as "‹n› of ‹n› points", and the highest and the lowest point; a click on a point chooses it to measure it again
E6: Before you measure | fixed text | That the bit of the isolation is used with the spindle off, that X, Y and Z zero are set first, that the board is not moved until the isolation is cut, at which spot alone Z is set, before measuring, after every bit change and before the cut, what to do when that spot cannot be touched, and that lower copper is a minus number, or a plus number on a machine whose Z counts down
E7: Actions | map | "Clear the heights" drops all that was measured, "Turn off height map" (I2) and "Close"; closing keeps the heights in the job
E8: Confirm | states S6, S7 and S8 | "Point ‹n› is right" accepts a height that stands out as it was read, and "These heights are right" heights that do not fit the zero or are far from it, and "They were read in inches" or "They were read in mm" the unit; any change of a height asks again
E9: Side | setup | The setup, the side that lies up in it and how the blank was turned, above the manual steps and the probe steps, so that nobody measures or loads the other side
S1: state incomplete: points are missing → "11 of 15 points" and posting stays blocked while the height map is on
S2: state suspicious: a point is more than 1.5 mm from zero → "Point 7 is 2.4 mm low. Measure it again.", in the unit of the reading, and the value is not taken
S3: state dropped: the zero, the blank, the machine or the area that is cut changed → no point counts any more, and the reason stands where the guide is
S4: state hindered: a point lies beside the blank, too near to a clamp or a pin, or on or next to a place that is cut away before → it is named with the reason, and another number of columns or rows is asked for; with a height at a place that is cut away there is no G-code
S5: state no probe file: the machine has a probe, and its file cannot be made → the reason stands at the probe steps, and touching off by hand stays possible
S6: state stands out: a height differs by more than 0.3 mm from what the points around it suggest, or by more than 0.5 mm from a neighbour → the point is ringed in the map and named with what was typed and its unit, and there is no G-code until it is confirmed (E8) or measured again
S7: state does not fit the zero: the heights at the zero of the job, or nearest to it, are too far from 0, or all points are known and one is more than 0.6 mm from 0 → the height is named with what was typed and its unit, in one question for all heights, and there is no G-code until the heights are confirmed (E8) or measured again
S8: state another unit: all points are known and some were entered in another unit than the one of the machine → before any other question it is asked whether they were really read in it, with one height in both units, and there is no G-code until that is confirmed (E8) or they are entered again
I1: entry: Height map in SCR-CAM-05: On opens it, and so does Measure the copper there
I2: Turn off height map removes the block, and the isolation is cut flat
I3: Enter in the reading does the same as Next point, and the next point that is not measured is chosen
A1: The values are also a table, and each field is named by its point number
