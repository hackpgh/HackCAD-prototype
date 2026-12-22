---
id: F-LIB-1
title: Built-in library and templates
status: active
version: 0.2.0
rev: 0
page: FEAT.LIB
slot: features
order: 1
requires: [F-TYPE-2, F-PRM-2]
source: [SRC-15#p2, SRC-15#p17, SRC-15#p18, SRC-15#p21, SRC-15#p25, SRC-15#p48, SRC-15#p49, SRC-15#p50, SRC-15#p51, SRC-15#p57, SRC-16#p14, SRC-20#p11, SRC-22#p5, SRC-27#p4, SRC-27#p19]
hash: 63a2e6a529c6
pins: [definition@0.3.1]
---

G1: Members use real screws, motors, rails and boards from a library instead of drawing them from datasheets in every project.
C1: A built-in library of common parts comes with HackCAD: fasteners, motors, gears, bearings, electronics and extrusions (Must, LB-1).
C2: Each library part offers a list of sizes and a few settings, such as a rail's length, and knows where it can be attached.
C3: The library shows the shelves that suit the project type and the tool sets that are on, and can be searched across all shelves (Must, TU-1).
C4: Each part names the source of its dimensions, and the member is reminded to check it against the maker's datasheet before cutting.
C5: Router bases and insert plates are listed by model, and a plate that is not listed can be described by measuring it (Must, UF-24).
C6: A library part contains data only, never program code.
AC1: Searching "NEMA 17" finds the stepper motor whatever the project type, with a picture, its sizes and its shelf (UC-1) (SRC-16#p14).
AC2: A 2040 V-slot rail placed with the length rail_len = 600 is 600 mm long and follows the parameter (UC-1) (SRC-27#p4, step 3).
AC3: Two C-beams with the length rail_y and lead screws with the length rail_y - 40 can be placed and are listed with these lengths (UC-1) (SRC-22#p5, step 3).
AC4: Choosing the router's base from the list gives its hole pattern, for example four holes on a 5 1/2 in circle (UC-2) (SRC-20#p11, step 9).
AC5: A plate that is not listed is described by its measured size and holes, and can then be used like a listed one (UC-2).
AC6: ESP32, TMC2209, buck converter, relay and motor driver modules have their real mounting holes and ports (UC-1) (SRC-27#p19, step 18).
AC7: The whole built-in library works without a network connection (UC-1) (SRC-15#p57).
N1: The parts each stage needs are added with that stage. Lumber and sheet goods are F-WOOD-1, metal stock F-MACH-1, printers F-PRT-1.
N2: The sources disagree on profiles: the slider tags the rail cut (SRC-27#p4), the CNC tutorial tags its beams bought (SRC-22#p5). Parts cut to length are tagged cut here; the member can change it.
<!-- file: prose.md -->
**Problem.** Members redraw the same NEMA 17 motor, M3 screw and ESP32 board from datasheets in every project, and each copy has its own mistakes.

**Change.** HackCAD ships with a library of real parts. Each part has a list of sizes, a few settings, named attachment points, the shape it cuts into its neighbour, and the source of its dimensions. The shelves follow the project type and tool sets, and search covers everything. Router bases are listed by model, and a helper turns a few measurements into a usable plate when a model is missing.
<!-- file: usecases/UC-1.md -->
---
id: UC-1
title: Find and size a library part
---

**Actor:** any member.

**Precondition:** a project is open.

**Goal:** get a real part of the right size into the project.

**Outcome:** the part is in the model at its true size, with its settings linked to the project's parameters where wanted.
<!-- file: usecases/UC-2.md -->
---
id: UC-2
title: Use a router base, listed or measured
---

**Actor:** a woodworker building a router table.

**Precondition:** the member knows the router model, or has the plate and callipers.

**Goal:** the right hole pattern for that router.

**Outcome:** the pattern is available in the project and can be used again.
