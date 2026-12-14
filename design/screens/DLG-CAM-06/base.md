---
id: DLG-CAM-06
title: Height map
status: active
version: 0.1.0
rev: 0
maturity: draft
area: CAM
kind: Dialog
serves: [F-CAM-6]
satisfies: [F-CAM-6.AC5]
hash: 4ece968cda1f
pins: [definition@0.2.0]
---

E1: Grid | board size | Columns and rows, 5 × 3 by default, drawn on the board with numbers
E2: Method | machine profile | "Probe" if the machine has one; otherwise "Touch off by hand"
E3: Probe steps | generated file | Save probe file, run it, then Load results
E4: Manual steps | guide | "Move to point 4. Lower the bit until it just touches the copper. Type the Z you read." with Next point
E5: Map | measured values | Coloured map with the numbers shown, and the highest and lowest point
S1: state incomplete: points are missing → "11 of 15 points" and posting stays blocked while the height map is on
S2: state suspicious: a point is more than 1.5 mm from zero → "Point 7 is 2.4 mm low. Measure it again."
I1: entry: Height map in SCR-CAM-05
I2: Turn off height map removes the block, and the isolation is cut flat
A1: The values are also a table, and each field is named by its point number
<!-- file: prose.md -->
Measures the copper before a shallow cut, with or without a probe.
