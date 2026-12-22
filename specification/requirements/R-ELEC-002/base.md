---
id: R-ELEC-002
title: Circuit export for HackBench
status: active
version: 0.2.0
rev: 0
page: REQ.ELEC
slot: reqs
order: 2
source: [F-ELEC-3.AC13, F-ELEC-3.C12, SRC-28#p18, SRC-29#p7]
requires: [R-ELEC-001]
constrained_by: [A-ELEC-1, A-XCH-1]
design: [SCR-ELEC-01.E15]
hash: 64f10bdf1eea
pins: [specification@0.20.9]
---

C1: A-XCH-1 MUST export the project's circuit as UTF-8 JSON with the keys `format` ("hackcad-circuit"), `version` (1), `parts`, `nets` and `layouts`.
C2: A-XCH-1 MUST write each part with its designator, library ID, value, pins and ratings, and each net with its ID, name, role and pin references such as "U1.D9".
C3: A-XCH-1 MUST write each proto-board layout with its type, columns, rows, placements (part, hole per pin, rotation), wires (end holes, bends, style, colour, net), bridges and cuts.
C4: A-XCH-1 MUST write an unknown rating as `null` and never leave its key out.
C5: A-XCH-1 MUST produce byte-identical output for an unchanged circuit, with keys and lists in a fixed order.
C6: A-XCH-1 MUST refuse the export with the error `nothing_to_export` when the netlist has no parts, and write no file.
V1: The night-light export contains 6 parts, 6 nets and one half-breadboard layout, and is the same on every platform.
<!-- file: TC-1.md -->
---
id: TC-1
title: Night-light export
verifies: [C1, C2, C3, C4]
---

GoogleTest.
Given the night-light circuit fully wired on a half breadboard, when it is exported and parsed, then `format` is "hackcad-circuit", `version` is 1, and there are 6 parts, 6 nets and 1 layout of type "breadboard-half" with 30 columns and 9 wires.
And net "A0" lists "U1.A0", "LDR1.2" and "R2.1", and R2's `forward_voltage` key exists with the value null.
<!-- file: TC-2.md -->
---
id: TC-2
title: Same bytes, and nothing to export
verifies: [C5, C6]
---

GoogleTest.
Given the same circuit saved, reopened and exported again, then both files are byte-identical.
Given a project with an empty netlist, when it is exported, then the result is `nothing_to_export` and no file exists at the target path.
<!-- file: prose.md -->
**Requirement.** The circuit can be saved as one JSON file for HackBench, the separate breadboard simulator. The file starts with `format` "hackcad-circuit" and `version` 1. It then holds:

- `parts`: designator, library ID, value, pins and ratings. An unknown rating is written as `null`, so the simulator can tell "not known" from "left out".
- `nets`: ID, name, role, and pins written as "U1.D9".
- `layouts`: each proto board with its type, size, where every pin sits, the wires (end holes, bends, style, colour, net), the solder bridges and the strip cuts.

The same circuit always gives the same bytes. A project without parts exports nothing and says so.

**Rationale.** HackBench shares HackCAD's model but not its code, so the file is the contract between them (SRC-28#p18). Reading a circuit made in HackBench is not part of version 1. The key names are assumed, since the sources only list the content.

**Verification.** Core tests export the night light, parse the JSON again, compare it with the netlist, and compare the bytes of two exports on all three platforms.
