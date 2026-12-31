---
id: R-ELEC-023
title: Electronics modules and their standoffs
status: active
version: 0.2.0
rev: 0
page: REQ.ELEC
slot: reqs
order: 23
source: [F-ELEC-9.C1, F-ELEC-9.C2, F-ELEC-9.AC3, SRC-15#p50, SRC-24#p20, SRC-27#p19, SRC-22#p18]
requires: [R-ELEC-011]
constrained_by: [A-LIB-1, A-EVAL-1, A-ELEC-1, A-UI-1]
design: [DLG-ELEC-06.E6, DLG-ELEC-06.S2, SCR-ELEC-09.E5]
hash: 7aad7c36d6e4
pins: [specification@0.21.4]
---

C1: A-LIB-1 MUST ship on the Electronics shelf at least: ESP32 DevKit, ESP32-C3 SuperMini, TMC2209 driver, stepper driver (external), buck converter, relay module with 1 channel, DRV8833 motor driver, FluidNC controller with 4 axes, and WS2812B strip with 8 LEDs.
C2: A-LIB-1 MUST give each module its outline, mounting holes, ports with position and size, pins with names and roles, height, whether it runs warm, and the source of its dimensions.
C3: A-EVAL-1 MUST insert a module as Part + standoffs on a flat face of a body by adding one standoff under each mounting hole to that body, at a default height of 5 mm, with the module on top of them.
C4: A-EVAL-1 MUST use four corner supports for a module without mounting holes, each reaching 2 mm under the board's corner.
C5: A-EVAL-1 MUST move the standoffs with the module and remove them when the module is deleted.
C6: A-ELEC-1 MUST report for a module inside a body the smallest distance to that body and to other parts, not counting its own standoffs, and for each port whether an opening lies in front of it within 1 mm of its centre.
C7: A-UI-1 MUST list these findings in the Design check panel when Design check is clicked.
V1: An ESP32-C3 SuperMini dropped on a floor as Part + standoffs adds its supports to that body, and the check reports its clearance and its USB port.
<!-- file: TC-1.md -->
---
id: TC-1
title: The shelf is complete
verifies: [C1, C2]
---

GoogleTest.
Given the built-in library, then each of the nine listed modules exists, has an outline, a height above 0, at least two pins with names and roles, and a source; the ESP32 DevKit, ESP32-C3 SuperMini and FluidNC controller have a USB port; the TMC2209 and the DRV8833 are marked as running warm.
<!-- file: TC-2.md -->
---
id: TC-2
title: Standoffs follow
verifies: [C3, C4, C5]
---

GoogleTest.
Given a 100 × 100 × 3 mm plate and a test module of 40 × 30 mm with 4 holes, when it is inserted as Part + standoffs, then the plate is still one body with 4 standoffs centred under the holes to within 0.01 mm, and the module's underside is 5 mm above the plate.
When the module is moved by 10 mm, then the standoffs have moved by 10 mm; when it is deleted, then the plate's volume is the original.
Given a module without holes, then 4 corner supports carry it.
<!-- file: TC-3.md -->
---
id: TC-3
title: Clearance and port (S8 step 19)
verifies: [C6, C7]
---

Qt Test.
Given a body with a 3 mm gap around an ESP32-C3 SuperMini on its floor and a hole in front of the USB port, when Design check is clicked, then it reads "3 mm clear around every part" and "USB port lines up with the side hole".
When the module is moved 2 mm along the wall, then the port row is a warning.
<!-- file: prose.md -->
**Requirement.** The Electronics shelf has ready-made modules: ESP32 DevKit, ESP32-C3 SuperMini, TMC2209 and external stepper drivers, buck converter, 1-channel relay module, DRV8833 motor driver, 4-axis FluidNC controller and an 8-LED WS2812B strip. Each has its real outline, mounting holes, ports, named pins, height and the source of its sizes, and says whether it runs warm.

A module dropped on a flat face can be inserted as Part + standoffs. The body gets a standoff (5 mm high to start) under every mounting hole. A module without holes gets four corner supports. The standoffs move with the module and go when it is deleted.

Design check then reports the smallest gap around each module, for example "3 mm clear around every part". It also says whether each port lines up with an opening to within 1 mm.

**Rationale.** Modules with their real holes mean that nothing has to be measured (SRC-27#p19). The ESP32-C3 SuperMini has no mounting holes on common versions, so the tutorial's standoffs are corner supports here. The heights and the 1 mm are assumed.

**Verification.** Core tests insert modules with and without holes and measure the clearance. A shell test repeats step 19 of the flying toaster.
