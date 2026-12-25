---
id: R-LIB-014
title: Fill the Motion and Profiles shelves
status: active
version: 0.2.0
rev: 0
page: REQ.LIB
slot: reqs
order: 14
requires: [R-LIB-006]
source: [F-LIB-1.AC2, F-LIB-1.AC3, F-LIB-1.C1]
constrained_by: [A-LIB-1, M-LIB-1]
hash: 10b9a1649ee6
pins: [specification@0.20.18]
---

C1: A-LIB-1 MUST ship 2020 and 2040 V-slot and 40 × 80 mm C-beam, with the length as an open setting from 10 to 3,000 mm.
C2: A-LIB-1 MUST ship MGN9 and MGN12 rails with carriages, TR8 lead screws with 2, 4 and 8 mm lead and their plain and anti-backlash nuts, and 8 mm rods with LM8UU bearings.
C3: A-LIB-1 MUST ship NEMA 14, 17 and 23 motors, GT2 pulleys and idlers with 16, 20 and 60 teeth, GT2 belt, V-wheel kits with eccentric spacers, and 608, 625 and 688 bearings.
C4: A-LIB-1 MUST give every part cut to length the process cut, and every other part of these shelves the process bought.
C5: Each part MUST have connectors for its axes, ends, slots and mounting holes, and motors, rails and wheel kits a footprint.
V1: Mounting dimensions of each part are compared with a table from the makers' documents.
<!-- file: TC-1.md -->
---
id: TC-1
title: Lengths and tags
verifies: [C1, C4]
---

GoogleTest.

**Given** rail_len = 600 and rail_y = 620.

**When** a 2040 rail with =rail_len, two C-beams with =rail_y and two TR8 × 8 lead screws with =rail_y − 40 are inserted.

**Then** the lengths are 600, 620 and 580 mm; rail, beams and screws are tagged cut, nuts bought; a length of 5 mm is refused.
<!-- file: TC-2.md -->
---
id: TC-2
title: Mounting dimensions
verifies: [C2, C3, C5]
---

GoogleTest with the table.

**Given** the table, among others NEMA 17: 42.3 mm flange, 31 mm hole spacing, 22 mm pilot; NEMA 23: 47.14 mm spacing; 625: 5 × 16 × 5 mm.

**When** every part is evaluated and measured at its connectors.

**Then** all values agree within 0.05 mm, and each motor, rail and wheel kit cuts holes at these places in a test plate.
<!-- file: prose.md -->
**Requirement.** This stage adds what moving machines are made of. Profiles: 2020 and 2040 V-slot and the 40 × 80 mm C-beam, in any length from 10 to 3,000 mm (assumed limits). Motion: MGN9 and MGN12 rails, TR8 lead screws and nuts, 8 mm rods and bearings, NEMA 14, 17 and 23 motors, GT2 pulleys, idlers and belt, V-wheel kits with eccentric spacers, and small ball bearings. Parts that are cut to length are tagged cut and come on the cut list; the others are tagged bought. Every part can be snapped at its axes, ends, slots and holes.

**Rationale.** The slider and the CNC machine tutorials are built from these parts (SRC-27#p4, SRC-27#p11, SRC-22#p5). The sources disagree on rails: the slider tags the rail cut, the CNC tutorial says bought. Both are bought as bars and need a saw, so they are tagged cut here; the member can change the tag. Tooth counts beyond the usual 16 and 20 are assumed.

**Verification.** A table of mounting dimensions with its sources.
