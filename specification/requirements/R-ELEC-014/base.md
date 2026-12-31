---
id: R-ELEC-014
title: Three views of one netlist
status: active
version: 0.2.0
rev: 0
page: REQ.ELEC
slot: reqs
order: 14
source: [F-ELEC-3.C8, F-ELEC-3.C9, F-ELEC-3.AC6, F-ELEC-3.AC7, SRC-15#p31, SRC-28#p12]
requires: [R-ELEC-007, R-ELEC-010]
constrained_by: [A-ELEC-1, A-REND-1, A-UI-1]
design: [SCR-ELEC-01.E1, SCR-ELEC-01.S4, SCR-ELEC-02.E1, SCR-ELEC-03.E1, SCR-ELEC-03.S3, SCR-ELEC-03.I3, UXR-ELEC-001]
hash: 07089b85d24a
pins: [specification@0.21.4]
---

C1: A-UI-1 MUST show a Board · Breadboard · Schematic switcher at the top left of the electronics viewport and open the last used layout of the chosen kind.
C2: A-UI-1 MUST offer a split view of any two of them side by side.
C3: A-UI-1 MUST highlight a selected part, net or connection in every open view and in the model tree, whichever of them it was selected in.
C4: A-ELEC-1 MUST apply a connection that is added or removed in a board or breadboard to the one netlist, and change no copper, wire or part of any other layout by doing so.
C5: A-ELEC-1 MUST report for each layout the connections it lacks as airwires, and each wire, trace, bridge or jumper that joins pins the netlist does not join as an extra connection.
C6: A-REND-1 MUST draw extra connections with a red outline and the label "Extra connection".
C7: A-UI-1 MUST show in a view with no layout of its kind what can be made there: Add board, or Show as breadboard when that is available.
V1: Removing the A0 connection on the breadboard leaves the board's A0 trace in place, now marked as extra.
<!-- file: TC-1.md -->
---
id: TC-1
title: Differences are shown, not fixed
verifies: [C4, C5]
---

GoogleTest.
Given the night light complete on a breadboard and routed on a board, when the connection between LDR1 and U1 A0 is removed from the netlist on the breadboard, then the board's copper is byte-identical to before, and it reports 1 extra connection on that trace and 0 airwires.
When a connection D2 to U1 D3 is added on the board, then the breadboard reports 1 airwire and no wire was added to it.
<!-- file: TC-2.md -->
---
id: TC-2
title: Switch and highlight (S9 step 6)
verifies: [C1, C2, C3, C6, C7]
---

Qt Test.
Given the wired night light, when Schematic is clicked and R1 is clicked, then R1 is selected in the tree; when Breadboard is clicked, then R1 is highlighted there.
When Split shows Schematic and Breadboard and net GND is clicked in one, then every part of GND is highlighted in both.
Given the extra connection of TC-1, then the Board view shows the label "Extra connection" at that trace.
Given a project with only a breadboard, when Board is clicked, then the view offers Add board.
<!-- file: prose.md -->
**Requirement.** A switcher at the top left of the viewport changes between Board, Breadboard and Schematic. Split shows any two side by side. All three show the project's one netlist.

- Selecting a part, net or connection anywhere highlights it in the other views and in the tree.
- Adding or removing a connection on a board or breadboard changes the netlist. The other layouts are not touched. They show the difference instead: a dashed airwire for a connection they lack, and a red outline with "Extra connection" for copper or wire that joins something the netlist no longer joins.
- A view with nothing to show offers to add a board or, once available, a breadboard picture.

**Rationale.** Members switch views to check their work, so the views must never drift apart and must never change by themselves: "nothing is silently rewired" (SRC-28#p12).

**Verification.** Core tests change the netlist from one layout and inspect the others. A shell test does step 6 of the night light tutorial.
