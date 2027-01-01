---
id: R-ELEC-013
title: Controller template and the KiCad suggestion
status: active
version: 0.2.0
rev: 0
page: REQ.ELEC
slot: reqs
order: 13
source: [F-ELEC-2.C5, F-ELEC-2.AC12, SRC-15#p28, SRC-19#p10, SRC-19#p27]
requires: [R-ELEC-012]
constrained_by: [A-LIB-1, A-ELEC-1, A-UI-1]
design: [SCR-ELEC-02.E20]
hash: e31e07e9be3d
pins: [specification@0.21.4]
---

C1: A-LIB-1 MUST ship a controller board template with a D-pad, ABXY, Start, Select, an analog stick with its ADC, and a Raspberry Pi Zero 2 W, with every control mapped to a pin.
C2: A-LIB-1 MUST ship that template fully routed on two copper layers, with 0 design errors and 0 unrouted connections at 0.6 mm width and 0.4 mm clearance.
C3: A-ELEC-1 MUST insert the template as an independent board that can be edited, with new IDs and without name clashes in the project's netlist.
C4: A-UI-1 MUST suggest KiCad once per board when the netlist connections on the board go over 50, with Link a KiCad file and Not now, without stopping the member's work.
V1: The template opens with 0 errors and 0 unrouted; the 51st connection brings up the suggestion once.
<!-- file: TC-1.md -->
---
id: TC-1
title: The template is clean
verifies: [C1, C2, C3]
---

GoogleTest.
Given the shipped template inserted in a project that already has nets 5V and GND, then the design check gives 0 errors and 0 unrouted, every one of its 10 switches and both stick axes has a pin, and the project has one net named 5V and one named GND.
When a switch of the inserted board is moved, then the library template is unchanged.
<!-- file: TC-2.md -->
---
id: TC-2
title: Suggest KiCad once
verifies: [C4]
---

Qt Test.
Given a board with 50 connections, then no suggestion is shown.
When a 51st is added, then the panel suggests KiCad; after Not now and 5 more connections it is not shown again, and it is not shown after reopening the project.
<!-- file: prose.md -->
**Requirement.** The library has a ready-made controller board: D-pad, ABXY, Start, Select, an analog stick with its ADC, and a Raspberry Pi Zero 2 W. Its pins are mapped and its two copper layers are routed at 0.6 mm width and 0.4 mm clearance, with no errors and nothing open. Inserting it gives the member an own board to change, and its nets do not collide with nets already in the project.

HackCAD's board tool is meant for small boards. When a board has more than 50 connections, the panel suggests KiCad once. The member can link a KiCad file or carry on.

**Rationale.** Pin mapping and routing are the hardest part of the handheld for novices; starting from a finished board avoids both (UF-56). The sources say only "a board with many more nets" than the handheld's 22, so 50 is assumed.

**Verification.** A core test checks the shipped template in CI. A shell test raises a board above 50 connections.
