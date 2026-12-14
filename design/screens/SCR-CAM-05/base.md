---
id: SCR-CAM-05
title: Board milling
status: active
version: 0.1.0
rev: 0
maturity: draft
area: CAM
kind: Panel
serves: [F-CAM-8]
satisfies: [F-CAM-8.AC1, F-CAM-8.AC2, F-CAM-8.AC3, F-CAM-8.AC4, F-CAM-8.AC5]
hash: 09e96f9b45b7
pins: [definition@0.2.0]
---

E1: Source | board or files | Board name with a link mark, or the imported copper, hole and outline layers
E2: Sequence | job | Isolation top, flip with pins, isolation bottom, drill passes by size, outline with tabs; sides appear only when they exist
E3: Isolation | V-bit | Bit, depth, passes and overlap, with the resulting width, such as "3 passes · clears 0.31 mm"
E4: Narrow gaps | board and bit | "2 gaps are narrower than the bit's 0.15 mm cut", marked on the board, with Use a finer bit and Go to the board
E5: Touching nets | board | "SDA touches 5V", with Go to the board
E6: Height map | machine profile | Off or On, with the points measured so far
S1: state no board: opened from CAM with nothing selected → "Choose a board, or import copper layers"
S2: state linked: the board changed → operations refresh, and the simulation is marked out of date
S3: state link broken: the board was deleted → the operations stay for viewing and cannot be posted, with Choose another board
I1: entry: Mill this board on a board, or Import copper layers in the CAM toolbar
A1: Marked gaps are listed as well as drawn, and can be stepped through from the keyboard
<!-- file: prose.md -->
The whole board sequence, made in one action and still open to change.
