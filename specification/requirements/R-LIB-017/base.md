---
id: R-LIB-017
title: Electronics modules with real holes and ports
status: active
version: 0.2.0
rev: 0
page: REQ.LIB
slot: reqs
order: 17
requires: [R-LIB-006]
source: [F-LIB-1.AC6, F-LIB-1.C1]
constrained_by: [A-LIB-1, M-LIB-1]
hash: 1839035b15c5
pins: [specification@0.21.4]
---

C1: A-LIB-1 MUST ship modules for the ESP32 DevKit, TMC2209 and A4988 stepper drivers, an LM2596 buck converter, a one-channel relay and an L298N motor driver.
C2: Each module MUST have its outline, board thickness, tallest part, mounting holes, the place and size of each port, and keep-out zones, and name the board version and source it was measured from.
C3: Each module MUST have connectors for its bottom face, its mounting holes and its ports, and a footprint of standoffs or, without mounting holes, of a holder for its edges.
C4: A-LIB-1 MUST state in the details that boards with the same name differ between makers.
V1: Each module is compared with a table of measured values.
<!-- file: TC-1.md -->
---
id: TC-1
title: Measured values
verifies: [C1, C2, C3]
---

GoogleTest with the table.

**Given** the table with outline, holes and ports of each board version.

**When** each module is evaluated and inserted as a Footprint on a plate.

**Then** all sizes agree within 0.1 mm; modules with holes get standoffs at their holes, the others an edge holder; each has at least one port connector.
<!-- file: TC-2.md -->
---
id: TC-2
title: Warning
verifies: [C4]
---

Qt Test.

**Given** the details of each module.

**When** they are opened.

**Then** board version, source and "Boards with this name differ between makers. Measure yours." are shown.
<!-- file: TC-M1.md -->
---
id: TC-M1
title: Real boards
verifies: [C2]
---

Manual check with callipers.

**Given** one board of each kind as named in its source.

**When** outline, hole spacing and port positions are measured.

**Then** each differs from the model by 0.3 mm at most.
<!-- file: prose.md -->
**Requirement.** The Electronics shelf gets the modules used in the tutorials: ESP32 DevKit, TMC2209 and A4988 stepper drivers, an LM2596 buck converter, a one-channel relay and an L298N motor driver. Each has its true outline, height, mounting holes and ports, and zones that must stay free, for example around an antenna. The details name the exact board version that was measured and warn that boards with the same name differ between makers. Boards with holes bring standoffs as their footprint; those without, such as many driver modules, a holder for their edges. Mounting plates and the typed-in reference board are F-ELEC-9.

**Rationale.** Cheap modules have no standard, and the 1 or 2 mm between two makers decide whether a case closes (SRC-27#p19). The models behind "buck converter" and "motor driver" (LM2596, L298N) are assumed as the most common ones.

**Verification.** A table of measured boards, and one check with real boards.
