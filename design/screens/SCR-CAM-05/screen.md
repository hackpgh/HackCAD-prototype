---
id: SCR-CAM-05
title: Board milling
status: active
version: pending
rev: 10
maturity: draft
area: CAM
kind: Panel
serves: [F-CAM-8]
satisfies: [F-CAM-8.AC1, F-CAM-8.AC2, F-CAM-8.AC3, F-CAM-8.AC4, F-CAM-8.AC5]
hash: d6ab0ebbc1ab
pins: [definition@0.12.4]
refs: [DLG-CAM-06, DLG-CAM-07]
---

E1: Source | board | For a board of the project "From the board ‹name› · linked" with Go to the board, and Update job when the board changed; a board from files is a part of the project, whose files Import copper layers (DLG-CAM-07) read, and has no such line. After an update it lists what the update changed by itself, such as new places of the pins or a depth that goes through a thicker board, until the next update. It stands above the sequence and above the values of an isolation
E2: Sequence | job | Isolation top, flip with pins, isolation bottom, drill passes by size, outline with tabs; sides appear only when they exist
E3: Isolation | V-bit | Bit with "Choose another", then "Depth", "Passes", "Overlap" and the speeds, each change worked out at once, with the resulting width, such as "‹n› passes · clears ‹width›"
E4: Narrow gaps | board and bit | "‹n› gaps are narrower than the bit's ‹width› cut", marked on the board and listed with their widths; a button names the finer bit or the smaller depth that fits, if there is one; Go to the board is at the source (E1), and the board view marks the same gaps
E5: Touching nets | board | "SDA touches 5V", with Go to the board. Not built here: the design check on the board names nets that touch, and no job is made or updated before they are apart
E6: Height map | machine profile | Off or On, for the side of this isolation; while it is on, the points measured so far as "‹n› of ‹n› points", that there is no G-code before all are measured, what is asked about the heights, which of them was measured where the blank is cut away before, or why the heights were dropped, and "Measure the copper…", which opens the height map (DLG-CAM-06) again
E7: Before you cut | fixed text | That the widths are right only for a flat blank, the tip that is entered and Z zeroed on the copper, or with the height map on only for heights measured with this bit and this zero and a blank that does not move afterwards; that the moves are checked against the copper read from the files and not against the member's drawing, or for a board of the project against its copper and not whether the circuit does what is wanted, so the nets are tested with a meter before power; and the dust
S1: state no board: opened from CAM with nothing selected → Import copper layers (DLG-CAM-07) opens
S2: state linked: the board changed → the paths shown follow the board, the simulation is marked out of date, and the job cannot be posted until Update job is clicked: "The milling job is older than the board. Update the job first."
S3: state link broken: the board was deleted → "The board of this job was deleted. Choose another board."; the operations stay for viewing and cannot be posted, and Choose another board lists the other milled boards, if there are any
I1: entry: Import copper layers in the CAM toolbar, or Mill this board on a board; the isolation opens when its job is made, and by a click on it in the job
A1: Marked gaps are listed as well as drawn, and can be stepped through from the keyboard
