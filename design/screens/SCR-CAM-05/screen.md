---
id: SCR-CAM-05
title: Board milling
status: active
version: pending
rev: 4
maturity: draft
area: CAM
kind: Panel
serves: [F-CAM-8]
satisfies: [F-CAM-8.AC1, F-CAM-8.AC2, F-CAM-8.AC3, F-CAM-8.AC4, F-CAM-8.AC5]
hash: e0ffed95c56d
pins: [definition@0.12.4]
refs: [DLG-CAM-07]
---

E1: Source | board | For a board of the project its name with a link mark; a board from files is a part of the project, whose files Import copper layers (DLG-CAM-07) read
E2: Sequence | job | Isolation top, flip with pins, isolation bottom, drill passes by size, outline with tabs; sides appear only when they exist
E3: Isolation | V-bit | Bit with "Choose another", then "Depth", "Passes", "Overlap" and the speeds, each change worked out at once, with the resulting width, such as "‹n› passes · clears ‹width›"
E4: Narrow gaps | board and bit | "‹n› gaps are narrower than the bit's ‹width› cut", marked on the board and listed with their widths; a button names the finer bit or the smaller depth that fits, if there is one; for a board of the project also Go to the board
E5: Touching nets | board | "SDA touches 5V", with Go to the board
E6: Height map | machine profile | Off or On, with the points measured so far
E7: Before you cut | fixed text | That the widths are right only for a flat blank, the tip that is entered and Z zeroed on the copper; that the moves are checked against the copper read from the files and not against the member's drawing, so the nets are tested with a meter before power; and the dust
S1: state no board: opened from CAM with nothing selected → Import copper layers (DLG-CAM-07) opens
S2: state linked: the board changed → operations refresh, and the simulation is marked out of date
S3: state link broken: the board was deleted → the operations stay for viewing and cannot be posted, with Choose another board
I1: entry: Import copper layers in the CAM toolbar, or Mill this board on a board; the isolation opens when its job is made, and by a click on it in the job
A1: Marked gaps are listed as well as drawn, and can be stepped through from the keyboard
