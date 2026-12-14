---
id: SCR-ELEC-08
title: Build sheet
status: active
version: 0.1.0
rev: 0
area: ELEC
source: [SRC-21#p13, SRC-21#p16, SRC-28#p11]
serves: [F-ELEC-8]
satisfies: [F-ELEC-8.AC1, F-ELEC-8.AC2, F-ELEC-8.AC3, F-ELEC-8.AC4, F-ELEC-8.AC5]
maturity: draft
hash: 06e9320fe844
pins: [definition@0.2.0]
---

E1: Top view | the layout | at 1:1, with designators and wires
E2: Underside view | the top view mirrored left to right | labelled "Underside: what you see while soldering"
E3: Assembly order | the parts, low ones first | numbered, with value and holes
E4: Jumper list | each jumper or wire | name, length in inches and mm, colour
E5: Strip cuts | each cut | hole name; only on stripboard
E6: Drill sizes | holes grouped by diameter | "12 × 0.9 mm · parts and jumpers", "30 × 1.0 mm · headers"
E7: Bought parts | from the netlist | quantity, part and value
E8: Scale bar | 50 mm | "Measure this line: it must be 50 mm."
E9: Paper | "Letter", "A4" | default from the space's profile
E10: Print at 1:1 | — | prints without scaling; the system print dialog opens at 100%
E11: Save as PDF | — | the same pages as a file
S1: state unfinished: connections are still open → amber line "2 connections are not made yet." on the screen and on the sheet
S2: state does not fit the paper: → the view is split over pages with overlap marks, and the panel says how many pages
S3: state no jumpers or cuts: → that list is left out
I1: entry: Build sheet in the Electronics toolbar or a board's right-click menu
I2: exit: Back to the board; the sheet always shows the current layout
A1: the lists are text that can be selected and read aloud
<!-- file: prose.md -->
The build sheet is the paper for the soldering bench. It shows the board at true size from both sides, with the lists and the order needed to build it.
