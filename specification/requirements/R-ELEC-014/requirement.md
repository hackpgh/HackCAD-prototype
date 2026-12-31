---
id: R-ELEC-014
title: Three views of one netlist
status: active
version: pending
rev: 1
page: REQ.ELEC
slot: reqs
order: 14
source: [F-ELEC-3.C8, F-ELEC-3.C9, F-ELEC-3.AC6, F-ELEC-3.AC7, SRC-15#p31, SRC-28#p12]
requires: [R-ELEC-007, R-ELEC-010]
constrained_by: [A-ELEC-1, A-REND-1, A-UI-1]
design: [SCR-ELEC-01.E1, SCR-ELEC-01.S4, SCR-ELEC-02.E1, SCR-ELEC-03.E1, SCR-ELEC-03.S3, SCR-ELEC-03.I3, UXR-ELEC-001]
hash: 822a266fd09e
pins: [specification@0.21.4]
refs: [A-ELEC-1, A-REND-1, A-UI-1]
---

C1: A-UI-1 MUST show a Board · Breadboard · Schematic switcher at the top left of the electronics viewport and open the layout of the chosen kind that was used last since the project was opened, or else the newest.
C2: A-UI-1 MUST offer a split view of any two of them side by side, in which one board is edited and "Edit here" changes to the other.
C3: A-UI-1 MUST highlight a selected part, net or connection in every open view and in the model tree, whichever of them it was selected in.
C4: A-ELEC-1 MUST apply a connection that is added or removed in a board or breadboard to the one netlist, and change no copper, wire or part of any other layout by doing so.
C5: A-ELEC-1 MUST report for each layout the connections it lacks as airwires, and each wire, trace, bridge or jumper that joins pins the netlist does not join as an extra connection.
C6: A-REND-1 MUST draw extra connections with a red outline and the label "⚠ Extra connection".
C7: A-UI-1 MUST show in a view with no layout of its kind what can be made there: Add board, or Show as breadboard when that is available.
V1: Removing the A0 connection on the breadboard leaves the board's A0 trace in place, now marked as extra.
