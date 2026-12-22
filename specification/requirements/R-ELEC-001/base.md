---
id: R-ELEC-001
title: Project netlist
status: active
version: 0.2.0
rev: 0
page: REQ.ELEC
slot: reqs
order: 1
source: [F-ELEC-3.C1, F-ELEC-3.AC1, F-ELEC-3.AC8, SRC-15#p45, SRC-15#p47]
constrained_by: [A-ELEC-1, A-DOC-1, A-LIB-1]
design: [SCR-ELEC-01.E8, SCR-ELEC-01.S2, SCR-ELEC-01.S5]
hash: 75a3e3024d4e
pins: [specification@0.20.9]
---

C1: A-ELEC-1 MUST keep at most one netlist per project, created empty with the first board or layout and shared by every board, proto-board and schematic layout of that project.
C2: A-ELEC-1 MUST store for each part its designator, library part, value, pins (number, name, role) and the ratings of its library part (logic voltage, maximum pin current, forward voltage, forward current, inductive, polarity, voltage rating), with an unknown rating stored as null.
C3: A-ELEC-1 MUST store each net with a permanent ID, a name, a role (supply, ground or signal) and its set of pins, and a pin belongs to at most one net.
C4: A-ELEC-1 MUST number a new part with its library prefix and the lowest free number, so that the first resistor is R1 and the first photoresistor is LDR1.
C5: A-ELEC-1 MUST count the connections of a net with n pins as n − 1, or 0 for an empty net, and the project total as the sum over its nets.
C6: A-ELEC-1 MUST merge two nets when a connection joins them and at most one of them has a given name, keeping the given name and the older net's ID.
C7: A-ELEC-1 MUST refuse a connection between two nets that both have given names with the error `net_name_conflict` carrying both names, and leave the netlist unchanged, unless the command says which name to keep.
C8: A-DOC-1 MUST record every netlist change as one command that can be undone, whichever view, pin map or pasted list it came from.
C9: A-ELEC-1 MUST remove a deleted part's pins from their nets and keep a net with a given name even when it has no pins left.
V1: The night-light circuit loads as 6 parts, 6 nets and 10 connections; joining 5V to GND is refused and leaves them unchanged.
<!-- file: TC-1.md -->
---
id: TC-1
title: Night-light circuit counts
verifies: [C1, C2, C3, C5]
---

GoogleTest.
Given a new project, when a half breadboard and a 70 × 50 mm board are added, then both refer to the same netlist ID and the netlist is empty.
When the night-light parts and nets of this requirement are added, then the netlist has 6 parts, and 6 nets with 2, 2, 2, 2, 3 and 5 pins and a total of 10 connections.
And D1's ratings hold forward voltage 2.0 V and forward current 20 mA from the test library, and its logic voltage is null.
And adding pin S1.1 to net A0 directly, without a joining command, is refused because it is already on net D2.
<!-- file: TC-2.md -->
---
id: TC-2
title: Numbering parts
verifies: [C4]
---

GoogleTest.
Given an empty netlist, when two resistors, an LED, a button and a photoresistor are added, then their designators are R1, R2, D1, S1 and LDR1.
When R1 is deleted and another resistor is added, then the new one is R1.
<!-- file: TC-3.md -->
---
id: TC-3
title: Merging and refusing
verifies: [C6, C7]
---

GoogleTest.
Given net D9 with a given name and an unnamed net N1 with a lower ID, when their pins are connected, then one net named D9 with N1's ID holds all pins.
Given the night-light circuit, when a connection from U1 5V to U1 GND1 is requested, then the result is `net_name_conflict` with "5V" and "GND", and the serialised netlist is byte-identical to before.
When the same command says to keep "GND", then one net named GND holds 7 pins.
<!-- file: TC-4.md -->
---
id: TC-4
title: Undo and deletion
verifies: [C8, C9]
---

GoogleTest.
Given the night-light circuit, when LDR1 is deleted, then net 5V still exists with 1 pin and 0 connections, and the total is 8.
When U1 is also deleted, then net 5V exists with no pins.
When undo is called twice, then the netlist equals the original.
<!-- file: prose.md -->
**Requirement.** A project has one netlist: the list of parts and of which pins are connected. It is created empty with the first board or breadboard, and every layout in the project uses it.

- A part has a designator, a library part, a value and pins. It also carries the ratings from its library part (logic voltage, pin current, forward voltage and current, inductive, polarity, voltage rating). A rating that is not known is stored as unknown.
- A net has a permanent ID, a name, a role (supply, ground or signal) and pins. A pin is on one net at most.
- New parts get the lowest free number with their prefix: R1, D1, S1, LDR1.
- A net with n pins counts as n − 1 connections.
- Joining two nets merges them when at most one has a given name. Joining two named nets, such as 5V and GND, is refused with both names, unless the member has said which name to keep. Nothing is changed by a refusal.
- Every change is one undoable command. Deleting a part takes its pins off their nets. A named net stays even when it is empty.

The night-light circuit is the standard test circuit of this area. Its parts are U1 (Arduino Nano), R1 (220 Ω), R2 (10 kΩ), D1 (red LED), S1 (button, modelled with two legs) and LDR1 (photoresistor). Its nets, in this order, are 5V {U1 5V, LDR1.1}, D2 {U1 D2, S1.1}, D9 {U1 D9, R1.1}, LED_A {R1.2, D1 anode}, A0 {U1 A0, LDR1.2, R2.1} and GND {U1 GND1, U1 GND2, D1 cathode, S1.2, R2.2}. That makes 1 + 1 + 1 + 1 + 2 + 4 = 10 connections.

**Rationale.** Board, breadboard and schematic can only agree if the connections live in one place (SRC-15#p45). A silent merge of 5V and GND would hide a short circuit. The sources do not list the night light's nets; this list is worked out from its text (10 connections on the board, 9 wires on the breadboard) and is assumed. A real 6 mm tactile switch has four legs; two are used here because the tutorial's 12 holes of 0.9 mm only add up that way.

**Verification.** Core tests load the night-light circuit, count it, merge nets, refuse the 5V to GND joint, and undo each step.
