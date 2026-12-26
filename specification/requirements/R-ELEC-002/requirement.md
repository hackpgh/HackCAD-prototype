---
id: R-ELEC-002
title: Circuit export for HackBench
status: active
version: 0.20.18
rev: 1
page: REQ.ELEC
slot: reqs
order: 2
source: [F-ELEC-3.AC13, F-ELEC-3.C12, SRC-28#p18, SRC-29#p7, F-ELEC-3.AC15]
requires: [R-ELEC-001]
constrained_by: [A-ELEC-1, A-XCH-1, A-UI-1]
design: [SCR-ELEC-01.E15]
hash: 0632b0eab461
pins: [specification@0.21.1]
refs: [A-UI-1, A-XCH-1]
---

C1: A-XCH-1 MUST export the project's circuit as UTF-8 JSON with the keys `format` ("hackcad-circuit"), `version` (1), `parts`, `nets` and `layouts`.
C2: A-XCH-1 MUST write each part with its designator, library ID, value, pins and ratings, and each net with its ID, name, role and pin references such as "U1.D9".
C3: A-XCH-1 MUST write each proto-board layout with its type, columns, rows, placements (part, hole per pin, rotation), wires (end holes, bends, style, colour, net), bridges and cuts.
C4: A-XCH-1 MUST write an unknown rating as `null` and never leave its key out.
C5: A-XCH-1 MUST produce byte-identical output for an unchanged circuit, with keys and lists in a fixed order.
C6: A-XCH-1 MUST refuse the export with the error `nothing_to_export` when the netlist has no parts, and write no file.
C7: A-UI-1 MUST show File > Export circuit… only in an electronics project, and grey with the reason "The circuit has no parts yet." until the circuit has a part.
V1: The night-light export contains 6 parts, 6 nets and one half-breadboard layout, and is the same on every platform.
