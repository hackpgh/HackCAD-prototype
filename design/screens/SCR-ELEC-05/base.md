---
id: SCR-ELEC-05
title: Layout result card and fix chip
status: active
version: 0.1.0
rev: 0
area: ELEC
source: [SRC-21#p10, SRC-21#p11, SRC-21#p12, SRC-21#p16, SRC-28#p13, SRC-28#p14]
serves: [F-ELEC-4, F-ELEC-2 (E3)]
satisfies: [F-ELEC-4.AC3, F-ELEC-4.AC5, F-ELEC-4.AC6, F-ELEC-4.AC8, F-ELEC-4.AC9]
maturity: draft
hash: a8cd842e1046
pins: [definition@0.2.0]
---

E1: Result line | the layout | "Routed 9 of 10 connections · 0 jumpers · board 70 × 50 mm"
E2: Open connection | each one not made | "5V has to cross D2." ; hovering highlights the airwire and the trace in its way
E3: Make jumper, Add jumpers for the rest | jumpers the layout worked out | a ghost shows each jumper; clicking adds it
E4: Try again | — | lays the board out again from another starting arrangement
E5: Smaller board | — | looks for a smaller outline that still fits the parts
E6: Check line | the design check | "Design check passed", or the number of errors with Show
E7: Fix chip | the overlap beside it | the first fix, for example "Move S1 back"; "more ▾" lists "Re-route these two" and "Make a jumper"
E8: Overlap list | all open overlaps | in the card under the board: "S1's GND trace crosses A0" with the same three fixes
E9: Progress | while the layout runs | "Placing parts…", "Routing 6 of 10", with Stop
S1: state running: the board stays visible and the card shows E9
S2: state complete: all connections made → a green tick and "All 10 connections made"
S3: state partly done: some connections open → an amber mark, E2 and E3
S4: state stopped: Stop was pressed → "Stopped. The board is as it was."
S5: state no smaller board: → "No smaller board found. 70 × 50 mm is the smallest with these parts."
S6: state nothing can move: every part is placed → "All parts are placed, so only traces were laid out."
S7: state overlap: a chip stands beside each red hatch; the card lists them all
I1: entry: after promotion, and after Auto layout ▸ Selected parts or Whole board
I2: each action is one undo step; Ctrl+Z (⌘Z) brings back the board from before
I3: exit: the card can be closed, and is opened again from the Connections row in the tree
A1: the chip and the card are reachable with Tab; the result line is announced when the layout ends
<!-- file: prose.md -->
The card under the board reports what auto layout did. It names any connection that is still open and what is in its way, and it offers the next step. The fix chip appears right beside an overlap while a part is being moved.
