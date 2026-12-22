---
id: F-ELEC-3
title: One netlist, three views; proto boards
status: active
version: 0.2.0
rev: 0
page: FEAT.ELEC
slot: features
order: 3
source: [SRC-15#p7, SRC-15#p31, SRC-15#p32, SRC-15#p33, SRC-15#p45, SRC-15#p47, SRC-21#p3, SRC-21#p4, SRC-21#p5, SRC-21#p6, SRC-21#p7, SRC-21#p8, SRC-28#p10, SRC-28#p11, SRC-28#p12, SRC-28#p15, SRC-28#p18, SRC-29#p7]
requires: [F-APP-1, F-LIB-1, F-VIEW-5]
hash: 20b0cf06a610
---

G1: A member plans and tests a circuit in the form they know, a breadboard, and wants the same circuit to carry over to a schematic and a real board without drawing it again.
C1: Must: a project has one list of connections (the netlist), shared by every board, breadboard and schematic (UF-92).
C2: Must: proto boards are available as breadboard (full, half, mini), perfboard, stripboard and bus-pattern board, each knowing which holes are joined inside (UF-92).
C3: Must: parts snap to the 0.1 in hole grid with good and bad holes shown before the part is dropped, and two-lead parts stretch between holes (UF-93).
C4: Must: a part whose two leads would be joined is refused with the reason (UF-93).
C5: Must: pointing at a hole shows every hole joined to it and the parts connected there (UF-93).
C6: Must: wires, solder bridges and strip cuts make and break connections, and the underside can be worked on as it is seen when the board is turned over (UF-94).
C7: Must: connections not yet made are shown, and (Should) the next one to make is pointed out (UF-94, UF-113).
C8: Must: board, breadboard and schematic are views of the same connections; selecting a part or net in one shows it in the others (UF-98).
C9: Must: where a view differs from the netlist, the difference is shown and nothing is rewired silently (UF-98).
C10: Should: any board can be shown as a breadboard picture (UF-99).
C11: Should: a schematic is drawn from the netlist with ANSI symbols, or IEC by choice; it is for reading, not for editing connections (UF-96).
C12: The circuit can be saved as a file that the HackBench simulator can open.
AC1: Adding a half breadboard gives 400 holes with the usual rows and rails joined, and the project then holds a netlist and a breadboard layout (UC-1) (SRC-21#p3, step 1).
AC2: An Arduino Nano placed across the centre channel has all 30 legs in free holes, and its position is shown as good before it is dropped (UC-1) (SRC-21#p4, step 2).
AC3: R1 stood in one column is refused with the reason that both leads are joined; laid across columns 18 to 22 it is accepted (UC-1) (SRC-21#p5, step 3).
AC4: Pointing at column 19 shows rows f to j joined, with a leg of LDR1 and a leg of R2 (UC-1) (SRC-21#p6, step 4).
AC5: Following the next unmade connection through nine wires leaves 0 unmade; wires on 5V are red and wires on ground are black (UC-1) (SRC-21#p7, step 5).
AC6: Selecting R1 in any view highlights it in the other two and in the project tree (UC-2) (SRC-21#p8, step 6).
AC7: A connection that the netlist has and a view lacks is shown as still to make; copper or wire that the netlist no longer wants is shown as extra; neither is changed until the member acts (UC-2).
AC8: A second layout in the same project, such as a perfboard, starts with the same parts and connections (UC-3).
AC9: A solder bridge joins two pads, a strip cut separates a strip, and the underside shows both mirrored left to right (UC-3).
AC10: A breadboard picture made from a milled board has the same connections, none unmade, and the board is unchanged (UC-2).
AC11: The schematic holds every part and net; a symbol that was moved stays where it was put, and changes to a board do not disturb it (UC-2).
AC12: No connection can be added, removed or changed in the schematic in version 1 (UC-2).
AC13: The exported circuit file holds the netlist, the proto-board layout and the part ratings (UC-4) (SRC-28#p18).
N1: Printing the schematic, exporting it, and rule-based electrical checks come after 1.0 (V1.1).
N2: The tutorial does not say where the night light's connections come from before they are wired. They come from a pasted pin list, a pin-map preset, a template or the wires themselves.
<!-- file: prose.md -->
**Problem.** Beginners test circuits on a breadboard but have to redraw them as a schematic and again as a board. Each copy is a chance for a mistake, and a breadboard hides which holes are joined.

**Change.** A project keeps one netlist. Breadboard, board and schematic are views of it, so nothing is converted or copied. On a proto board, parts snap to the holes, a bad position is shown before the part is dropped, and pointing at a hole shows what it is joined to. The wire tool leads the member through each connection still to make.

The schematic is drawn from the same connections and is read-only in version 1. A circuit can also be saved as a file for the separate HackBench simulator.
<!-- file: usecases/UC-1.md -->
---
id: UC-1
title: Plan and test a circuit on a breadboard
---

Actor: a member new to electronics, with parts and a breadboard on the bench.
Precondition: an Electronics project; the circuit's parts are in the library.
Goal: a breadboard plan that works when it is built exactly as shown.
Outcome: every part sits in valid holes and every connection is made.
<!-- file: usecases/UC-2.md -->
---
id: UC-2
title: Read the same circuit another way
---

Actor: a member who wants to check the circuit against a datasheet, or one who cannot read a schematic.
Precondition: a project with a netlist and at least one layout.
Goal: see the circuit as a schematic, a breadboard or a board.
Outcome: the same parts and connections in each view, with differences pointed out.
<!-- file: usecases/UC-3.md -->
---
id: UC-3
title: Build the circuit on perfboard or stripboard
---

Actor: a member who wants a soldered version without milling.
Precondition: a circuit tested on a breadboard.
Goal: plan the bridges, cuts and wires.
Outcome: a second layout with every connection made.
<!-- file: usecases/UC-4.md -->
---
id: UC-4
title: Take the circuit to the simulator
---

Actor: a member or instructor using HackBench.
Precondition: a project with a proto-board layout.
Goal: simulate the board that was designed.
Outcome: a file that holds the netlist, the layout and the part ratings.
