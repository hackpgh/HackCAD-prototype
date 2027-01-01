---
id: R-ELEC-018
title: Jumpers
status: active
version: 0.2.0
rev: 0
page: REQ.ELEC
slot: reqs
order: 18
source: [F-ELEC-2.C6, F-ELEC-2.AC7, F-ELEC-2.AC8, SRC-15#p32, SRC-21#p12, SRC-28#p14]
requires: [R-ELEC-011, R-ELEC-012, R-ELEC-016]
constrained_by: [A-ELEC-1, A-ELEC-2, A-EVAL-1, A-LIB-1, A-UI-1]
design: [SCR-ELEC-02.E14, SCR-ELEC-02.E15, SCR-ELEC-02.I8]
hash: 1daf0571d525
pins: [specification@0.21.4]
---

C1: A-LIB-1 MUST provide a jumper pad part with a 0.9 mm drill and a 2.0 mm copper ring, both changeable per machine, that can be placed by hand like any part.
C2: A-ELEC-2 MUST turn a selected airwire, trace or overlap into a jumper: two jumper pads joined by a straight wire on the parts side, with the rest of the connection routed in copper at the board's rules.
C3: A-ELEC-2 MUST choose the pads' distance as the smallest multiple of 0.1 in (2.54 mm) for which both pads and the remaining copper meet the rules.
C4: A-ELEC-2 MUST leave the board unchanged and say why when no such jumper up to 2.0 in is found.
C5: A-ELEC-1 MUST number jumpers J1, J2 and so on, list them as parts with their length, and count the connection as made.
C6: A-ELEC-1 MUST let a jumper be swapped for a 0 Ω resistor part when its length lies within that part's lead span.
C7: A-ELEC-1 MUST include a jumper's holes in the drill list, its pads in the copper, and its wire with its length in the BOM and build sheet.
C8: A-ELEC-1 MUST NOT show the jumper in the breadboard and schematic views as anything but the ordinary connection it makes.
C9: A-ELEC-2 MUST turn a jumper back into a trace by removing its pads and routing in copper, or keep the jumper and name the nets in the way when there is no path.
C10: A-UI-1 MUST run Make jumper with J on the selection and draw the jumper as a dashed arc.
C11: A-EVAL-1 MUST build a jumper in the 3D board as a wire body 1 mm above the parts side.
V1: Making the night light's 5V airwire a jumper adds J1 with pads 0.3 in apart, gives 10 of 10 connections and passes the design check.
<!-- file: TC-1.md -->
---
id: TC-1
title: The 5V jumper (S9 step 10)
verifies: [C1, C2, C3, C5, C7]
---

GoogleTest.
Given the stored night light board with 9 of 10 connections, where 5V is cut off by one 0.6 mm D2 trace, when the 5V airwire is made a jumper, then J1 exists with pads 7.62 mm apart (0.3 in), 10 of 10 connections are made, the design check has 0 errors, the drill list has 12 holes of 0.9 mm, and the BOM has one jumper of 0.3 in.
<!-- file: TC-2.md -->
---
id: TC-2
title: Limits, resistor and other views
verifies: [C4, C6, C8, C11]
---

GoogleTest.
Given a fixture where a 2.5 in wide area without room for a pad separates two pads, when a jumper is asked for, then it is refused and the board is unchanged.
Given J1 of 0.3 in and a 0 Ω resistor with a span of 0.2 to 1.2 in, when the swap is made, then J1 is gone from the jumper list, the resistor is in the BOM and the connection is still made; with a length of 0.1 in the swap is refused.
And the schematic and breadboard of the night light are the same before and after the jumper, and its 3D board has 7 component bodies, with J1's wire 1 mm above the parts side.
<!-- file: TC-3.md -->
---
id: TC-3
title: Back to a trace
verifies: [C9]
---

GoogleTest.
Given J1 and the D2 trace removed, when Make trace is run, then both pads are gone and 5V is copper.
Given J1 with D2 in place, then Make trace returns D2 and J1 is unchanged.
<!-- file: TC-4.md -->
---
id: TC-4
title: On screen
verifies: [C10]
---

Qt Test.
Given the board of TC-1, when the 5V airwire is clicked and J is pressed, then the tree shows "J1 jumper", a dashed arc is drawn, the panel reads 0.3 in, and the line reads "0 errors · 0 unrouted"; one undo removes it all.
<!-- file: prose.md -->
**Requirement.** A jumper is a short wire soldered on the parts side that hops over a trace. Make jumper (J) works on a selected airwire, trace or overlap. HackCAD adds two jumper pads (a 0.9 mm hole in a 2.0 mm copper ring), joins them with a wire, and routes the rest of the connection in copper.

- The pads are as close together as the rules allow, in steps of 0.1 in, so a pre-cut wire fits. The longest jumper is 2.0 in. If none fits, nothing changes and the reason is given.
- Jumpers are parts named J1, J2 and so on, with their length shown. Their holes go to the drill job, their pads into the copper, and their wires into the parts list and build sheet.
- Use 0 Ω resistor swaps the wire for a resistor of that span.
- On the breadboard and in the schematic a jumper is just a connection, because electrically it is one.
- Make trace turns a jumper back into copper if there is a path; otherwise the jumper stays and the message says what is in the way.
- Jumper pads can also be placed by hand before routing.
- In 3D a jumper is a wire 1 mm above the board.

For the night light's 5V connection, the result is J1 with its pads 0.3 in apart, and all 10 connections are made.

**Rationale.** On a single copper side two crossing connections cannot both be traces. A jumper keeps the board single-sided (SRC-21#p12). Showing the length lets a member see beforehand that the wire is in stock (SRC-21#p16). The limit of 2.0 in is assumed.

**Verification.** Core tests make and undo jumpers on a fixture board. A shell test does step 10 of the tutorial.
