---
id: F-ELEC-2
title: In-app 1–2 layer boards and route assist
status: active
version: 0.2.0
rev: 0
page: FEAT.ELEC
slot: features
order: 2
source: [SRC-15#p7, SRC-15#p20, SRC-15#p28, SRC-15#p32, SRC-15#p61, SRC-16#p22, SRC-18#p30, SRC-18#p38, SRC-19#p4, SRC-19#p6, SRC-19#p7, SRC-19#p8, SRC-19#p10, SRC-19#p11, SRC-19#p25, SRC-21#p12, SRC-21#p14, SRC-28#p13, SRC-28#p14, SRC-31]
requires: [F-ELEC-3, F-LIB-1, F-LIB-2, F-CAM-3, F-CAM-8]
hash: 6f67a27357d6
---

G1: A member wants to design a simple board and mill it at the space without learning a full electronics CAD tool.
C1: Must: a member draws a board with an outline, one or two copper layers, silkscreen and drill layers, and places library footprints on either side (EL-2).
C2: Must: pads, vias and hand-drawn traces follow width and clearance rules (EL-2).
C3: Must: the rules come from the chosen milling bit and cutting depth, not from a generic table (UF-101).
C4: Must: Route assist routes one chosen net at a time and pushes nearby traces aside (UF-56).
C5: Must: a controller board that is already pin-mapped and routed is available as a starting point, and boards too complex for this tool are pointed to KiCad (UF-56).
C6: Must: a connection that cannot be a trace can be made with a jumper wire between two jumper pads, and turned back into a trace (UF-104).
C7: Must: the board becomes a 3D part with every component at its real height, ready for a case.
C8: Must: the board is handed to the space's CNC in one step, and the milling job stays tied to the board (EL-3).
C9: A board has at most two copper layers; larger designs use the KiCad link.
AC1: A board drawn as 220 × 88 mm with 22 mm corners and two copper layers appears in the project as a part made on the CNC (UC-1) (SRC-19#p6, step 3).
AC2: A part given the position X −92, Y 22 sits exactly there, a part put on the bottom is shown as being on the other side, and a connector near an edge lines up with the outline (UC-1) (SRC-19#p7, step 4; SRC-19#p8, step 5).
AC3: With a 30° V-bit the board's rules are 0.6 mm traces with 0.4 mm clearance, and a bit that cuts wider raises them (UC-1) (SRC-19#p10, step 7).
AC4: Route assist completes the chosen net, moves only traces that are not locked, and leaves no clearance error (UC-1) (SRC-19#p10, step 7).
AC5: A finished board reports 0 errors and 0 unrouted connections (UC-1) (SRC-19#p10, step 7).
AC6: The 3D board shows each part at its library height and names any part whose height is not known (UC-2) (SRC-19#p11, step 8).
AC7: Turning the night light's open 5V connection into a jumper adds two pads 0.3 in apart, makes all 10 connections and passes the design check (UC-3) (SRC-21#p12, step 10).
AC8: Turning a jumper back into a trace removes its pads when a copper path exists, and otherwise keeps the jumper and says why (UC-3).
AC9: The night light board goes to milling as isolation, 0.9 mm drills, 1.0 mm drills and outline, in that order, as one G-code file on the Genmitsu; a double-sided board gives one file per side (UC-4) (SRC-21#p14, step 12; SRC-19#p25, step 22; SRC-31).
AC10: After the board is edited, its milling job is either updated or marked as out of date; it never silently posts the old board (UC-4).
AC11: A gap too narrow for the chosen bit is marked on the board before anything is posted (UC-4).
AC12: The controller template opens with 0 unrouted connections, and a board with more than 50 connections suggests KiCad (UC-1) (SRC-19#p10, step 7).
N1: SRC-21#p14 writes one G-code file per tool change. SRC-31 replaces that for the Genmitsu: its controller changes tools mid-job and its bitsetter restores Z, so a board job is one file per side.
N2: The 50-connection threshold is assumed; the source says only "many more nets" than the handheld's 22.
<!-- file: prose.md -->
**Problem.** Members can mill a board at the space, but general electronics tools are built for factory boards: their default rules do not match an engraving bit, and they know nothing about the case or the machine.

**Change.** HackCAD offers a small board designer for one- and two-layer boards. Members draw the outline, place real parts and connect them by hand or one net at a time with Route assist. Trace width and clearance come from the bit that will cut the board. Where a single-sided board cannot route a connection, a jumper wire hops over.

The finished board is a 3D part for the case and a milling job for the CNC. On the Genmitsu a job is one G-code file per board side, because its controller changes tools mid-job. Larger designs are pointed to KiCad.
<!-- file: usecases/UC-1.md -->
---
id: UC-1
title: Draw and route a simple board
---

Actor: a member making a controller board for a handheld.
Precondition: an Electronics project; the space's CNC and bit are known.
Goal: a routed one- or two-layer board that the CNC can cut.
Outcome: a board with every connection made and no design errors, at the bit's own rules.
<!-- file: usecases/UC-2.md -->
---
id: UC-2
title: Turn the board into a part to build around
---

Actor: the same member, about to design the case.
Precondition: a board with its parts placed.
Goal: a solid with real component heights.
Outcome: the board and its components exist as 3D bodies, and any unknown height is named.
<!-- file: usecases/UC-3.md -->
---
id: UC-3
title: Hop over a trace with a jumper
---

Actor: a member with a single-sided board and one connection that cannot be a trace.
Precondition: one open connection crosses another trace.
Goal: finish the board without a second copper side.
Outcome: a jumper with two pads completes the connection and is counted as a part to fit.
<!-- file: usecases/UC-4.md -->
---
id: UC-4
title: Send the board to the mill
---

Actor: a member ready to mill the board.
Precondition: a board with no design errors.
Goal: a milling job that matches the board.
Outcome: a job with one file per side on the Genmitsu, tied to the board's current state.
