---
id: R-LIB-003
title: Ship a starter set for 3D printing
status: active
version: 0.2.0
rev: 0
page: REQ.LIB
slot: reqs
order: 3
requires: [R-LIB-001]
source: [F-LIB-1.C1, F-LIB-1.N1]
constrained_by: [A-LIB-1, M-LIB-1]
hash: 7e7fc618b487
---

C1: A-LIB-1 MUST ship socket, button and flat head cap screws M2, M2.5, M3, M4, M5, M6, M8 and #4, #6, #8, #10, 1/4 in, with the standard lengths.
C2: A-LIB-1 MUST ship hex nuts, nyloc nuts and washers for the same sizes, and standoffs for M2.5 and M3.
C3: A-LIB-1 MUST ship heat-set inserts for M2, M2.5, M3, M4, M5 and 1/4-20, a 6 × 2 mm round magnet and the 608 ball bearing.
C4: Each of these parts MUST have connectors for its axis and its seat, and the holes it needs as its footprint.
V1: Sizes of each family are compared with a table of standard values.
<!-- file: TC-1.md -->
---
id: TC-1
title: Dimensions
verifies: [C1, C2, C3]
---

GoogleTest with a table of nominal values.

**Given** the table with head diameter, head height, width across flats and thickness for each size.

**When** every part is evaluated and measured.

**Then** all values agree within 0.01 mm; an M3 socket head has a Ø5.5 × 3 mm head, an M3 hex nut is 5.5 mm wide, the 608 is 8 × 22 × 7 mm.
<!-- file: TC-2.md -->
---
id: TC-2
title: Connectors and footprints
verifies: [C4]
---

GoogleTest.

**Given** a 20 mm thick block.

**When** one size of each family is inserted as a footprint.

**Then** each has an axis and a seat connector, and the part does not overlap the block afterwards, except the press fit of magnet and bearing.
<!-- file: prose.md -->
**Requirement.** The first built-in set serves 3D printing: cap screws with socket, button and flat heads from M2 to M8 and #4 to 1/4 in, nuts, lock nuts and washers to match, standoffs, heat-set inserts, a 6 × 2 mm magnet and a 608 bearing. Each has connectors for its axis and its seating face, and knows the hole it needs: a screw its clearance hole and head seat, a nut its pocket, an insert its bore. Later stages add their own shelves.

**Rationale.** These parts occur in nearly every printed project and in the first tutorials (SRC-15#p50, SRC-25#p12). Magnet and bearing are needed there and are therefore part of the set.

**Verification.** A table of nominal values from the standards, kept beside the tests.
